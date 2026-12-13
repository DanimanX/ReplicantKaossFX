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
