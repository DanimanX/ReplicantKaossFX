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
