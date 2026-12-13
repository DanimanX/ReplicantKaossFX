#!/usr/bin/env python3
# 15 acid-music FX definitions for the NTS-3 kaoss pad kit.
from gen_fx import P, NONE, DRYWET, PERCENT, HZ, MSEC, STRINGS, ONOFF, AX, AY, ADEPTH, ANONE, LIN, EXP, LOG, TOG, UNI, BIP

PRE = '''#pragma once
#include <cmath>
#include "processor.h"
#include "unit_genericfx.h"
#include "dsp/delayline.hpp"
#include "dsp/biquad.hpp"
#include "dsp/simplelfo.hpp"
#include "utils/float_math.h"
#include "fx_dsp.hpp"
using namespace fx;
'''

DEFS = []

# ---------------------------------------------------------------- 1. ACID CHORUS
DEFS.append(dict(
  dir="fx01_acidchorus", project="fx01_acidchorus", name="ACID CHORUS", unit_id="0x01U",
  params=[P("RATE",0,1023,300,assign=AX), P("DEPTH",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1), P("FB",0,1023,300)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x8000U; }
  enum { RATE=0U, DEPTH, MIX, FB, NUM_PARAMS };
  struct Params {
    float rate, depth, mix, fb;
    void reset(){ rate=300.f/1023.f; depth=500.f/1023.f; mix=0.f; fb=300.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case RATE: params_.rate=v/1023.f; break;
    case DEPTH: params_.depth=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case FB: params_.fb=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x4000U); dr_.setMemory(b+0x4000U,0x4000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); dr_.clear(); filt_.flush(); lfo_.reset(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    lfo_.setF0(0.4f+p.rate*2.f, fsr);
    float base=250.f+p.rate*900.f, dep=p.depth*450.f;
    float cutoff=800.f+p.rate*4000.f, q=4.f;
    filt_.mCoeffs.setSOLP(tanf(3.14159265f*cutoff*fsr), q);
    float wet=(p.mix+1.f)*0.5f, fb=p.fb*0.7f;
    for(uint32_t f=0;f<frames;++f){
      float xl=in[0], xr=in[1]; in+=2;
      lfo_.cycle(); float m=lfo_.sine_bi();
      float wl=dl_.readFrac(base+m*dep), wr=dr_.readFrac(base-m*dep);
      dl_.write(xl+fb*wl); dr_.write(xr+fb*wr);
      float ol=filt_.process(wl), or_=filt_.process(wr);
      out[0]=lerp(xl,ol,wet); out[1]=lerp(xr,or_,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_, dr_; dsp::BiQuad filt_; dsp::SimpleLFO lfo_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 2. DUB DELAY
DEFS.append(dict(
  dir="fx02_dubdelay", project="fx02_dubdelay", name="DUB DELAY", unit_id="0x02U",
  params=[P("TIME",0,1023,400,assign=AX), P("FEEDBACK",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1), P("DRIVE",0,1023,200)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x10000U; }
  enum { TIME=0U, FEEDBACK, MIX, DRIVE, NUM_PARAMS };
  struct Params {
    float time, fb, mix, drive;
    void reset(){ time=400.f/1023.f; fb=500.f/1023.f; mix=0.f; drive=200.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case TIME: params_.time=v/1023.f; break;
    case FEEDBACK: params_.fb=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case DRIVE: params_.drive=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x10000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); filt_.flush(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    float t=200.f+p.time*20000.f, fb=p.fb*0.92f;
    float cutoff=1200.f+(1.f-p.time)*6000.f;
    filt_.mCoeffs.setSOLP(tanf(3.14159265f*cutoff*fsr), 2.f);
    float wet=(p.mix+1.f)*0.5f, dg=1.f+p.drive*p.drive*20.f;
    for(uint32_t f=0;f<frames;++f){
      float x=tanh_(in[0]*dg), y=tanh_(in[1]*dg); in+=2;
      float wl=dl_.readFrac(t), wr=dl_.readFrac(t);
      // stereo: offset right channel slightly
      wr=dl_.readFrac(t*0.98f+50.f);
      float ol=filt_.process(wl), or_=filt_.process(wr);
      dl_.write(x+fb*ol);
      out[0]=lerp(x,ol,wet); out[1]=lerp(y,or_,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_; dsp::BiQuad filt_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 3. GRANULAR FREEZE
DEFS.append(dict(
  dir="fx03_granfreeze", project="fx03_granfreeze", name="GRANULAR FREEZE", unit_id="0x03U",
  params=[P("GRAINS",0,1023,400,assign=AX), P("DENSITY",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1), P("SIZE",0,1023,500)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x10000U; }
  enum { GRAINS=0U, DENSITY, MIX, SIZE, NUM_PARAMS };
  struct Params {
    float grains, density, mix, size;
    void reset(){ grains=400.f/1023.f; density=500.f/1023.f; mix=0.f; size=500.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case GRAINS: params_.grains=v/1023.f; break;
    case DENSITY: params_.density=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case SIZE: params_.size=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { buf_.setMemory(b,0x10000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { buf_.clear(); w_=0; lcg_=0x12345678u; }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_;
    // grain length 256..8192 samples, hop derived from density
    uint32_t glen=(uint32_t)(256.f+p.size*7900.f);
    float wet=(p.mix+1.f)*0.5f;
    float dens=0.2f+p.density*0.8f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      buf_.write(x); ++w_;
      // random grain read heads
      lcg_=lcg_*1664525u+1013904223u;
      uint32_t r1=(lcg_>>16)%(w_?w_:1);
      lcg_=lcg_*1664525u+1013904223u;
      uint32_t r2=(lcg_>>16)%(w_?w_:1);
      float g1=buf_.read(r1), g2=buf_.read(r2);
      float grain=(g1+g2)*0.5f;
      // amplitude gate (grain envelope)
      float env=sinf(3.14159265f*(float)((w_>>3)%64)/64.f);
      float wetv=grain*env*dens;
      out[0]=lerp(x,wetv,wet); out[1]=lerp(y,wetv,wet); out+=2;
    }
  }
private:
  dsp::DelayLine buf_; uint32_t w_=0, lcg_=0x12345678u;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 4. ACID PHASER
DEFS.append(dict(
  dir="fx04_acidphaser", project="fx04_acidphaser", name="ACID PHASER", unit_id="0x04U",
  params=[P("RATE",0,1023,300,assign=AX), P("RESO",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1), P("FB",0,1023,300)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x8000U; }
  enum { RATE=0U, RESO, MIX, FB, NUM_PARAMS };
  struct Params {
    float rate, reso, mix, fb;
    void reset(){ rate=300.f/1023.f; reso=500.f/1023.f; mix=0.f; fb=300.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case RATE: params_.rate=v/1023.f; break;
    case RESO: params_.reso=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case FB: params_.fb=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { for(int i=0;i<4;++i) ap_[i].flush(); lfo_.reset(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    lfo_.setF0(0.3f+p.rate*3.f, fsr);
    float wet=(p.mix+1.f)*0.5f, fbk=p.fb*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0]; in+=2;
      x+=fbk*last_;
      lfo_.cycle(); float m=lfo_.sine_bi()*0.5f+0.5f;
      float fc=200.f+m*6000.f;
      float k=tanf(3.14159265f*fc*fsr);
      float q=1.f+p.reso*8.f;
      float y=x;
      for(int i=0;i<4;++i){ ap_[i].mCoeffs.setSOAP1(k,q); y=ap_[i].process(y); }
      last_=y;
      out[0]=lerp(x,y,wet); out[1]=out[0]; out+=2;
    }
  }
private:
  dsp::BiQuad ap_[4]; dsp::SimpleLFO lfo_; float last_=0.f;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 5. FLANGER
DEFS.append(dict(
  dir="fx05_flanger", project="fx05_flanger", name="FLANGER", unit_id="0x05U",
  params=[P("RATE",0,1023,300,assign=AX), P("DEPTH",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1), P("FB",0,1023,400)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x8000U; }
  enum { RATE=0U, DEPTH, MIX, FB, NUM_PARAMS };
  struct Params {
    float rate, depth, mix, fb;
    void reset(){ rate=300.f/1023.f; depth=500.f/1023.f; mix=0.f; fb=400.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case RATE: params_.rate=v/1023.f; break;
    case DEPTH: params_.depth=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case FB: params_.fb=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x8000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); lfo_.reset(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    lfo_.setF0(0.2f+p.rate*1.5f, fsr);
    float base=150.f, dep=p.depth*600.f, fb=p.fb*0.8f;
    float wet=(p.mix+1.f)*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      lfo_.cycle(); float m=lfo_.sine_bi();
      float t=base+m*dep;
      float w=dl_.readFrac(t);
      dl_.write(x+fb*w);
      out[0]=lerp(x,w,wet); out[1]=lerp(y,w,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_; dsp::SimpleLFO lfo_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 6. AUTO WAH
DEFS.append(dict(
  dir="fx06_autowah", project="fx06_autowah", name="AUTO WAH", unit_id="0x06U",
  params=[P("SENS",0,1023,500,assign=AX), P("Q",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1), P("FREQ",0,1023,400)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x4000U; }
  enum { SENS=0U, Q, MIX, FREQ, NUM_PARAMS };
  struct Params {
    float sens, q, mix, freq;
    void reset(){ sens=500.f/1023.f; q=500.f/1023.f; mix=0.f; freq=400.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case SENS: params_.sens=v/1023.f; break;
    case Q: params_.q=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case FREQ: params_.freq=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { env_.reset(); filt_.flush(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    float wet=(p.mix+1.f)*0.5f;
    float basefc=300.f+p.freq*3000.f;
    float qq=2.f+p.q*15.f;
    float sens=0.5f+p.sens*8.f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      // envelope follower
      float rect=si_fabsf(x);
      env_.process(rect, 0.001f);
      float e=clampf(env_.z*sens,0.f,1.f);
      float fc=basefc*(1.f+e*6.f);
      filt_.mCoeffs.setSOLP(tanf(3.14159265f*clampf(fc,20.f,18000.f)*fsr), qq);
      float ol=filt_.process(x), or_=filt_.process(y);
      out[0]=lerp(x,ol,wet); out[1]=lerp(y,or_,wet); out+=2;
    }
  }
private:
  OnePole env_; dsp::BiQuad filt_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 7. RESO SWEEP
DEFS.append(dict(
  dir="fx07_resosweep", project="fx07_resosweep", name="RESO SWEEP", unit_id="0x07U",
  params=[P("CUTOFF",0,1023,500,assign=AX), P("RESO",0,1023,600,assign=AY),
          P("DECAY",0,1023,500), P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x4000U; }
  enum { CUTOFF=0U, RESO, DECAY, MIX, NUM_PARAMS };
  struct Params {
    float cutoff, reso, decay, mix;
    void reset(){ cutoff=500.f/1023.f; reso=600.f/1023.f; decay=500.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case CUTOFF: params_.cutoff=v/1023.f; break;
    case RESO: params_.reso=v/1023.f; break;
    case DECAY: params_.decay=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final { params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { filt_.flush(); env_.reset(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final {
    (void)id;(void)x;(void)y;
    if(ph==k_unit_touch_phase_began) env_.z=1.f; // trigger sweep
  }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    float wet=(p.mix+1.f)*0.5f;
    float basefc=150.f+p.cutoff*7000.f;
    float qq=1.f+p.reso*p.reso*24.f;
    float decay=0.999f-p.decay*0.05f; // envelope decay
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      env_.z*=decay;
      float fc=basefc*(0.2f+0.8f*env_.z+0.8f*(1.f-env_.z));
      fc=basefc*(0.3f+0.7f*env_.z);
      filt_.mCoeffs.setSOLP(tanf(3.14159265f*clampf(fc,20.f,18000.f)*fsr), qq);
      float ol=filt_.process(x), or_=filt_.process(y);
      out[0]=lerp(x,ol,wet); out[1]=lerp(y,or_,wet); out+=2;
    }
  }
private:
  dsp::BiQuad filt_; OnePole env_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 8. CRUSH DELAY
DEFS.append(dict(
  dir="fx08_crushdelay", project="fx08_crushdelay", name="CRUSH DELAY", unit_id="0x08U",
  params=[P("BITS",0,1023,500,assign=AX), P("TIME",0,1023,400,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1), P("FB",0,1023,400)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x10000U; }
  enum { BITS=0U, TIME, MIX, FB, NUM_PARAMS };
  struct Params {
    float bits, time, mix, fb;
    void reset(){ bits=500.f/1023.f; time=400.f/1023.f; mix=0.f; fb=400.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case BITS: params_.bits=v/1023.f; break;
    case TIME: params_.time=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case FB: params_.fb=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x10000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); bc_.reset(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_;
    float bits=16.f-p.bits*14.f, t=200.f+p.time*16000.f, fb=p.fb*0.85f;
    float wet=(p.mix+1.f)*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      float cx=bc_.process(x,8.f,bits), cy=bc_.process(y,8.f,bits);
      float w=dl_.readFrac(t);
      dl_.write(cx+fb*w);
      out[0]=lerp(x,w,wet); out[1]=lerp(y,w,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_; Bitcrush bc_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 9. TAPE STOP
DEFS.append(dict(
  dir="fx09_tapestop", project="fx09_tapestop", name="TAPE STOP", unit_id="0x09U",
  params=[P("RATE",0,1023,300,assign=AX), P("DEPTH",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x10000U; }
  enum { RATE=0U, DEPTH, MIX, NUM_PARAMS };
  struct Params {
    float rate, depth, mix;
    void reset(){ rate=300.f/1023.f; depth=500.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case RATE: params_.rate=v/1023.f; break;
    case DEPTH: params_.depth=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x10000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); rpos_=0.f; }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_;
    float wet=(p.mix+1.f)*0.5f;
    float depth=p.depth;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      dl_.write(x);
      // playback rate slows with depth (tape stop), reads backward past 0
      float speed=1.f-depth*1.5f;
      rpos_+=speed;
      if(rpos_<0.f) rpos_=0.f;
      float w=dl_.readFrac(rpos_);
      out[0]=lerp(x,w,wet); out[1]=lerp(y,w,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_; float rpos_=0.f;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 10. RING MOD
DEFS.append(dict(
  dir="fx10_ringmod", project="fx10_ringmod", name="RING MOD", unit_id="0x0AU",
  params=[P("FREQ",0,1023,400,assign=AX), P("AMOUNT",0,1023,700,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x4000U; }
  enum { FREQ=0U, AMOUNT, MIX, NUM_PARAMS };
  struct Params {
    float freq, amount, mix;
    void reset(){ freq=400.f/1023.f; amount=700.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case FREQ: params_.freq=v/1023.f; break;
    case AMOUNT: params_.amount=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final { params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { lfo_.reset(); dcl_.flush(); dcr_.flush(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    float fr=100.f+p.freq*p.freq*8000.f;
    lfo_.setF0(fr, fsr);
    dcl_.mCoeffs.setFODC(0.9999f); dcr_.mCoeffs.setFODC(0.9999f);
    float wet=(p.mix+1.f)*0.5f, amt=p.amount;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      lfo_.cycle(); float r=lfo_.sine_bi();
      float m=1.f-amt+amt*r;
      float ol=dcl_.process(x*m), or_=dcr_.process(y*m);
      out[0]=lerp(x,ol,wet); out[1]=lerp(y,or_,wet); out+=2;
    }
  }
private:
  dsp::SimpleLFO lfo_; dsp::BiQuad dcl_, dcr_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 11. TREMOLO
DEFS.append(dict(
  dir="fx11_tremolo", project="fx11_tremolo", name="TREMOLO", unit_id="0x0BU",
  params=[P("RATE",0,1023,300,assign=AX), P("DEPTH",0,1023,700,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x4000U; }
  enum { RATE=0U, DEPTH, MIX, NUM_PARAMS };
  struct Params {
    float rate, depth, mix;
    void reset(){ rate=300.f/1023.f; depth=700.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case RATE: params_.rate=v/1023.f; break;
    case DEPTH: params_.depth=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final { params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { lfo_.reset(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    lfo_.setF0(1.f+p.rate*12.f, fsr);
    float wet=(p.mix+1.f)*0.5f, dep=p.depth;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      lfo_.cycle(); float m=1.f-dep+dep*(lfo_.sine_bi()*0.5f+0.5f);
      out[0]=lerp(x,x*m,wet); out[1]=lerp(y,y*m,wet); out+=2;
    }
  }
private:
  dsp::SimpleLFO lfo_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 12. ACID DISTORTION
DEFS.append(dict(
  dir="fx12_distortion", project="fx12_distortion", name="ACID DISTORTION", unit_id="0x0CU",
  params=[P("DRIVE",0,1023,500,assign=AX), P("TONE",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x4000U; }
  enum { DRIVE=0U, TONE, MIX, NUM_PARAMS };
  struct Params {
    float drive, tone, mix;
    void reset(){ drive=500.f/1023.f; tone=500.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case DRIVE: params_.drive=v/1023.f; break;
    case TONE: params_.tone=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final { params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { filt_.flush(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    float dg=1.f+p.drive*p.drive*40.f;
    float fc=500.f+p.tone*8000.f;
    filt_.mCoeffs.setSOLP(tanf(3.14159265f*fc*fsr), 0.7f);
    float wet=(p.mix+1.f)*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      float dx=tanh_(x*dg), dy=tanh_(y*dg);
      float ol=filt_.process(dx), or_=filt_.process(dy);
      out[0]=lerp(x,ol,wet); out[1]=lerp(y,or_,wet); out+=2;
    }
  }
private:
  dsp::BiQuad filt_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 13. SPACE REVERB
DEFS.append(dict(
  dir="fx13_spacereverb", project="fx13_spacereverb", name="SPACE REVERB", unit_id="0x0DU",
  params=[P("SIZE",0,1023,500,assign=AX), P("DAMP",0,1023,500,assign=AY),
          P("MIX",-1000,1000,-200,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x20000U; }
  enum { SIZE=0U, DAMP, MIX, NUM_PARAMS };
  struct Params {
    float size, damp, mix;
    void reset(){ size=500.f/1023.f; damp=500.f/1023.f; mix=-200.f/1000.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case SIZE: params_.size=v/1023.f; break;
    case DAMP: params_.damp=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final {
    c1_.setMemory(b,0x4000U); c2_.setMemory(b+0x4000U,0x4000U);
    c3_.setMemory(b+0x8000U,0x4000U); c4_.setMemory(b+0xC000U,0x4000U);
    ap1_.setMemory(b+0x10000U,0x2000U); ap2_.setMemory(b+0x12000U,0x2000U);
    params_.reset(); reset();
  }
  void teardown() override final {}
  void reset() override final { c1_.clear(); c2_.clear(); c3_.clear(); c4_.clear(); ap1_.clear(); ap2_.clear(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_;
    float size=0.5f+p.size*0.45f; // feedback scale
    float damp=0.3f+p.damp*0.6f;
    float wet=(p.mix+1.f)*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      // Schroeder: 4 combs + 2 allpasses
      float r1=c1_.readFrac(1557.f*size), r2=c2_.readFrac(1617.f*size);
      float r3=c3_.readFrac(1673.f*size), r4=c4_.readFrac(1711.f*size);
      float c=(r1+r2+r3+r4)*0.25f;
      c1_.write(x+size*c); c2_.write(x+size*c); c3_.write(x+size*c); c4_.write(x+size*c);
      float a1=ap1_.readFrac(100.f); ap1_.write(c+damp*a1);
      float a2=ap2_.readFrac(50.f); ap2_.write(a1+damp*a2);
      float rv=a2;
      out[0]=lerp(x,rv,wet); out[1]=lerp(y,rv,wet); out+=2;
    }
  }
private:
  dsp::DelayLine c1_,c2_,c3_,c4_,ap1_,ap2_;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 14. STUTTER
DEFS.append(dict(
  dir="fx14_stutter", project="fx14_stutter", name="STUTTER", unit_id="0x0EU",
  params=[P("RATE",0,1023,400,assign=AX), P("FEEDBACK",0,1023,500,assign=AY),
          P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x10000U; }
  enum { RATE=0U, FEEDBACK, MIX, NUM_PARAMS };
  struct Params {
    float rate, fb, mix;
    void reset(){ rate=400.f/1023.f; fb=500.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case RATE: params_.rate=v/1023.f; break;
    case FEEDBACK: params_.fb=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x10000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); cnt_=0; anchor_=0; }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_;
    uint32_t slice=(uint32_t)(128.f+p.rate*4000.f);
    uint32_t period=slice*2;
    float fb=p.fb*0.8f, wet=(p.mix+1.f)*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      dl_.write(x); ++w_;
      ++cnt_;
      if(cnt_>=period){ cnt_=0; anchor_=w_-slice; }
      uint32_t off=w_-anchor_; if(off>slice) off=slice; if(off<1) off=1;
      float s=dl_.read(off);
      float fs=s+fb*last_; last_=fs;
      out[0]=lerp(x,fs,wet); out[1]=lerp(y,fs,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_; uint32_t w_=0, cnt_=0, anchor_=0; float last_=0.f;
  Params params_;
};
'''))

# ---------------------------------------------------------------- 15. FILTER DRIVE
DEFS.append(dict(
  dir="fx15_filterdrive", project="fx15_filterdrive", name="FILTER DRIVE", unit_id="0x0FU",
  params=[P("CUTOFF",0,1023,500,assign=AX), P("DRIVE",0,1023,500,assign=AY),
          P("RESO",0,1023,500), P("MIX",-1000,1000,0,DRYWET,ADEPTH,LIN,BIP,1,1)],
  effect_h=PRE + '''
class Effect : public Processor {
public:
  uint32_t getBufferSize() const override final { return 0x4000U; }
  enum { CUTOFF=0U, DRIVE, RESO, MIX, NUM_PARAMS };
  struct Params {
    float cutoff, drive, reso, mix;
    void reset(){ cutoff=500.f/1023.f; drive=500.f/1023.f; reso=500.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case CUTOFF: params_.cutoff=v/1023.f; break;
    case DRIVE: params_.drive=v/1023.f; break;
    case RESO: params_.reso=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    default: break; }
  }
  void init(float* b) override final { params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { filt_.flush(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    float dg=1.f+p.drive*p.drive*30.f;
    float fc=100.f+p.cutoff*p.cutoff*9000.f;
    float qq=1.f+p.reso*p.reso*20.f;
    filt_.mCoeffs.setSOLP(tanf(3.14159265f*fc*fsr), qq);
    float wet=(p.mix+1.f)*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=tanh_(in[0]*dg), y=tanh_(in[1]*dg); in+=2;
      float ol=filt_.process(x), or_=filt_.process(y);
      out[0]=lerp(in[0],ol,wet); out[1]=lerp(in[1],or_,wet); out+=2;
    }
  }
private:
  dsp::BiQuad filt_;
  Params params_;
};
'''))