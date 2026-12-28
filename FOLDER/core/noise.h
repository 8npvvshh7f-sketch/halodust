#pragma once
#include "granular.h"
namespace hd {
class NoiseCloud {
public:
  static constexpr int maxGrains=128, bands=16;
  void prepare(float rate){ sr=rate;
    for(int b=0;b<bands;++b){ float f=90.f*std::pow(2.f,b*7.0f/(bands-1)); mod[b]=Svf(); car[0][b]=Svf(); car[1][b]=Svf();
      mod[b].set(f,5.f,sr); car[0][b].set(f,5.f,sr); car[1][b].set(f,5.f,sr); bandEnv[b]=0; }
    att=1-std::exp(-1.f/(0.003f*sr)); rel=1-std::exp(-1.f/(0.06f*sr)); reset(); }
  void reset(){ for(auto& g:grains) g.on=false; countdown=0; follow=0;
    for(int b=0;b<bands;++b){ mod[b].reset(); car[0][b].reset(); car[1][b].reset(); bandEnv[b]=0; } }
  void seed(uint32_t s){ rng.seed(s^0xabcdu); }

  // `in` is the mono input used for level following and spectral imprint.
  void render(const Values& p,float in,float& outL,float& outR){
    float level=p[noiseLevel];
    float a=std::abs(in); follow+=(a>follow?att:rel)*(a-follow);
    if(level<=0.0001f){ outL=outR=0; return; }
    if(--countdown<=0){ spawn(p); float r=-std::log(std::max(rng.uni(),1e-4f)); countdown=std::max(1.f,sr/p[noiseDensity]*(0.5f+0.5f*r)); }
    float l=0,r=0;
    for(auto& g:grains){ if(!g.on) continue;
      float x=(float)g.age/g.len, e=env.get(g.env,x,g.skew);
      g.f.tick(colour(g,(int)p[noiseColor])); float s=(g.f.bp*g.f.k*g.comp)*e;
      l+=s*g.gl; r+=s*g.gr; if(++g.age>=g.len) g.on=false; }
    float ov=p[noiseDensity]*p[noiseSize]*0.001f, nrm=1.f/std::sqrt(std::max(1.f,ov*0.5f));
    l*=nrm; r*=nrm;
    float im=p[noiseImprint];
    if(im>0.001f){ float vl=0,vr=0;
      for(int b=0;b<bands;++b){ mod[b].tick(in); float m=std::abs(mod[b].bp*mod[b].k); bandEnv[b]+=(m>bandEnv[b]?att:rel)*(m-bandEnv[b]);
        car[0][b].tick(l); car[1][b].tick(r); float gn=bandEnv[b]*car[0][b].k;
        vl+=car[0][b].bp*gn; vr+=car[1][b].bp*gn; }
      l+=im*(vl*14.f-l); r+=im*(vr*14.f-r); }
    float fl=p[noiseFollow], amp=level*((1-fl)+fl*std::min(2.f,follow*4.f));
    outL=l*amp; outR=r*amp;
  }
private:
  struct NGrain { bool on=false; int age=0,len=1,env=0; float gl=0,gr=0,skew=.5f,comp=1,p0=0,p1=0,p2=0,br=0,hold=0; Svf f; };
  NGrain grains[maxGrains]; Svf mod[bands], car[2][bands]; float bandEnv[bands]{}; EnvTables env; Rng rng;
  float sr=48000,countdown=0,follow=0,att=0,rel=0;

  float colour(NGrain& g,int c){
    float w=rng.bi();
    if(c==1){ // Paul Kellet's economy pink filter
      g.p0=0.99765f*g.p0+w*0.0990460f; g.p1=0.96300f*g.p1+w*0.2965164f; g.p2=0.57000f*g.p2+w*1.0526913f;
      return (g.p0+g.p1+g.p2+w*0.1848f)*0.3f; }
    if(c==2){ g.br=(g.br+0.02f*w)/1.02f; return g.br*5.f; }
    if(c==3){ return rng.uni()<0.004f ? w*14.f : 0.f; }
    return w*0.6f; }

  void spawn(const Values& p){
    for(auto& g:grains){ if(g.on) continue;
      g=NGrain(); g.on=true; g.len=std::max(32,(int)(p[noiseSize]*0.001f*sr)); g.env=(int)p[noiseEnv]; g.skew=p[envSkew];
      float f=p[noiseFreq]*std::pow(2.f,rng.bi()*p[noiseSpread]*0.5f);
      f=std::clamp(f,40.f,sr*0.42f);
      float q=0.4f+std::pow(p[noiseRes],3.f)*60.f;
      g.f.set(f,q,sr); g.comp=std::sqrt(std::max(1.f,q))*(0.9f+std::min(3.f,std::sqrt(2000.f/f)));
      float pn=std::clamp(p[pan]+rng.bi()*p[spread],-1.f,1.f), a=(pn+1)*kPi*0.25f;
      g.gl=std::cos(a)*0.7f; g.gr=std::sin(a)*0.7f;
      // start the colour filters in a settled state
      for(int i=0;i<64;++i) colour(g,(int)p[noiseColor]);
      return; }
  }
};
}
