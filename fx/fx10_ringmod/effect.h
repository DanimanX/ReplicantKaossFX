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
