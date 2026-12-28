#pragma once
#include "dsp.h"
#include "params.h"
#include <atomic>
namespace hd {

struct EnvTables {
  static constexpr int N=1024; float t[4][N+1];
  EnvTables(){ for(int i=0;i<=N;++i){ float x=(float)i/N, edge=std::min(1.f,std::min(x,1-x)*50.f);
    t[0][i]=0.5f-0.5f*std::cos(2*kPi*x);
    float g=std::exp(-18.f*(x-0.5f)*(x-0.5f)), g0=std::exp(-4.5f); t[1][i]=(g-g0)/(1-g0);
    t[2][i]=std::exp(-5.f*x)*edge; t[3][i]=std::exp(-5.f*(1-x))*edge; } }
  float get(int shape,float x,float skew) const {
    if(shape==4) { float y = x<skew ? x/skew : (1-x)/(1-skew); return y*y*(3-2*y); }
    float p=x*N; int i=std::min((int)p,N-1); return t[shape][i]+(t[shape][i+1]-t[shape][i])*(p-i); }
};

// Three copies of the recorded audio: full band, and two band-limited ones so
// that grains pitched upwards do not fold high frequencies back down.
struct Capture {
  static constexpr int levels=3;
  std::vector<float> b[levels][2]; Svf aa[levels-1][2][2]; int size=0, mask=0, w=0;
  void prepare(float sr){ size=1; while(size<(int)(sr*9)) size<<=1; mask=size-1; w=0;
    for(auto& l:b) for(auto& c:l) c.assign((size_t)size,0.f);
    for(int l=0;l<levels-1;++l) for(int c=0;c<2;++c){ float f=sr*(l==0?0.21f:0.105f);
      aa[l][c][0]=Svf(); aa[l][c][1]=Svf(); aa[l][c][0].set(f,0.541f,sr); aa[l][c][1].set(f,1.307f,sr); } }
  void write(float l,float r){ float in[2]={l,r};
    for(int c=0;c<2;++c){ b[0][c][(size_t)w]=in[c];
      for(int lv=0;lv<levels-1;++lv){ aa[lv][c][0].tick(in[c]); aa[lv][c][1].tick(aa[lv][c][0].lp); b[lv+1][c][(size_t)w]=aa[lv][c][1].lp; } }
    w=(w+1)&mask; }
};

struct Grain { bool on=false; double pos=0, rate=1; int age=0, len=1, level=0, env=0; float gl=0.7f, gr=0.7f, skew=0.5f, pitch=0; };

struct GrainView { std::atomic<float> age{-1}, where{0}, pitch{0}, pan{0}; };

class Granulator {
public:
  static constexpr int maxGrains=256, views=96;
  Capture cap; GrainView view[views];
  void prepare(float rate){ sr=rate; cap.prepare(rate); reset(); }
  void reset(){ for(auto& g:grains) g.on=false; countdown=0; active=0; norm=1; for(auto& l:cap.aa) for(auto& c:l) for(auto& f:c) f.reset(); cap.w=0; for(int l=0;l<3;++l) for(auto& c:cap.b[l]) std::fill(c.begin(),c.end(),0.f); }
  void seed(uint32_t s){ rng.seed(s); }

  // Advances the free-running scheduler by one sample.
  void schedule(const Values& p){
    if((int)p[grainSync]!=0) return;
    if(--countdown<=0){ spawn(p,0);
      float interval=sr/p[density];
      float j=p[jitter]; float r=-std::log(std::max(rng.uni(),1e-4f));
      countdown=std::max(1.f,interval*((1-j)+j*r)); }
  }
  void burstNow(const Values& p,int count,int spanSamples){
    for(int i=0;i<count;++i){ int delay = count>1 ? (int)(spanSamples*(i+p[jitter]*rng.uni())/count) : 0; spawn(p,delay); } }

