#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
namespace hd {
constexpr float kPi = 3.14159265358979f;

struct Rng {
  uint32_t s = 0x9e3779b9u;
  void seed(uint32_t x) { s = x*2654435761u ^ 0x5bd1e995u; if(!s) s=1; next(); next(); }
  uint32_t next() { s^=s<<13; s^=s>>17; s^=s<<5; return s; }
  float uni() { return (float)(next()>>8) * (1.0f/16777216.0f); }
  float bi() { return uni()*2.f-1.f; }
};

inline float hermite(const float* b, int mask, double pos) {
  int i=(int)pos; float f=(float)(pos-i);
  float a=b[(i-1)&mask], c=b[i&mask], d=b[(i+1)&mask], e=b[(i+2)&mask];
  float c1=0.5f*(d-a), c2=a-2.5f*c+2.f*d-0.5f*e, c3=0.5f*(e-a)+1.5f*(c-d);
  return ((c3*f+c2)*f+c1)*f+c;
}

// Zero-delay state variable filter.
struct Svf {
  float a1=0,a2=0,a3=0,k=1,z1=0,z2=0, lp=0,bp=0,hp=0;
  void set(float freq,float q,float sr) { float g=std::tan(kPi*std::clamp(freq,10.f,sr*0.45f)/sr); k=1.f/q; a1=1.f/(1.f+g*(g+k)); a2=g*a1; a3=g*a2; }
  void tick(float x) { float v3=x-z2, v1=a1*z1+a2*v3, v2=z2+a2*z1+a3*v3; z1=2*v1-z1; z2=2*v2-z2; lp=v2; bp=v1; hp=x-k*v1-v2; }
  void reset() { z1=z2=0; }
};

struct DcBlock { float x=0,y=0; float tick(float in){ y=in-x+0.9995f*y; x=in; return y; } void reset(){x=y=0;} };

struct Ring {               // power-of-two delay line
  std::vector<float> b; int mask=0, w=0;
  void prepare(int n){ int s=1; while(s<n+4) s<<=1; b.assign((size_t)s,0.f); mask=s-1; w=0; }
  void push(float x){ b[(size_t)w]=x; w=(w+1)&mask; }
  float at(int d) const { return b[(size_t)((w-d)&mask)]; }                 // d>=1
  float frac(float d) const { int i=(int)d; float f=d-i; return at(i)+(at(i+1)-at(i))*f; }
  void clear(){ std::fill(b.begin(),b.end(),0.f); }
};

// In-place radix-2 FFT with precomputed twiddles (no allocation after prepare).
struct Fft {
  int n=0; std::vector<float> c,s; std::vector<int> rev;
  void prepare(int size){ n=size; c.resize(n/2); s.resize(n/2); rev.resize(n);
    for(int i=0;i<n/2;++i){ c[i]=std::cos(2*kPi*i/n); s[i]=std::sin(2*kPi*i/n); }
    int bits=0; while((1<<bits)<n) ++bits;
    for(int i=0;i<n;++i){ int r=0; for(int b=0;b<bits;++b) r|=((i>>b)&1)<<(bits-1-b); rev[i]=r; } }
  void run(float* re,float* im,bool inv) const {
    for(int i=0;i<n;++i) if(rev[i]>i){ std::swap(re[i],re[rev[i]]); std::swap(im[i],im[rev[i]]); }
    for(int len=2;len<=n;len<<=1){ int h=len/2, step=n/len;
      for(int i=0;i<n;i+=len) for(int j=0;j<h;++j){
        float wr=c[j*step], wi=inv?s[j*step]:-s[j*step];
        float xr=re[i+j+h]*wr-im[i+j+h]*wi, xi=re[i+j+h]*wi+im[i+j+h]*wr;
        re[i+j+h]=re[i+j]-xr; im[i+j+h]=im[i+j]-xi; re[i+j]+=xr; im[i+j]+=xi; } }
    if(inv) for(int i=0;i<n;++i){ re[i]/=n; im[i]/=n; } }
};
}
