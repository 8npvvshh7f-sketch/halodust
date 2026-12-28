#pragma once
#include "rhythm.h"
namespace hd {
class Modulation {
public:
  float lfoValue[3]{}, envValue=0, shValue=0;
  void reset(){ for(auto& v:freePhase) v=0; envValue=shValue=0; lastSh=-1; }
  void seed(uint32_t s){ base=s; }
  // Called once per control block. Writes modulated values into `out`.
  void apply(const Values& p,Values& out,double beats,int n,float sr,float inPeak,int step){
    float sp=p[envSpeed];
    float tau= inPeak>envValue ? 0.002f+0.08f*(1-sp) : 0.03f+0.6f*(1-sp);
    envValue+=(std::min(1.f,inPeak*2)-envValue)*(1-std::exp(-n/(tau*sr)));
    if(step!=lastSh){ lastSh=step; Rng g; g.seed(base^(uint32_t)((long long)std::floor(beats*64)*2654435761u)); shValue=g.bi(); }
    static const float cycle[]={0,16,4,2,1,0.5f,0.25f};
    for(int i=0;i<3;++i){
      int o=i*4; int shape=(int)p[lfo1Shape+o], sync=(int)p[lfo1Sync+o];
      double ph;
      if(sync==0){ freePhase[i]+=p[lfo1Rate+o]*n/sr; ph=freePhase[i]; } else ph=beats/cycle[sync];
      ph+=p[lfo1Phase+o];
      long long cyc=(long long)std::floor(ph); float x=(float)(ph-cyc), v=0;
      auto rnd=[&](long long c){ Rng g; g.seed(base+(uint32_t)(c*40503u)+(uint32_t)i*7919u); return g.bi(); };
      switch(shape){
        case 0: v=std::sin(2*kPi*x); break; case 1: v=1-4*std::abs(x-0.5f); break; case 2: v=x<0.5f?1.f:-1.f; break;
        case 3: v=2*x-1; break; case 4: v=1-2*x; break; case 5: v=rnd(cyc); break;
        case 6: { float a=rnd(cyc), b=rnd(cyc+1), s=x*x*(3-2*x); v=a+(b-a)*s; } break;
        default: v=p[step1+std::min(15,(int)(x*16))]; }
      lfoValue[i]=v; }
    out=p;
    for(int s=0;s<8;++s){
      int o=s*3; int src=(int)p[mod1Src+o]; if(src==0) continue;
      float amt=p[mod1Amt+o]; if(amt==0) continue;
      int d=destParam((int)p[mod1Dst+o]);
      float v= src<=3?lfoValue[src-1] : src==4?envValue : shValue;
      out[d]=fromNorm(d,toNorm(d,out[d])+v*amt);
    }
  }
private: double freePhase[3]{}; int lastSh=-1; uint32_t base=1;
};
}
