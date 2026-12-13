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
  enum { GRAINS=0U, DENSITY, MIX, SIZE, NUM_PARAMS };
  struct Params {
    float grains, density, mix, size;
    void reset(){ grains=400.f/1023.f; density=500.f/1023.f; mix=0.f; size=500.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case GRAINS: params_.grains=v/1023.f; break;
    case DENSITY: params_.density=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case SIZE: params_.size=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { buf_.setMemory(b,0x10000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { buf_.clear(); w_=0; lcg_=0x12345678u; }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_;
    // grain length 256..8192 samples, hop derived from density
    uint32_t glen=(uint32_t)(256.f+p.size*7900.f);
    float wet=(p.mix+1.f)*0.5f;
    float dens=0.2f+p.density*0.8f;
    for(uint32_t f=0;f<frames;++f){
      float x=in[0], y=in[1]; in+=2;
      buf_.write(x); ++w_;
      // random grain read heads
      lcg_=lcg_*1664525u+1013904223u;
      uint32_t r1=(lcg_>>16)%(w_?w_:1);
      lcg_=lcg_*1664525u+1013904223u;
      uint32_t r2=(lcg_>>16)%(w_?w_:1);
      float g1=buf_.read(r1), g2=buf_.read(r2);
      float grain=(g1+g2)*0.5f;
      // amplitude gate (grain envelope)
      float env=sinf(3.14159265f*(float)((w_>>3)%64)/64.f);
      float wetv=grain*env*dens;
      out[0]=lerp(x,wetv,wet); out[1]=lerp(y,wetv,wet); out+=2;
    }
  }
private:
  dsp::DelayLine buf_; uint32_t w_=0, lcg_=0x12345678u;
  Params params_;
};
