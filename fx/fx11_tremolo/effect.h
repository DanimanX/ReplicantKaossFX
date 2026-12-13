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
