#pragma once
#include "granular.h"
#include "noise.h"
#include "rhythm.h"
#include "spectral.h"
#include "mod.h"
#include "fx.h"
namespace hd {
struct Transport { double bpm=120, ppq=0; bool playing=false; };

class Engine {
public:
  Granulator gran;
  std::atomic<float> meterOut{0}, meterLfo{0};
  void prepare(double rate){ sr=(float)rate; gran.prepare(sr); noise.prepare(sr); rhythm.prepare(sr); spectral.prepare(sr); fx.prepare(sr); vowelF.prepare(sr);
    for(auto& d:dry) d.prepare(spectral.size); reset(); }
  int latency() const { return spectral.size; }
  void setSeed(uint32_t s){ seedVal=s; gran.seed(s); noise.seed(s); rhythm.seed(s); mod.seed(s); }
  void reset(){ phase=0; gran.reset(); noise.reset(); rhythm.reset(); spectral.reset(); fx.reset(); mod.reset(); vowelF.reset(); for(auto& d:dry) d.clear();
    for(auto& x:dc) x.reset(); for(auto& x:fbDc) x.reset(); fbL=fbR=0; beats=0; first=true; inPeak=0; setSeed(seedVal); }

  // Real-time safe: no allocation, no locks. `r` may equal `l` for mono.
  void process(const Values& p,const Transport& tr,float* l,float* r,int n){
    double bpm=std::clamp(tr.bpm,20.0,400.0), perSample=bpm/60.0/sr;
    if(tr.playing) beats=tr.ppq;
    bool mono=l==r;
    for(int start=0;start<n;){
      int len=std::min(32-phase,n-start);
      if(phase==0){ mod.apply(p,cur,beats,32,sr,inPeak,rhythm.currentStep); inPeak=0;
        fx.update(cur,bpm); vowelF.update(cur[vowel]); gran.setNorm(cur);
        if(first){ mixS=cur[mix]; outS=dbGain(cur[output]); glS=cur[grainLevel]; thS=cur[through]; first=false; } }
      for(int i=start;i<start+len;++i){
        float il=l[i], ir=r[i];
        if(!std::isfinite(il)) il=0; if(!std::isfinite(ir)) ir=0;
        il=std::clamp(il,-8.f,8.f); ir=std::clamp(ir,-8.f,8.f);
        float in=(il+ir)*0.5f; inPeak=std::max(inPeak,std::abs(in));
        mixS+=(cur[mix]-mixS)*0.002f; outS+=(dbGain_(cur[output])-outS)*0.002f; glS+=(cur[grainLevel]-glS)*0.002f; thS+=(cur[through]-thS)*0.002f;
        if(cur[freeze]<0.5f) gran.cap.write(il+fbL, ir+fbR);
        gran.schedule(cur);
        float gL,gR; gran.render(gL,gR);
        float nL,nR; noise.render(cur,in,nL,nR);
        fbL=std::tanh(fbDc[0].tick(gL*cur[grainFb])); fbR=std::tanh(fbDc[1].tick(gR*cur[grainFb]));
        float wl=gL*glS+nL+il*thS, wr=gR*glS+nR+ir*thS;
        rhythm.process(cur,beats,bpm,gran,wl,wr);
        spectral.process(cur,wl,wr);
        vowelF.process(cur[vowelAmt],wl,wr);
        fx.process(cur,wl,wr);
        dry[0].push(il); dry[1].push(ir);
        float dl=dry[0].at(spectral.size+1), dr=dry[1].at(spectral.size+1);
        float ol=(dl+(wl-dl)*mixS)*outS, orr=(dr+(wr-dr)*mixS)*outS;
        ol=limit(dc[0].tick(ol)); orr=limit(dc[1].tick(orr));
        if(!std::isfinite(ol)||!std::isfinite(orr)){ reset(); ol=orr=0; }
        if(mono) l[i]=(ol+orr)*0.5f; else { l[i]=ol; r[i]=orr; }
        beats+=perSample;
      }
      start+=len; phase=(phase+len)%32;
    }
    gran.publish();
    float pk=0; for(int i=0;i<n;++i) pk=std::max(pk,std::abs(l[i])); meterOut.store(pk); meterLfo.store(mod.lfoValue[0]);
  }
private:
  NoiseCloud noise; Rhythm rhythm; Spectral spectral; FxChain fx; Vowel vowelF; Modulation mod; Values cur;
  Ring dry[2]; DcBlock dc[2], fbDc[2]; float sr=48000, fbL=0,fbR=0, inPeak=0, mixS=0,outS=1,glS=1,thS=0, lastDb=1e9f, lastGain=1; double beats=0; int phase=0; bool first=true; uint32_t seedVal=1;
  static float dbGain(float db){ return std::pow(10.f,db/20.f); }
  float dbGain_(float db){ if(db!=lastDb){ lastDb=db; lastGain=dbGain(db); } return lastGain; }
  // Transparent below -2 dBFS, never exceeds 0 dBFS.
  static float limit(float x){ float a=std::abs(x); if(a<=0.8f) return x; return std::copysign(0.8f+0.2f*std::tanh((a-0.8f)*5.f),x); }
};
}
