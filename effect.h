#pragma once
/*
    BSD 3-Clause License

    Copyright (c) 2023, KORG INC.
    All rights reserved.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, this
      list of conditions and the following disclaimer.

    * Redistributions in binary form must reproduce the above copyright notice,
      this list of conditions and the following disclaimer in the documentation
      and/or other materials provided with the distribution.

    * Neither the name of the copyright holder nor the names of its
      contributors may be used to endorse or promote products derived from
      this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
    AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
    DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
    FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
    DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
    SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
    CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
    OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
    OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

//*/

/*
 *  File: effect.h
 *
 *  REPLICANT - cyberpunk futuristic effect for NTS-3 kaoss pad kit.
 *
 *  Signal chain:
 *    drive -> bitcrush (S&H + quantize) -> ring mod (stereo detuned)
 *    -> DC blocker -> resonant LP w/ LFO sweep -> glitch/stutter buffer
 *    -> tempo-synced ping-pong delay -> dry/wet crossfade
 *
 *  Touching the pad injects a "data burst": momentary extra crush,
 *  ring spike and an immediate glitch jump.
 *
 */

#include <cmath>

#include "processor.h"
#include "unit_genericfx.h"
#include "dsp/delayline.hpp"
#include "dsp/biquad.hpp"
#include "dsp/simplelfo.hpp"
#include "utils/float_math.h"

// ---- small math helpers (kept local to avoid cross-project deps) ----------------

inline float rp_lerpf(float x0, float x1, float frac)
{
  return x0 + frac * (x1 - x0);
}

inline float rp_clampf(float x, float lo, float hi)
{
  return x < lo ? lo : (x > hi ? hi : x);
}

// https://www.desmos.com/calculator/merzdbysff
inline float rp_tanh(float x)
{
  return x * (27.f + x * x) / (27.f + 9.f * x * x);
}

// ---- Effect ---------------------------------------------------------------------

class Effect : public Processor
{
public:
  // 0x30000 floats = 768 KB of external SDRAM:
  //   [0x00000 .. 0x1FFFF] : stereo ping-pong delay (0x10000 frame pairs ~ 1.36 s)
  //   [0x20000 .. 0x2FFFF] : mono glitch buffer   (0x10000 samples  ~ 1.36 s)
  uint32_t getBufferSize() const override final { return 0x30000U; }

  // audio parameters
  enum
  {
    GLITCH = 0U,
    CRUSH,
    MIX,
    RING,
    RESO,
    SPACE,
    MODE,
    DRIVE,
    NUM_PARAMS
  };

  // Note: Make sure that default param values correspond to declarations in header.c
  struct Params
  {
    float glitch; // 0..1
    float crush;  // 0..1
    float mix;    // -1..1
    float ring;   // 0..1
    float reso;   // 0..1
    float space;  // 0..1
    uint32_t mode;
    float drive; // 0..1

    void reset()
    {
      glitch = 256.f / 1023.f;
      crush = 512.f / 1023.f;
      mix = 0.f;
      ring = 300.f / 1023.f;
      reso = 400.f / 1023.f;
      space = 500.f / 1023.f;
      mode = 0;
      drive = 200.f / 1023.f;
    }

    Params() { reset(); }
  };

  enum
  {
    MODE_NEON = 0,
    MODE_ANDROID,
    MODE_GLITCH,
    MODE_VOID,
    NUM_MODES,
  };

  // per-mode character tuning
  struct ModeTune
  {
    float ring_freq;   // ring mod base frequency (Hz)
    float ring_mul;    // ring amount multiplier
    float reso_add;    // resonance offset
    float glitch_mul;  // glitch amount multiplier
    float crush_add;   // crush offset
    float fb_mul;      // delay feedback multiplier
    float cutoff_mul;  // filter cutoff multiplier
  };

  static const ModeTune mode_table[NUM_MODES];

  inline void setParameter(uint8_t index, int32_t value) override final
  {
    switch (index)
    {
    case GLITCH:
      params_.glitch = value / 1023.f;
      break;
    case CRUSH:
      params_.crush = value / 1023.f;
      break;
    case MIX:
      params_.mix = value / 1000.f; // -1000..1000 -> -1..1
      break;
    case RING:
      params_.ring = value / 1023.f;
      break;
    case RESO:
      params_.reso = value / 1023.f;
      break;
    case SPACE:
      params_.space = value / 1023.f;
      break;
    case MODE:
      params_.mode = (uint32_t)value % NUM_MODES;
      break;
    case DRIVE:
      params_.drive = value / 1023.f;
      break;
    default:
      break;
    }
  }

  inline const char *getParameterStrValue(uint8_t index, int32_t value) const override final
  {
    static const char *mode_strings[NUM_MODES] = {
        "NEON",
        "ANDROID",
        "GLITCH",
        "VOID",
    };

    if (index == MODE && value >= 0 && value < NUM_MODES)
      return mode_strings[value];

    return nullptr;
  }