  void render(float& outL,float& outR){
    float l=0,r=0; int n=0;
    for(auto& g:grains){ if(!g.on) continue; ++n;
      if(g.age<0){ ++g.age; continue; }
      float x=(float)g.age/(float)g.len;
      float e=env.get(g.env,x,g.skew);
      l+=hermite(cap.b[g.level][0].data(),cap.mask,g.pos)*e*g.gl;
      r+=hermite(cap.b[g.level][1].data(),cap.mask,g.pos)*e*g.gr;
      g.pos+=g.rate; if(g.pos<0) g.pos+=cap.size; else if(g.pos>=cap.size) g.pos-=cap.size;
      if(++g.age>=g.len) g.on=false; }
    active=n; outL=l*norm; outR=r*norm;
  }
  // Loudness compensation, updated at control rate.
  void setNorm(const Values& p){
    float ov = (int)p[grainSync]==0 ? p[density]*lengthSeconds(p) : (float)active*0.6f;
    float target=1.0f/std::sqrt(std::max(1.0f,ov*0.5f)); norm+=0.05f*(target-norm); }
  void publish(){
    int v=0;
    for(auto& g:grains){ if(v>=views) break; if(!g.on||g.age<0) continue;
      double back=cap.w-g.pos; if(back<0) back+=cap.size;
      view[v].age.store((float)g.age/g.len,std::memory_order_relaxed);
      view[v].where.store((float)std::min(1.0,back/(8.0*sr)),std::memory_order_relaxed);
      view[v].pitch.store(g.pitch,std::memory_order_relaxed);
      view[v].pan.store(g.gr-g.gl,std::memory_order_relaxed); ++v; }
    for(;v<views;++v) view[v].age.store(-1,std::memory_order_relaxed);
  }
  int active=0;
private:
  Grain grains[maxGrains]; EnvTables env; Rng rng; float sr=48000, countdown=0, norm=1;

  static float lengthSeconds(const Values& p){
    float len=p[grainSize]*0.001f; if((int)p[grainSync]==0) len=std::max(len,p[overlap]/p[density]);
    return std::min(len,4.f); }

  float quantise(float st,int mode){
    static const int major[]={0,2,4,5,7,9,11}, penta[]={0,2,4,7,9};
    auto nearest=[&](const int* set,int n){ float oct=std::floor(st/12.f), rem=st-oct*12; float best=(float)set[0], d=99;
      for(int i=0;i<=n;++i){ float c= i<n?(float)set[i]:12.f; if(std::abs(c-rem)<d){d=std::abs(c-rem);best=c;} } return oct*12+best; };
    static const int fifths[]={0,7};
    switch(mode){ case 1: return std::round(st); case 2: return 12*std::round(st/12); case 3: return nearest(fifths,2);
      case 4: return nearest(major,7); case 5: return nearest(penta,5); default: return st; } }

  void spawn(const Values& p,int delay){
    Grain* g=nullptr; for(auto& c:grains) if(!c.on){ g=&c; break; }
    if(!g) return;
    float st=quantise(p[pitch]+rng.bi()*p[pitchRand],(int)p[scale]);
    float u=rng.uni(); if(u<p[octUp]) st+=12; else if(u>1-p[octDown]) st-=12;
    st+=rng.bi()*p[detune]*0.01f;
    st=std::clamp(st,-48.f,48.f);
    double speed=std::pow(2.0,st/12.0);
    bool rev=rng.uni()<p[reverse];
    double len=std::max(32.0,(double)lengthSeconds(p)*sr);
    double maxSpan=6.0*sr; if(len*speed>maxSpan) len=maxSpan/speed;
    double span=len*speed;
    // Distance behind the write head at which the grain starts. It must never
    // cross the head (forward, fast) or run off the far end of the buffer.
    double back=(p[position]+rng.bi()*p[posRand]*0.5f)*8.0*sr;
    double minBack = 64 + (rev?0.0:std::max(0.0,span-(p[freeze]>0.5f?0.0:len)));
    double maxBack = cap.size-(rev?span+len:len)-64;
    back=std::clamp(std::abs(back),minBack,std::max(minBack,maxBack));
    double pos=(double)cap.w-back+(p[freeze]>0.5f?0:delay);
    while(pos<0) pos+=cap.size; while(pos>=cap.size) pos-=cap.size;
    g->pos=pos; g->rate=rev?-speed:speed; g->len=(int)len; g->age=-delay; g->pitch=st;
    g->level= speed>2.1?2 : speed>1.06?1:0;
    g->env=(int)p[envShape]; g->skew=p[envSkew];
    float pn=std::clamp(p[pan]+rng.bi()*p[spread],-1.f,1.f), a=(pn+1)*kPi*0.25f;
    g->gl=std::cos(a)*1.414f*0.8f; g->gr=std::sin(a)*1.414f*0.8f; g->on=true;
  }
};
}
