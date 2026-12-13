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
  enum { TIME=0U, FEEDBACK, MIX, DRIVE, NUM_PARAMS };
  struct Params {
    float time, fb, mix, drive;
    void reset(){ time=400.f/1023.f; fb=500.f/1023.f; mix=0.f; drive=200.f/1023.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case TIME: params_.time=v/1023.f; break;
    case FEEDBACK: params_.fb=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case DRIVE: params_.drive=v/1023.f; break;
    default: break; }
  }
  void init(float* b) override final { dl_.setMemory(b,0x10000U); params_.reset(); reset(); }
  void teardown() override final {}
  void reset() override final { dl_.clear(); filt_.flush(); }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final { (void)id;(void)ph;(void)x;(void)y; }
  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    float t=200.f+p.time*20000.f, fb=p.fb*0.92f;
    float cutoff=1200.f+(1.f-p.time)*6000.f;
    filt_.mCoeffs.setSOLP(tanf(3.14159265f*cutoff*fsr), 2.f);
    float wet=(p.mix+1.f)*0.5f, dg=1.f+p.drive*p.drive*20.f;
    for(uint32_t f=0;f<frames;++f){
      float x=tanh_(in[0]*dg), y=tanh_(in[1]*dg); in+=2;
      float wl=dl_.readFrac(t), wr=dl_.readFrac(t);
      // stereo: offset right channel slightly
      wr=dl_.readFrac(t*0.98f+50.f);
      float ol=filt_.process(wl), or_=filt_.process(wr);
      dl_.write(x+fb*ol);
      out[0]=lerp(x,ol,wet); out[1]=lerp(y,or_,wet); out+=2;
    }
  }
private:
  dsp::DelayLine dl_; dsp::BiQuad filt_;
  Params params_;
};