  // life-cycle methods
  void init(float *allocated_buffer) override final
  {
    delay_.setMemory((f32pair_t *)allocated_buffer, 0x10000U);
    glitch_.setMemory(allocated_buffer + 0x20000U, 0x10000U);
    params_.reset();
    reset();
  }

  void teardown() override final
  {
    delay_.setMemory(nullptr, 0);
    glitch_.setMemory(nullptr, 0);
  }

  void reset() override final
  {
    delay_.clear();
    glitch_.clear();
    filt_l_.flush();
    filt_r_.flush();
    dcl_.flush();
    dcr_.flush();
    lfo_sweep_l_.reset();
    lfo_sweep_r_.reset();
    ring_lfo_l_.reset();
    ring_lfo_r_.reset();
    burst_ = 0.f;
    g_cnt_ = 0;
    g_jump_ = 1;
    g_period_ = 1;
    sh_cnt_ = 0.f;
    hold_l_ = 0.f;
    hold_r_ = 0.f;
    filt_cnt_ = 0;
  }

  void resume() override final {}
  void suspend() override final {}

  void setTempo(float tempo) override final
  {
    // tempo-synced dotted-8th delay time
    if (tempo > 0.f)
    {
      delay_samples_ = rp_clampf((60.f / tempo) * 0.75f * 48000.f, 64.f, 60000.f);
    }
  }

  void tempo4ppqnTick(uint32_t counter) override final
  {
    (void)counter;
  }

  inline void touchEvent(uint8_t id, uint8_t phase, uint32_t x, uint32_t y) override final
  {
    (void)id;
    (void)x;
    (void)y;

    switch (phase)
    {
    case k_unit_touch_phase_began:
      // inject a data burst: extra crush + ring spike + immediate glitch jump
      burst_ = 1.f;
      g_cnt_ = g_period_; // force a jump on the next sample
      break;
    default:
      break;
    }
  }

