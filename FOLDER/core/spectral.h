#pragma once
#include "dsp.h"
#include "params.h"
namespace hd {
// STFT (Hann in/out, 4x overlap). Delay is exactly `size` samples whether or not
// any processing is active, so the dry path can be aligned to it.
class Spectral {
public:
  int size=1024;
  void prepare(float sr){ size= sr<=50000?1024 : sr<=100000?2048:4096; hop=size/4; fft.prepare(size);
    win.resize(size); for(int i=0;i<size;++i) win[i]=0.5f-0.5f*std::cos(2*kPi*i/size);
    for(int c=0;c<2;++c){ in[c].assign(size,0); out[c].assign(size,0); mag[c].assign(size/2+1,0); held[c].assign(size/2+1,0); phase[c].assign(size/2+1,0); }
    re.assign(size,0); im.assign(size,0); tmp.assign(size/2+1,0); reset(); }
  void reset(){ for(int c=0;c<2;++c){ std::fill(in[c].begin(),in[c].end(),0.f); std::fill(out[c].begin(),out[c].end(),0.f); std::fill(mag[c].begin(),mag[c].end(),0.f); std::fill(held[c].begin(),held[c].end(),0.f);} pos=0; count=0; frozen=false; rng.seed(91); for(int c=0;c<2;++c) std::fill(phase[c].begin(),phase[c].end(),0.f); }
  void process(const Values& p,float& l,float& r){
    float* s[2]={&l,&r};
    for(int c=0;c<2;++c){ in[c][pos]=*s[c]; *s[c]=out[c][pos]; out[c][pos]=0; }
    pos=(pos+1)%size;
    if(++count>=hop){ count=0; frame(p); }
  }
private:
  Fft fft; Rng rng; int hop=256,pos=0,count=0; bool frozen=false;
  std::vector<float> win,in[2],out[2],mag[2],held[2],phase[2],re,im,tmp;
  void frame(const Values& p){
    float blur=p[specBlur], smear=p[specSmear], dust=p[specDust]; bool frz=p[specFreeze]>0.5f;
    bool active=blur>0.001f||smear>0.001f||dust>0.001f||frz;
    int bins=size/2+1;
    for(int c=0;c<2;++c){
      for(int i=0;i<size;++i){ re[i]=in[c][(pos+i)%size]*win[i]; im[i]=0; }
      if(active){
        fft.run(re.data(),im.data(),false);
        for(int k=0;k<bins;++k) tmp[k]=std::sqrt(re[k]*re[k]+im[k]*im[k]);
        if(smear>0.001f){ float a=smear*0.92f, y=0; for(int k=0;k<bins;++k){ y=tmp[k]+(y-tmp[k])*a; tmp[k]=y; }
          y=0; for(int k=bins-1;k>=0;--k){ y=tmp[k]+(y-tmp[k])*a; tmp[k]=y*(1+smear); } }
        float keep=std::pow(blur,0.25f)*0.985f;
        for(int k=0;k<bins;++k){
          float m=tmp[k]; if(blur>0.001f) m=std::max(m*(1-keep)+mag[c][k]*keep, m*(1-blur));
          mag[c][k]=m;
          if(frz){ if(!frozen) held[c][k]=m; m=held[c][k]; }
          float ph=std::atan2(im[k],re[k]);
          // Held or blurred bins advance at their centre frequency with drift.
          phase[c][k]+=2*kPi*k*hop/size + rng.bi()*0.35f; if(phase[c][k]>kPi*64) phase[c][k]=std::fmod(phase[c][k],2*kPi);
          if(frz) ph=phase[c][k]; else ph+=rng.bi()*kPi*std::max(dust,blur*0.6f);
          re[k]=m*std::cos(ph); im[k]=m*std::sin(ph); }
        im[0]=0; im[size/2]=0;
        for(int k=1;k<size/2;++k){ re[size-k]=re[k]; im[size-k]=-im[k]; }
        fft.run(re.data(),im.data(),true);
      }
      // Hann^2 at 4x overlap sums to 1.5.
      for(int i=0;i<size;++i) out[c][(pos+i)%size]+=re[i]*win[i]/1.5f;
    }
    frozen=frz;
  }
};
}
