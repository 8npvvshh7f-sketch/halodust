#pragma once
#include "rhythm.h"
namespace hd {
// Antiderivative anti-aliased waveshaper.
struct Shaper {
  float x1=0; double F1=0; int m=-1;
  static double f(int m,double x){ if(m==1) return std::clamp(x,-1.0,1.0); if(m==2) return std::sin(x); return std::tanh(x); }
  static double F(int m,double x){ if(m==1) return std::abs(x)<1 ? 0.5*x*x : std::abs(x)-0.5; if(m==2) return -std::cos(x);
    double a=std::abs(x); return a+std::log1p(std::exp(-2*a))-0.6931471805599453; }
  float tick(int mode,float x){ if(mode!=m){ m=mode; F1=F(m,x1); }
    double Fx=F(m,x); float d=x-x1; float y= std::abs(d)<1e-3f ? (float)f(m,0.5*(x+x1)) : (float)((Fx-F1)/d); x1=x; F1=Fx; return y; }
  void reset(){ x1=0; m=-1; }
};

struct PitchUp {            // two crossfaded read heads, one octave up
  Ring r; float ph=0, win=2400;
  void prepare(float sr){ win=sr*0.06f; r.prepare((int)win+8); ph=0; }
  float tick(float x){ r.push(x); ph+=1.f/win; if(ph>=1) ph-=1; float ph2=ph+0.5f; if(ph2>=1) ph2-=1;
    float a=r.frac(1+(1-ph)*win), b=r.frac(1+(1-ph2)*win);
    float ga=std::sin(kPi*ph), gb=std::sin(kPi*ph2); return a*ga*ga+b*gb*gb; }
};

class Reverb {
public:
  void prepare(float rate){ sr=rate; float sc=sr/48000.f;
    static const int len[8]={1557,1867,2137,2399,2801,3163,3571,4001}, ap[4]={142,379,587,911};
    for(int i=0;i<8;++i){ L[i]=(int)(len[i]*sc); d[i].prepare(L[i]+64); }
    for(int c=0;c<2;++c) for(int i=0;i<4;++i){ A[c][i]=(int)((ap[i]+c*23)*sc); a[c][i].prepare(A[c][i]); }
    for(auto& s:shim) s.prepare(sr); for(auto& r:rv) r.prepare((int)(sr*0.8f)); reset(); }
  void reset(){ for(auto& x:d) x.clear(); for(auto& c:a) for(auto& x:c) x.clear(); for(auto& x:lp) x=0; for(auto& s:shim){ s.r.clear(); s.ph=0; } for(auto& r:rv) r.clear(); fb[0]=fb[1]=0; rt=0; shimLp[0]=shimLp[1]=0; airZ[0]=airZ[1]=0; }
  void process(const Values& p,float& l,float& r){
    float mixAmt=p[revMix]; float in[2]={l,r};
    // Reverse wash: play the previous 0.35 s chunk backwards into the tank.
    int chunk=(int)(sr*0.35f); rv[0].push(l); rv[1].push(r);
    if(++rt>=chunk) rt=0;
    if(p[revReverse]>0.001f){ float w=std::sin(kPi*rt/chunk); for(int c=0;c<2;++c) in[c]+=(rv[c].at(2*rt+2)*w*w*2.f-in[c])*p[revReverse]; }
    for(int c=0;c<2;++c){ float g=0.25f+0.5f*p[diffusion]; in[c]+=std::tanh(fb[c])*p[shimmer]*0.55f;
      for(int i=0;i<4;++i){ float z=a[c][i].at(A[c][i]); float v=in[c]+z*g; a[c][i].push(v); in[c]=z-g*v; } }
    float o[8], sum=0; for(int i=0;i<8;++i){ o[i]=d[i].at(L[i]); sum+=o[i]; }
    float wl=(o[0]-o[2]+o[4]-o[6])*0.5f, wr=(o[1]-o[3]+o[5]-o[7])*0.5f;
    float damp=p[revDamp]*0.75f, rtime=p[revSize];
    for(int i=0;i<8;++i){
      float g=std::pow(10.f,-3.f*L[i]/(rtime*sr));
      float v=o[i]-0.25f*sum;                       // Householder mix
      lp[i]=v+(lp[i]-v)*damp;
      d[i].push(in[i&1]*0.35f+lp[i]*g); }
    for(int c=0;c<2;++c){ float w=c?wr:wl; float s=shim[c].tick(w); shimLp[c]+=(s-shimLp[c])*0.6f; fb[c]=shimLp[c]*1.6f; }
    if(p[air]>0.001f){ airZ[0]+=(wl-airZ[0])*0.4f; airZ[1]+=(wr-airZ[1])*0.4f; wl+=(wl-airZ[0])*p[air]*3; wr+=(wr-airZ[1])*p[air]*3; }
    float dry=std::cos(mixAmt*kPi*0.5f), wet=std::sin(mixAmt*kPi*0.5f);
    l=l*dry+wl*wet; r=r*dry+wr*wet;
  }
private:
  float sr=48000, lp[8]{}, fb[2]{}, shimLp[2]{}, airZ[2]{}; int L[8]{}, A[2][4]{}, rt=0;
  Ring d[8], a[2][4], rv[2]; PitchUp shim[2];
};

class FxChain {
public:
  void prepare(float rate){ sr=rate; for(int c=0;c<2;++c){ dly[c].prepare((int)(sr*4)); for(auto& k:comb[c]) k.prepare((int)(sr/20)+8); } reverb.prepare(sr); reset(); }
  void reset(){ for(int c=0;c<2;++c){ dly[c].clear(); for(auto& k:comb[c]) k.clear(); for(auto& s:shaper[c]) s.reset(); svf[c].reset(); hold[c]=0; dlp[c]=0; xo1[c]=xo2[c]=0;
      for(auto& x:hA[c]) x=Ap(); for(auto& x:hB[c]) x=Ap(); hz[c]=0; } reverb.reset(); holdN=0; ringPh=0; shiftPh=0; delaySm=0; }
  // control-rate coefficient update
  void update(const Values& p,double bpm){
    for(int c=0;c<2;++c) svf[c].set(p[cutoff],0.6f+p[filterRes]*p[filterRes]*14.f,sr);
    double s=divisionBeats((int)p[delayDiv])*60.0/bpm*sr; delayTarget=(float)std::min(s,(double)dly[0].mask-8);
    static const float ratio[3]={1.f,1.4983f,2.0f};
    float f=440.f*std::pow(2.f,(p[combNote]-69)/12.f);
    for(int c=0;c<2;++c) for(int k=0;k<3;++k) combLen[c][k]=std::clamp(sr/(f*ratio[k]*(c?1.003f:1.f)),2.f,(float)comb[c][k].mask-4);
    int n=0; bool used[8]{}; for(int i=0;i<8;++i){ int m=std::clamp((int)p[slot1+i],0,7); if(!used[m]){ order[n++]=m; used[m]=true; } }
    for(int m=0;m<8;++m) if(!used[m]) order[n++]=m;
  }
  void process(const Values& p,float& l,float& r){ for(int i=0;i<8;++i) module(order[i],p,l,r); }
private:
  struct Ap { float x1=0,x2=0,y1=0,y2=0; float tick(float a2,float x){ float y=a2*(x+y2)-x2; x2=x1; x1=x; y2=y1; y1=y; return y; } };
  float sr=48000, hold[2]{}, holdN=0, ringPh=0, shiftPh=0, delaySm=0, delayTarget=1000, dlp[2]{}, xo1[2]{}, xo2[2]{}, hz[2]{}, combLen[2][3]{};
  Ring dly[2], comb[2][3]; Shaper shaper[2][3]; Svf svf[2]; Ap hA[2][4], hB[2][4]; Reverb reverb; int order[8]{0,1,2,3,4,5,6,7};

