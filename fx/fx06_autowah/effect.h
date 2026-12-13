#pragma once
#include <cmath>
#include "processor.h"
#include "unit_genericfx.h"
#include "dsp/delayline.hpp"
#include "dsp/biquad.hpp"
#include "dsp/simplelfo.hpp"
#include "utils/float_math.h"
#include "fx_dsp.hpp"
using namespace fx;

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
