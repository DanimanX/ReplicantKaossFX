#pragma once
// Shared DSP helpers for the acid FX collection.
// Small, dependency-light primitives built on logue-sdk common dsp.

#include <cmath>
#include "dsp/delayline.hpp"
#include "dsp/biquad.hpp"
#include "dsp/simplelfo.hpp"
#include "utils/float_math.h"

namespace fx {

inline float lerp(float a, float b, float t) { return a + t * (b - a); }
inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

// cheap soft saturation
inline float tanh_(float x) { return x * (27.f + x * x) / (27.f + 9.f * x * x); }

// Sample & hold + quantize bitcrusher (mono, per-channel state kept by caller)
struct Bitcrush {
  float hold = 0.f;
  float cnt = 0.f;

  // rate: 1..64 samples per held step; bits: 2..16
  inline float process(float x, float rate, float bits) {
    cnt += rate;
    if (cnt >= 1.f) { cnt -= 1.f; hold = x; }
    float levels = powf(2.f, clampf(bits, 2.f, 16.f));
    return roundf(hold * levels) / levels;
  }
  inline void reset() { hold = 0.f; cnt = 0.f; }
};

// One-pole lowpass (smooths control values)
struct OnePole {
  float z = 0.f;
  inline float process(float x, float coef) { z += coef * (x - z); return z; }
  inline void reset() { z = 0.f; }
};

// Simple feedback delay (mono). time in samples.
struct FeedbackDelay {
  dsp::DelayLine line;
  inline void setMemory(float* ram, size_t n) { line.setMemory(ram, n); }
  inline float process(float x, float time, float fb) {
    float y = line.readFrac(clampf(time, 1.f, (float)line.mMask));
    line.write(x + fb * y);
    return y;
  }
  inline void clear() { line.clear(); }
};

} // namespace fx