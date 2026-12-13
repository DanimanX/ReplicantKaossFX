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
  enum { RATE=0U, DEPTH, MIX, FB, NUM_PARAMS };
  struct Params {
    float rate, depth, mix, fb;
    void reset(){ rate=300.f/1023.f; depth=500.f/1023.f; mix=0.f; fb=300.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case RATE: params_.rate=v/1023.f; break;
    case DEPTH: params_.depth=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case FB: params_.fb=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x4000U); dr_.setMemory(b+0x4000U,0x4000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); dr_.clear(); filt_.flush(); lfo_.reset(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    lfo_.setF0(0.4f+p.rate*2.f, fsr);
    float base=250.f+p.rate*900.f, dep=p.depth*450.f;
    float cutoff=800.f+p.rate*4000.f, q=4.f;
    filt_.mCoeffs.setSOLP(tanf(3.14159265f*cutoff*fsr), q);
    float wet=(p.mix+1.f)*0.5f, fb=p.fb*0.7f;
    for(uint32_t f=0;f<frames;++f){
      float xl=in[0], xr=in[1]; in+=2;
      lfo_.cycle(); float m=lfo_.sine_bi();
      float wl=dl_.readFrac(base+m*dep), wr=dr_.readFrac(base-m*dep);
      dl_.write(xl+fb*wl); dr_.write(xr+fb*wr);
      float ol=filt_.process(wl), or_=filt_.process(wr);
      out[0]=lerp(xl,ol,wet); out[1]=lerp(xr,or_,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_, dr_; dsp::BiQuad filt_; dsp::SimpleLFO lfo_;
  Params params_;
};
