#include "../core/engine.h"
#include "../core/presets.h"
#include "../core/random.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <new>
#include <vector>
#include <string>
using namespace hd;
static bool counting=false; static long allocs=0;
void* operator new(std::size_t n){ if(counting) ++allocs; if(void* p=std::malloc(n)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p,std::size_t) noexcept { std::free(p); }
static int fails=0;
#define CHECK(c,...) do{ if(!(c)){ ++fails; printf("FAIL: " __VA_ARGS__); printf("\n"); } }while(0)

// Synthetic "sung" phrase: harmonics with vibrato and syllables, plus percussive clicks.
static std::vector<float> source(float sr,float secs){
  std::vector<float> x((size_t)(sr*secs)); double ph=0; static const float notes[]={220,261.6f,329.6f,293.7f,196,246.9f};
  Rng g; g.seed(3);
  for(size_t i=0;i<x.size();++i){ float t=i/sr; int n=(int)(t/0.75f)%6; ph+=notes[n]*(1+0.006f*std::sin(2*kPi*5.5f*t))/sr;
    float s=0; for(int h=1;h<=10;++h) s+=std::sin(2*kPi*(float)std::fmod(ph*h,1.0))/(h*1.3f);
    float syl=std::fmod(t,0.75f); float e=std::min(1.f,syl*30)*std::exp(-syl*2.2f);
    float hit=std::fmod(t,0.5f); x[i]=s*e*0.28f + g.bi()*std::exp(-hit*60)*0.18f; }
  return x; }
struct Out { std::vector<float> l,r; float peak=0; double rms=0,secs=0; bool finite=true; };
static Out run(Engine& e,const Values& p,const std::vector<float>& x,int block,float sr,float tail=0){
  Out o; size_t n=x.size()+(size_t)(tail*sr); o.l.assign(n,0); o.r.assign(n,0); std::copy(x.begin(),x.end(),o.l.begin()); std::copy(x.begin(),x.end(),o.r.begin());
  Transport t; t.bpm=124; t.playing=true; auto a=std::chrono::steady_clock::now();
  for(size_t i=0;i<n;i+=block){ int m=(int)std::min<size_t>(block,n-i); t.ppq=i*t.bpm/60.0/sr; counting=true; e.process(p,t,o.l.data()+i,o.r.data()+i,m); counting=false; }
  o.secs=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count();
  for(size_t i=0;i<n;++i){ for(float v:{o.l[i],o.r[i]}){ if(!std::isfinite(v)) o.finite=false; o.peak=std::max(o.peak,std::abs(v)); o.rms+=v*v; } }
  o.rms=std::sqrt(o.rms/(2*n)); return o; }
static void wav(const std::string& path,const Out& o,int sr){
  FILE* f=fopen(path.c_str(),"wb"); if(!f) return; uint32_t n=(uint32_t)o.l.size(), bytes=n*4; auto u32=[&](uint32_t v){fwrite(&v,4,1,f);}; auto u16=[&](uint16_t v){fwrite(&v,2,1,f);};
  fwrite("RIFF",1,4,f); u32(36+bytes); fwrite("WAVEfmt ",1,8,f); u32(16); u16(1); u16(2); u32(sr); u32(sr*4); u16(4); u16(16); fwrite("data",1,4,f); u32(bytes);
  for(uint32_t i=0;i<n;++i){ for(float v:{o.l[i],o.r[i]}){ int16_t s=(int16_t)std::lround(std::clamp(v,-1.f,1.f)*32767); fwrite(&s,2,1,f); } } fclose(f); }

int main(int argc,char** argv){
  static Engine e; const float sr=48000; e.prepare(sr); auto x=source(sr,6);
  int count; const Preset* pr=presets(count);
  // 1. Latency-aligned dry path: mix=0 must return the input delayed.
  { Values p; p[mix]=0; e.reset(); auto o=run(e,p,x,256,sr,0.1f); float err=0; int L=e.latency();
    for(size_t i=8000;i<x.size();++i) err=std::max(err,std::abs(o.l[i+L]-x[i])); CHECK(err<0.01f,"dry path error %f",err); printf("dry path max error %.5f at latency %d\n",err,L); }
  // 2. Spectral stage at neutral settings reconstructs its input.
  { Spectral s; s.prepare(sr); Values p; float err=0; for(size_t i=0;i<20000;++i){ float l=x[i],r=x[i]; s.process(p,l,r); if(i>5000) err=std::max(err,std::abs(l-x[i-s.size])); } CHECK(err<1e-4f,"stft reconstruction %f",err); }
  // 3. Every preset.
  printf("%-20s %6s %6s %7s\n","preset","peak","rms","CPU %");
  std::vector<std::vector<float>> renders; double worst=0;
  for(int i=0;i<count;++i){ Values p; CHECK(loadPreset(pr[i],p),"bad preset data: %s",pr[i].name); e.setSeed(1); e.reset(); auto o=run(e,p,x,256,sr,2);
    double cpu=100*o.secs/(o.l.size()/sr); worst=std::max(worst,cpu);
    printf("%-20s %6.2f %6.3f %7.1f\n",pr[i].name,o.peak,o.rms,cpu);
    CHECK(o.finite,"%s not finite",pr[i].name); CHECK(o.peak<=1.0f,"%s clips",pr[i].name); CHECK(o.rms>0.015,"%s nearly silent",pr[i].name);
    for(auto& other:renders){ double d=0; for(size_t k=0;k<other.size();k+=7) d+=std::pow(other[k]-o.l[k],2); CHECK(std::sqrt(d/(other.size()/7))>0.01,"%s duplicates another preset",pr[i].name); }
    renders.push_back(o.l);
    if(argc>1) wav(std::string(argv[1])+"/"+std::to_string(i)+".wav",o,(int)sr); }
  // 4. Each effect control changes the sound.
  { Values base; base[revMix]=0; e.reset(); auto a=run(e,base,x,256,sr);
    struct T{int id; float v;}; std::vector<T> ts={{bits,5},{downsample,8},{drive,24},{ringMix,1},{shift,200},{combMix,1},{cutoff,500},{delayMix,0.7f},{revMix,0.7f},{width,0},{specBlur,0.8f},{specSmear,0.8f},{specDust,1},{specFreeze,1},{vowelAmt,1},{gate,1},{stutter,1},{skip,1},{freeze,1},{noiseLevel,0.8f},{grainFb,0.9f},{pitch,12},{reverse,1},{grainSync,1}};
    for(auto t:ts){ Values p=base; p[t.id]=t.v; e.reset(); auto b=run(e,p,x,256,sr); double d=0; for(size_t k=0;k<a.l.size();++k) d+=std::pow(a.l[k]-b.l[k],2)+std::pow(a.r[k]-b.r[k],2);
      CHECK(std::sqrt(d/a.l.size())>0.003,"%s has no audible effect (%f)",table()[t.id].id,std::sqrt(d/a.l.size())); } }
  // 5. Determinism, and seeded randomisation is repeatable and respects locks.
  { Values p; loadPreset(pr[9],p); e.setSeed(7); e.reset(); auto a=run(e,p,x,256,sr); e.reset(); auto b=run(e,p,x,256,sr); CHECK(a.l==b.l,"render not repeatable");
    Values q=p,w=p; bool lock[numParams]={}; lock[grainSize]=true; randomise(q,p,gNone,1,42,lock); randomise(w,p,gNone,1,42,lock);
    CHECK(std::equal(q.v,q.v+numParams,w.v),"randomise not repeatable"); CHECK(q[grainSize]==p[grainSize],"lock ignored"); CHECK(!std::equal(q.v,q.v+numParams,p.v),"randomise did nothing");
    w=p; randomise(w,p,gNone,0,42,lock); float d=0; for(int i=0;i<numParams;++i) d=std::max(d,std::abs(toNorm(i,w[i])-toNorm(i,p[i]))); CHECK(d<0.02f,"zero intensity moved %f",d); }
  // 6. Block size independence of the engine's internal control rate.
  { Values p; loadPreset(pr[1],p); e.reset(); auto a=run(e,p,x,64,sr); e.reset(); auto b=run(e,p,x,512,sr); float d=0; for(size_t i=0;i<a.l.size();++i) d=std::max(d,std::abs(a.l[i]-b.l[i])); CHECK(d<0.05f,"block size changes output %f",d); }
  // 7. Stress: fully random settings and every parameter at its extremes.
  { int silent=0; auto shortX=source(sr,2);
    for(int s=0;s<120;++s){ Values p; randomise(p,Values(),gNone,1,1000+s,nullptr); e.reset(); auto o=run(e,p,shortX,1+s*13%700,sr); CHECK(o.finite&&o.peak<=1,"random seed %d unstable peak %f",s,o.peak); if(o.rms<0.005) ++silent; }
    printf("random patches near-silent: %d/120\n",silent); CHECK(silent<12,"too many silent random patches");
    for(int pass=0;pass<8;++pass){ Values p; Rng g; g.seed(pass+1); for(int i=0;i<numParams;++i) p[i]= pass==0?table()[i].lo : pass==1?maxValue(i) : (g.next()&1?table()[i].lo:maxValue(i));
      e.reset(); std::vector<float> loud=shortX; for(auto& v:loud) v*=8; auto o=run(e,p,loud,512,sr); CHECK(o.finite&&o.peak<=1,"extreme pass %d unstable",pass); } }
  // 8. Sample rates, mono, silence in -> silence out.
  for(float rate:{44100.f,96000.f,192000.f}){ e.prepare(rate); Values p; loadPreset(pr[1],p); auto o=run(e,p,source(rate,3),441,rate); CHECK(o.finite&&o.rms>0.01,"rate %f",rate); printf("%.0f Hz: rms %.3f CPU %.1f%%\n",rate,o.rms,100*o.secs/3); }
  { e.prepare(sr); std::vector<float> m(x.begin(),x.begin()+48000); Values p; Transport t; e.process(p,t,m.data(),m.data(),48000); float pk=0; for(float v:m) pk=std::max(pk,std::abs(v)); CHECK(pk>0.05f&&pk<=1,"mono"); }
  { Values p; loadPreset(pr[1],p); e.reset(); std::vector<float> z(96000,0); auto o=run(e,p,z,256,sr); CHECK(o.peak<0.001f,"silence produced %f",o.peak); }
  CHECK(allocs==0,"%ld allocations on the audio thread",allocs);
  printf("audio-thread allocations: %ld\nworst preset CPU: %.1f%% of one core\n%s (%d failures)\n",allocs,worst,fails?"FAILED":"ALL PASSED",fails);
  return fails?1:0; }
