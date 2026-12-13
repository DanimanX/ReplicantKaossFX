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
