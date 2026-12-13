#pragma once
// ACID MULTIFX - 15 acid FX in one unit, MODE-selected. NTS-3 kaoss pad kit.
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
  uint32_t getBufferSize() const override final { return 0x28000U; }
  enum { MODE=0U, X, Y, MIX, C4, C5, C6, C7, NUM_PARAMS };
  enum { M_CHORUS=0, M_DUBDELAY, M_GRANULAR, M_PHASER, M_FLANGER, M_AUTOWAH,
         M_RESOSWEEP, M_CRUSHDELAY, M_TAPESTOP, M_RINGMOD, M_TREMOLO,
         M_DISTORTION, M_REVERB, M_STUTTER, M_FILTERDRIVE, NUM_MODES };

  struct Params {
    int mode; float x, y, mix, c4, c5, c6, c7;
    void reset(){ mode=0; x=300.f/1023.f; y=500.f/1023.f; mix=0.f; c4=300.f/1023.f; c5=500.f/1023.f; c6=500.f/1023.f; c7=500.f/1023.f; }
    Params(){ reset(); }
  };

  inline void setParameter(uint8_t i, int32_t v) override final {
    switch(i){
    case MODE: params_.mode=clampf(v,0,NUM_MODES-1); break;
    case X: params_.x=v/1023.f; break;
    case Y: params_.y=v/1023.f; break;
    case MIX: params_.mix=v/1000.f; break;
    case C4: params_.c4=v/1023.f; break;
    case C5: params_.c5=v/1023.f; break;
    case C6: params_.c6=v/1023.f; break;
    case C7: params_.c7=v/1023.f; break;
    default: break; }
  }

  inline const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *names[NUM_MODES] = {
      "ACID CHORUS","DUB DELAY","GRANULAR","ACID PHASER","FLANGER","AUTO WAH",
      "RESO SWEEP","CRUSH DELAY","TAPE STOP","RING MOD","TREMOLO","DISTORTION",
      "SPACE REVERB","STUTTER","FILTER DRIVE"
    };
    if (index==MODE && value>=0 && value<NUM_MODES) return names[value];
    return nullptr;
  }

  void init(float* b) override final {
    dlA.setMemory(b,0x4000U);        dlB.setMemory(b+0x4000U,0x4000U);
    dlC.setMemory(b+0x8000U,0x8000U);
    dlD.setMemory(b+0x10000U,0x4000U); dlE.setMemory(b+0x14000U,0x4000U);
    dlF.setMemory(b+0x18000U,0x4000U); dlG.setMemory(b+0x1C000U,0x4000U);
    ap1.setMemory(b+0x20000U,0x2000U); ap2.setMemory(b+0x22000U,0x2000U);
    params_.reset(); reset();
  }
  void teardown() override final {}
  void reset() override final {
    dlA.clear(); dlB.clear(); dlC.clear(); dlD.clear(); dlE.clear(); dlF.clear(); dlG.clear();
    ap1.clear(); ap2.clear(); lp.flush(); dc1.flush(); dc2.flush();
    for(int i=0;i<4;++i) ap[i].flush();
    lfo.reset(); env.reset(); bc.reset();
    w_=cnt_=anchor_=0; rpos_=0.f; last_=0.f; lcg_=0x12345678u;
  }
  void resume() override final {} void suspend() override final {}
  inline void touchEvent(uint8_t id,uint8_t ph,uint32_t x,uint32_t y) override final {
    (void)id;(void)x;(void)y;
    if(ph==k_unit_touch_phase_began && params_.mode==M_RESOSWEEP) env.z=1.f;
  }

  void process(const float* __restrict in, float* __restrict out, uint32_t frames) override final {
    const Params p=params_; const float fsr=1.f/48000.f;
    const float wet=(p.mix+1.f)*0.5f;
    switch(p.mode){

    case M_CHORUS: {
      lfo.setF0(0.4f+p.x*2.f, fsr);
      float base=250.f+p.x*900.f, dep=p.y*450.f, fb=p.c4*0.7f;
      lp.mCoeffs.setSOLP(tanf(3.14159265f*(800.f+p.x*4000.f)*fsr), 4.f);
      for(uint32_t f=0;f<frames;++f){
        float xl=in[0], xr=in[1]; in+=2;
        lfo.cycle(); float m=lfo.sine_bi();
        float wl=dlA.readFrac(base+m*dep), wr=dlB.readFrac(base-m*dep);
        dlA.write(xl+fb*wl); dlB.write(xr+fb*wr);
        out[0]=lerp(xl,lp.process(wl),wet); out[1]=lerp(xr,lp.process(wr),wet); out+=2;
      }
      break; }

    case M_DUBDELAY: {
      float t=200.f+p.x*20000.f, fb=p.y*0.92f, dg=1.f+p.c4*p.c4*20.f;
      lp.mCoeffs.setSOLP(tanf(3.14159265f*(1200.f+(1.f-p.x)*6000.f)*fsr), 2.f);
      for(uint32_t f=0;f<frames;++f){
        float x=tanh_(in[0]*dg), y=tanh_(in[1]*dg); in+=2;
        float wl=dlC.readFrac(t), wr=dlC.readFrac(t*0.98f+50.f);
        float ol=lp.process(wl), orr=lp.process(wr);
        dlC.write(x+fb*ol);
        out[0]=lerp(x,ol,wet); out[1]=lerp(y,orr,wet); out+=2;
      }
      break; }

    case M_GRANULAR: {
      uint32_t glen=(uint32_t)(256.f+p.c4*7900.f); (void)glen;
      float dens=0.2f+p.y*0.8f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        dlC.write(x); ++w_;
        lcg_=lcg_*1664525u+1013904223u; uint32_t r1=(lcg_>>16)%(w_?w_:1);
        lcg_=lcg_*1664525u+1013904223u; uint32_t r2=(lcg_>>16)%(w_?w_:1);
        float grain=(dlC.read(r1)+dlC.read(r2))*0.5f;
        float envv=sinf(3.14159265f*(float)((w_>>3)%64)/64.f);
        out[0]=lerp(x,grain*envv*dens,wet); out[1]=lerp(y,grain*envv*dens,wet); out+=2;
      }
      break; }

    case M_PHASER: {
      lfo.setF0(0.3f+p.x*3.f, fsr);
      float fbk=p.c4*0.5f, qq=1.f+p.y*8.f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0]; in+=2; x+=fbk*last_;
        lfo.cycle(); float m=lfo.sine_bi()*0.5f+0.5f;
        float k=tanf(3.14159265f*(200.f+m*6000.f)*fsr);
        float y=x; for(int i=0;i<4;++i){ ap[i].mCoeffs.setSOAP1(k,qq); y=ap[i].process(y); }
        last_=y; out[0]=lerp(x,y,wet); out[1]=out[0]; out+=2;
      }
      break; }

    case M_FLANGER: {
      lfo.setF0(0.2f+p.x*1.5f, fsr);
      float dep=p.y*600.f, fb=p.c4*0.8f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        lfo.cycle(); float w=dlC.readFrac(150.f+lfo.sine_bi()*dep);
        dlC.write(x+fb*w);
        out[0]=lerp(x,w,wet); out[1]=lerp(y,w,wet); out+=2;
      }
      break; }

    case M_AUTOWAH: {
      float basefc=300.f+p.c4*3000.f, qq=2.f+p.y*15.f, sens=0.5f+p.x*8.f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        env.process(si_fabsf(x),0.001f);
        float e=clampf(env.z*sens,0.f,1.f);
        lp.mCoeffs.setSOLP(tanf(3.14159265f*clampf(basefc*(1.f+e*6.f),20.f,18000.f)*fsr), qq);
        out[0]=lerp(x,lp.process(x),wet); out[1]=lerp(y,lp.process(y),wet); out+=2;
      }
      break; }

    case M_RESOSWEEP: {
      float basefc=150.f+p.x*7000.f, qq=1.f+p.y*p.y*24.f, decay=0.999f-p.c4*0.05f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        env.z*=decay;
        float fc=basefc*(0.3f+0.7f*env.z);
        lp.mCoeffs.setSOLP(tanf(3.14159265f*clampf(fc,20.f,18000.f)*fsr), qq);
        out[0]=lerp(x,lp.process(x),wet); out[1]=lerp(y,lp.process(y),wet); out+=2;
      }
      break; }

    case M_CRUSHDELAY: {
      float bits=16.f-p.x*14.f, t=200.f+p.y*16000.f, fb=p.c4*0.85f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        float cx=bc.process(x,8.f,bits), cy=bc.process(y,8.f,bits);
        float w=dlC.readFrac(t); dlC.write(cx+fb*w);
        out[0]=lerp(x,w,wet); out[1]=lerp(y,w,wet); out+=2;
      }
      break; }

    case M_TAPESTOP: {
      float depth=p.y;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        dlC.write(x); rpos_+=1.f-depth*1.5f; if(rpos_<0.f) rpos_=0.f;
        float w=dlC.readFrac(rpos_);
        out[0]=lerp(x,w,wet); out[1]=lerp(y,w,wet); out+=2;
      }
      break; }

    case M_RINGMOD: {
      float fr=100.f+p.x*p.x*8000.f, amt=p.y;
      lfo.setF0(fr, fsr);
      dc1.mCoeffs.setFODC(0.9999f); dc2.mCoeffs.setFODC(0.9999f);
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        lfo.cycle(); float m=1.f-amt+amt*lfo.sine_bi();
        out[0]=lerp(x,dc1.process(x*m),wet); out[1]=lerp(y,dc2.process(y*m),wet); out+=2;
      }
      break; }

    case M_TREMOLO: {
      lfo.setF0(1.f+p.x*12.f, fsr);
      float dep=p.y;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        lfo.cycle(); float m=1.f-dep+dep*(lfo.sine_bi()*0.5f+0.5f);
        out[0]=lerp(x,x*m,wet); out[1]=lerp(y,y*m,wet); out+=2;
      }
      break; }

    case M_DISTORTION: {
      float dg=1.f+p.x*p.x*40.f;
      lp.mCoeffs.setSOLP(tanf(3.14159265f*(500.f+p.y*8000.f)*fsr), 0.7f);
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        out[0]=lerp(x,lp.process(tanh_(x*dg)),wet); out[1]=lerp(y,lp.process(tanh_(y*dg)),wet); out+=2;
      }
      break; }

    case M_REVERB: {
      float size=0.5f+p.x*0.45f, damp=0.3f+p.y*0.6f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        float c=(dlD.readFrac(1557.f*size)+dlE.readFrac(1617.f*size)+dlF.readFrac(1673.f*size)+dlG.readFrac(1711.f*size))*0.25f;
        dlD.write(x+size*c); dlE.write(x+size*c); dlF.write(x+size*c); dlG.write(x+size*c);
        float a1=ap1.readFrac(100.f); ap1.write(c+damp*a1);
        float a2=ap2.readFrac(50.f); ap2.write(a1+damp*a2);
        out[0]=lerp(x,a2,wet); out[1]=lerp(y,a2,wet); out+=2;
      }
      break; }

    case M_STUTTER: {
      uint32_t slice=(uint32_t)(128.f+p.x*4000.f), period=slice*2;
      float fb=p.y*0.8f;
      for(uint32_t f=0;f<frames;++f){
        float x=in[0], y=in[1]; in+=2;
        dlC.write(x); ++w_; ++cnt_;
        if(cnt_>=period){ cnt_=0; anchor_=w_-slice; }
        uint32_t off=w_-anchor_; if(off>slice) off=slice; if(off<1) off=1;
        float fs=dlC.read(off)+fb*last_; last_=fs;
        out[0]=lerp(x,fs,wet); out[1]=lerp(y,fs,wet); out+=2;
      }
      break; }

    case M_FILTERDRIVE: {
      float dg=1.f+p.x*p.x*30.f, qq=1.f+p.c4*p.c4*20.f;
      lp.mCoeffs.setSOLP(tanf(3.14159265f*(100.f+p.y*p.y*9000.f)*fsr), qq);
      for(uint32_t f=0;f<frames;++f){
        float xl=in[0], xr=in[1]; in+=2;
        float x=tanh_(xl*dg), y=tanh_(xr*dg);
        out[0]=lerp(xl,lp.process(x),wet); out[1]=lerp(xr,lp.process(y),wet); out+=2;
      }
      break; }

    default: break;
    }
  }

private:
  dsp::DelayLine dlA,dlB,dlC,dlD,dlE,dlF,dlG,ap1,ap2;
  dsp::BiQuad lp, dc1, dc2, ap[4];
  dsp::SimpleLFO lfo;
  Bitcrush bc; OnePole env;
  uint32_t w_=0, cnt_=0, anchor_=0, lcg_=0x12345678u;
  float rpos_=0.f, last_=0.f;
  Params params_;
};