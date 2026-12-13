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