  void module(int m,const Values& p,float& l,float& r){
    float* s[2]={&l,&r};
    switch(m){
    case 0: { float n=p[downsample]; holdN+=1; bool take=holdN>=n; if(take) holdN-=std::max(1.f,n);
      if(holdN>n) holdN=0;
      for(int c=0;c<2;++c){ if(take||n<=1.001f) hold[c]=*s[c]; float v=hold[c];
        if(p[bits]<15.9f){ float q=std::pow(2.f,p[bits]-1); v=std::round(v*q)/q; } *s[c]=v; } } break;
    case 1: { float db=p[drive]; if(db<=0.01f) break; float g=std::pow(10.f,db/20), comp=1.f/std::sqrt(g); int mode=(int)p[driveMode];
      for(int c=0;c<2;++c){ float x=*s[c];
        if(mode<3) *s[c]=shaper[c][0].tick(mode,x*g)*comp*(mode==2?0.8f:1.f);
        else { xo1[c]+=(x-xo1[c])*std::min(1.f,2*kPi*250/sr); float low=xo1[c], rest=x-low;
          xo2[c]+=(rest-xo2[c])*std::min(1.f,2*kPi*2500/sr); float mid=xo2[c], high=rest-mid;
          *s[c]=(shaper[c][0].tick(0,low*std::sqrt(g))+shaper[c][1].tick(2,mid*g)+shaper[c][2].tick(1,high*g*0.7f))*comp; } } } break;
    case 2: { if(p[ringMix]>0.001f){ ringPh+=p[ringFreq]/sr; ringPh-=std::floor(ringPh); float c=std::sin(2*kPi*ringPh);
          for(int ch=0;ch<2;++ch) *s[ch]+=(*s[ch]*c*1.4f-*s[ch])*p[ringMix]; }
      float hzs=p[shift]; if(std::abs(hzs)>0.5f){ shiftPh+=hzs/sr; shiftPh-=std::floor(shiftPh);
        static const float ca[4]={0.6923878f,0.9360654323f,0.9882295227f,0.9987488453f}, cb[4]={0.4021921162f,0.8561710882f,0.9722909546f,0.9952884791f};
        float co=std::cos(2*kPi*shiftPh), si=std::sin(2*kPi*shiftPh);
        for(int c=0;c<2;++c){ float a=*s[c], b=*s[c]; for(int k=0;k<4;++k){ a=hA[c][k].tick(ca[k]*ca[k],a); b=hB[c][k].tick(cb[k]*cb[k],b); }
          float ad=hz[c]; hz[c]=a; *s[c]=ad*co-b*si; } } } break;
    case 3: { float mx=p[combMix]; for(int c=0;c<2;++c){ float sum=0; float x=*s[c];
        for(int k=0;k<3;++k){ float y=comb[c][k].frac(combLen[c][k]); comb[c][k].push(std::tanh(x*(1-p[combFb]*0.7f)+y*p[combFb])); sum+=y; }
        if(mx>0.001f) *s[c]+=(sum*0.6f-x)*mx; } } break;
    case 4: { bool open=(int)p[filterType]==0 && p[cutoff]>19500; if(!open) { for(int c=0;c<2;++c){ svf[c].tick(*s[c]); int t=(int)p[filterType];
          *s[c]= t==0?svf[c].lp : t==1?svf[c].bp*svf[c].k*1.5f : svf[c].hp; } }
      } break;
    case 5: { delaySm+= (delayTarget-delaySm)*(delaySm==0?1.f:0.0004f); float a=dly[0].frac(delaySm), b=dly[1].frac(delaySm);
      dlp[0]+=(a-dlp[0])*0.55f; dlp[1]+=(b-dlp[1])*0.55f; float mx=p[delayMix];
      float send=mx>0.001f?1.f:0.f;
      dly[0].push(std::tanh((l+r)*0.5f*send+dlp[1]*p[delayFb])); dly[1].push(std::tanh(dlp[0]*p[delayFb]));
      l+=a*mx; r+=b*mx; } break;
    case 6: reverb.process(p,l,r); break;
    case 7: { float mid=(l+r)*0.5f, side=(l-r)*0.5f*p[width]; l=mid+side; r=mid-side; } break;
    }
  }
};

// Three formant band-passes morphing through A E I O U.
class Vowel {
public:
  void prepare(float rate){ sr=rate; reset(); }
  void reset(){ for(auto& c:f) for(auto& s:c) s.reset(); }
  void update(float v){ static const float t[5][3]={{800,1150,2900},{400,1700,2600},{250,2100,3000},{450,800,2830},{325,700,2530}};
    int i=std::min(3,(int)v); float x=std::clamp(v-i,0.f,1.f);
    for(int c=0;c<2;++c) for(int k=0;k<3;++k) f[c][k].set(t[i][k]+(t[i+1][k]-t[i][k])*x, 9.f+k*3, sr); }
  void process(float amt,float& l,float& r){ if(amt<=0.001f) return; float* s[2]={&l,&r};
    static const float g[3]={1.f,0.7f,0.45f};
    for(int c=0;c<2;++c){ float sum=0; for(int k=0;k<3;++k){ f[c][k].tick(*s[c]); sum+=f[c][k].bp*f[c][k].k*g[k]; } *s[c]+=(sum*2.2f-*s[c])*amt; } }
private: float sr=48000; Svf f[2][3];
};
}
