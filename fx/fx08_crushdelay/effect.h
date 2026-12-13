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
