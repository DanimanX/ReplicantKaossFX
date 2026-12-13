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
  enum { CUTOFF=0U, DRIVE, RESO, MIX, NUM_PARAMS };
  struct Params {
    float cutoff, drive, reso, mix;
    void reset(){ cutoff=500.f/1023.f; drive=500.f/1023.f; reso=500.f/1023.f; mix=0.f; }
    Params(){ reset(); }
  };
  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case CUTOFF: params_.cutoff=v/1023.f; break;
    case DRIVE: params_.drive=v/1023.f; break;
    case RESO: params_.reso=v/1023.f; break;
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
    float dg=1.f+p.drive*p.drive*30.f;
    float fc=100.f+p.cutoff*p.cutoff*9000.f;
    float qq=1.f+p.reso*p.reso*20.f;
    filt_.mCoeffs.setSOLP(tanf(3.14159265f*fc*fsr), qq);
    float wet=(p.mix+1.f)*0.5f;
    for(uint32_t f=0;f<frames;++f){
      float x=tanh_(in[0]*dg), y=tanh_(in[1]*dg); in+=2;
      float ol=filt_.process(x), or_=filt_.process(y);
      out[0]=lerp(in[0],ol,wet); out[1]=lerp(in[1],or_,wet); out+=2;
    }
  }
private:
  dsp::BiQuad filt_;
  Params params_;
};
