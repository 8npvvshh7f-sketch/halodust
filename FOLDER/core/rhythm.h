#pragma once
#include "granular.h"
namespace hd {
inline float divisionBeats(int d){ static const float t[]={2,1,2.f/3,0.75f,0.5f,1.f/3,0.25f,1.f/6,0.125f,0.0625f}; return t[std::clamp(d,0,9)]; }
inline bool euclid(long long step,int steps,int hits,int rot){
  steps=std::max(1,steps); hits=std::clamp(hits,0,steps); long long k=((step+rot)%steps+steps)%steps; return (k*hits)%steps < hits; }

// Tempo-locked gate, stutter, skip and grain bursts. All random decisions come
// from a hash of (seed, step number), so a song position always sounds the same.
class Rhythm {
public:
  void prepare(float rate){ sr=rate; for(auto& r:hist) r.prepare((int)(sr*8)); reset(); }
  void reset(){ for(auto& r:hist) r.clear(); lastStep=-1000000; gateNow=1; xfade=0; mode=0; t=0; }
  void seed(uint32_t s){ baseSeed=s; lastStep=-1000000; }
  int currentStep=0;

  void process(const Values& p,double beats,double bpm,Granulator& gran,float& l,float& r){
    double div=divisionBeats((int)p[rhythmDiv]);
    long long step=(long long)std::floor(beats/div);
    int stepLen=std::max(64,std::min((int)(div*60.0/bpm*sr),(int)(sr*3)));
    if(step!=lastStep){ newStep(p,step,stepLen,gran); lastStep=step; }
    hist[0].push(l); hist[1].push(r);
    float ol=l,orr=r;
    if(mode!=0){
      // Read `sliceLen` samples repeatedly from a slice recorded before this step.
      int k=t%sliceLen; int q=reversed? sliceLen-1-k : k;
      int delay=sliceStart + (t+1) - q;            // distance behind the write head
      delay=std::clamp(delay,1,hist[0].mask-4);
      float edge=std::min(1.f,std::min(k,sliceLen-k)/(0.002f*sr));
      float wl=hist[0].at(delay)*edge, wr=hist[1].at(delay)*edge;
      float in=std::min(1.f,t/(0.003f*sr)), out=std::min(1.f,std::max(0,stepLen-t)/(0.003f*sr)), x=std::min(in,out);
      ol=l+(wl-l)*x; orr=r+(wr-r)*x; }
    ++t;
    float target=1.f-p[gate]*(hitNow?0.f:1.f);
    gateNow+=(target-gateNow)*std::min(1.f,1.f/(0.002f*sr));
    l=ol*gateNow; r=orr*gateNow;
  }
private:
  Ring hist[2]; float sr=48000,gateNow=1,xfade=0; long long lastStep=0; uint32_t baseSeed=1;
  int mode=0,t=0,sliceLen=1,sliceStart=0; bool reversed=false,hitNow=true;

  void newStep(const Values& p,long long step,int stepLen,Granulator& gran){
    Rng g; g.seed(baseSeed ^ (uint32_t)(step*2246822519u));
    currentStep=(int)(((step%(int)p[steps])+(int)p[steps])%(int)p[steps]);
    hitNow=euclid(step,(int)p[steps],(int)p[hits],(int)p[rotate]);
    bool poly=(int)p[polyHits]>0 && euclid(step,(int)p[polySteps],(int)p[polyHits],0);
    t=0; mode=0; reversed=false;
    float uStut=g.uni(), uRev=g.uni(), uSkip=g.uni(), uRep=g.uni(), uBack=g.uni();
    if(uStut<p[stutter]){ mode=1; int reps=1+(int)(uRep*p[repeats]); reps=std::min(reps,(int)p[repeats]);
      sliceLen=std::max((int)(0.006f*sr),stepLen/std::max(1,reps)); sliceStart=sliceLen; }
    if(uSkip<p[skip]){ mode=2; int jump=1+(int)(uBack*7); sliceLen=stepLen;
      sliceStart=std::min(stepLen*jump,(int)(sr*7)); }
    if(mode!=0) reversed=uRev<p[revRepeat];
    int trig=(int)p[grainSync];
    bool fire= trig==1 || (trig==2 && hitNow);
    if(fire) gran.burstNow(p,(int)p[burst],stepLen);
    if(poly) gran.burstNow(p,(int)p[burst],stepLen/3);
  }
};
}
