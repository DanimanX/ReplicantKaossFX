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