  // audio processing callbacks
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final
  {
    const Params p = params_;
    const ModeTune &mt = mode_table[p.mode];

    const float fsrecip = 1.f / 48000.f;

    // ---- per-block parameter resolution (slow-moving, K-rate style) ----
    const float glitch = rp_clampf(p.glitch * mt.glitch_mul + burst_ * 0.6f, 0.f, 1.f);
    const float crush = rp_clampf(p.crush + mt.crush_add + burst_ * 0.5f, 0.f, 1.f);
    const float ring_amt = rp_clampf(p.ring * mt.ring_mul + burst_ * 0.4f, 0.f, 1.f);
    const float reso = rp_clampf(p.reso + mt.reso_add, 0.f, 1.f);
    const float space = rp_clampf(p.space * mt.fb_mul, 0.f, 1.f);
    const float drive = p.drive;

    // bitcrush: 16..2 bits, sample&hold 1..48 samples per step
    const float bits = 16.f - crush * 14.f;
    const float levels = powf(2.f, bits);
    const float sh_rate = 1.f + crush * 47.f;

    // ring mod oscillators (slightly detuned for stereo width)
    ring_lfo_l_.setF0(mt.ring_freq, fsrecip);
    ring_lfo_r_.setF0(mt.ring_freq * 1.007f, fsrecip);

    // filter sweep LFOs
    lfo_sweep_l_.setF0(0.25f, fsrecip);
    lfo_sweep_r_.setF0(0.23f, fsrecip);

    // filter cutoff: 300 Hz .. ~7.8 kHz, log-scaled with crush, mode-tuned
    const float cutoff_base = 300.f * powf(26.f, crush) * mt.cutoff_mul;
    const float q = 0.7f + reso * reso * 25.f;

    // glitch slice geometry
    const uint32_t slice = (uint32_t)(96.f + glitch * 3000.f);
    g_period_ = slice * 2u;
    if (g_period_ < 2u)
      g_period_ = 2u;

    const float glitch_mix = rp_clampf(glitch * 4.f, 0.f, 1.f); // quick fade-in of glitched signal
    const float fb = space * 0.85f;
    const float wet = (p.mix + 1.f) * 0.5f; // 0..1 crossfade
    const float dgain = 1.f + drive * drive * 24.f;

    // DC blockers (one-shot coefficients)
    dcl_.mCoeffs.setFODC(0.9999f);
    dcr_.mCoeffs.setFODC(0.9999f);

    for (uint32_t f = 0; f < frames; ++f)
    {
      const float dry_l = in[0];
      const float dry_r = in[1];
      in += 2;

      // ---- drive ----
      float x_l = rp_tanh(dry_l * dgain);
      float x_r = rp_tanh(dry_r * dgain);

      // ---- bitcrush: sample & hold + quantize ----
      sh_cnt_ += sh_rate;
      if (sh_cnt_ >= 1.f)
      {
        sh_cnt_ -= 1.f;
        hold_l_ = x_l;
        hold_r_ = x_r;
      }
      float c_l = roundf(hold_l_ * levels) / levels;
      float c_r = roundf(hold_r_ * levels) / levels;

      // ---- ring modulator ----
      ring_lfo_l_.cycle();
      ring_lfo_r_.cycle();
      const float ring_l = ring_lfo_l_.sine_bi();
      const float ring_r = ring_lfo_r_.sine_bi();
      c_l *= 1.f - ring_amt + ring_amt * ring_l;
      c_r *= 1.f - ring_amt + ring_amt * ring_r;

      // ---- DC blocker ----
      c_l = dcl_.process(c_l);
      c_r = dcr_.process(c_r);

      // ---- resonant lowpass with LFO sweep (coeffs updated every 32 samples) ----
      if (filt_cnt_ == 0)
      {
        const float fc_l = rp_clampf(cutoff_base * (1.f + 0.4f * lfo_sweep_l_.triangle_bi()), 20.f, 20000.f);
        const float fc_r = rp_clampf(cutoff_base * (1.f + 0.4f * lfo_sweep_r_.triangle_bi()), 20.f, 20000.f);
        const float k_l = tanf(3.14159265f * fc_l * fsrecip);
        const float k_r = tanf(3.14159265f * fc_r * fsrecip);
        filt_l_.mCoeffs.setSOLP(k_l, q);
        filt_r_.mCoeffs.setSOLP(k_r, q);
        lfo_sweep_l_.cycle();
        lfo_sweep_r_.cycle();
        filt_cnt_ = 31;
      }
      --filt_cnt_;
      float fl = filt_l_.process(c_l);
      float fr = filt_r_.process(c_r);

      // ---- glitch / stutter buffer ----
      // write post-filter L channel, then read back with jumping offsets
      glitch_.write(fl);

      float g_l, g_r;
      if (glitch > 0.02f)
      {
        ++g_cnt_;
        if (g_cnt_ >= g_period_)
        {
          g_cnt_ = 0;
          // LCG-driven jump into the recent past
          g_lcg_ = g_lcg_ * 1664525u + 1013904223u;
          const uint32_t span = slice * 8u;
          g_jump_ = 1u + (g_lcg_ >> 16) % (span ? span : 1u);
        }
        // offset from write head: 1 = latest sample
        int32_t off = (int32_t)g_jump_ + 1 - (int32_t)g_cnt_;
        if (off < 1)
          off = 1;
        const float g_out = glitch_.read((uint32_t)off);
        g_l = rp_lerpf(fl, g_out, glitch_mix);
        g_r = rp_lerpf(fr, g_out, glitch_mix); // mono glitch source, stereo spread via delay
      }
      else
      {
        g_l = fl;
        g_r = fr;
      }

      // ---- tempo-synced ping-pong delay with cross feedback ----
      const f32pair_t d = delay_.readFrac(delay_samples_ + 1.f);
      delay_.write(f32pair(g_l + fb * d.b, g_r + fb * d.a));

      // ---- dry/wet crossfade + safety soft clip ----
      out[0] = rp_tanh(rp_lerpf(dry_l, d.a, wet));
      out[1] = rp_tanh(rp_lerpf(dry_r, d.b, wet));
      out += 2;

      // burst decay (~150 ms)
      burst_ *= 0.9997f;
    }
  }

private:
  dsp::DualDelayLine delay_;
  dsp::DelayLine glitch_;

  dsp::BiQuad filt_l_, filt_r_;
  dsp::BiQuad dcl_, dcr_;

  dsp::SimpleLFO lfo_sweep_l_, lfo_sweep_r_;
  dsp::SimpleLFO ring_lfo_l_, ring_lfo_r_;

  float burst_ = 0.f;

  uint32_t g_cnt_ = 0;
  uint32_t g_jump_ = 1;
  uint32_t g_period_ = 1;
  uint32_t g_lcg_ = 0x12345678u;

  float sh_cnt_ = 0.f;
  float hold_l_ = 0.f;
  float hold_r_ = 0.f;

  uint32_t filt_cnt_ = 0;

  float delay_samples_ = 9000.f; // 120 BPM dotted-8th default

  Params params_;
};

const Effect::ModeTune Effect::mode_table[Effect::NUM_MODES] = {
    // ring_freq, ring_mul, reso_add, glitch_mul, crush_add, fb_mul, cutoff_mul
    {2200.f, 1.2f, 0.10f, 1.0f, 0.00f, 1.0f, 1.50f}, // NEON: bright, shimmering
    {340.f, 1.5f, 0.30f, 0.5f, 0.20f, 0.7f, 0.50f},  // ANDROID: robotic, vocoder-ish
    {1100.f, 0.8f, 0.00f, 2.0f, 0.30f, 0.8f, 1.00f}, // GLITCH: corrupted data
    {180.f, 0.6f, 0.20f, 0.3f, 0.00f, 1.3f, 0.35f},  // VOID: dark, cavernous
};