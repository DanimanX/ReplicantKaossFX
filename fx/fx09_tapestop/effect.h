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
