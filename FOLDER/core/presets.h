#pragma once
#include "params.h"
#include <string>
#include <cstring>
#include <cstdlib>
namespace hd {
struct Preset { const char* name; const char* category; const char* data; };
// "@paramId" as a value selects that parameter as a modulation target.
inline const Preset* presets(int& count){
  static const Preset p[]={
  {"Init","Experimental",""},
  {"Halo Choir","Angelic","grainSize=420;density=30;pitchRand=12;scale=3;detune=18;envShape=1;posRand=0.25;spread=1;specBlur=0.55;shimmer=0.7;revSize=11;revMix=0.55;air=0.5;through=0;mix=0.85;mod1Src=1;mod1Dst=@position;mod1Amt=0.25;lfo1Rate=0.08"},
  {"Glass Seraph","Angelic","grainSize=130;density=70;octUp=0.55;scale=4;pitchRand=7;envShape=3;reverse=0.5;combMix=0.25;combNote=72;combFb=0.92;shimmer=0.55;revSize=7;revMix=0.45;air=0.8;cutoff=250;filterType=2"},
  {"Distant Cathedral","Ethereal","grainSize=900;density=9;position=0.2;posRand=0.3;envShape=0;revReverse=0.65;diffusion=1;revSize=18;revDamp=0.45;revMix=0.7;specSmear=0.35;cutoff=6500;through=0;grainFb=0.35"},
  {"Breath of Light","Ethereal","grainSize=260;density=45;specDust=0.6;specBlur=0.4;octUp=0.3;vowelAmt=0.45;vowel=2.5;mod1Src=1;mod1Dst=@vowel;mod1Amt=0.45;lfo1Shape=6;lfo1Rate=0.4;revSize=6;revMix=0.4;air=0.6;noiseLevel=0.2;noiseFreq=8000;noiseImprint=0.8"},
  {"Pink Halo","Granular Noise","noiseLevel=0.75;noiseColor=1;noiseDensity=260;noiseSize=90;noiseFreq=2400;noiseSpread=3.5;noiseRes=0.15;noiseImprint=0.25;noiseFollow=0.6;grainLevel=0.5;grainSize=60;density=60;revMix=0.3;shimmer=0.25;mix=0.85"},
  {"Digital Dust","Granular Noise","noiseLevel=0.85;noiseColor=3;noiseDensity=320;noiseSize=14;noiseFreq=7800;noiseSpread=2.5;noiseRes=0.55;noiseEnv=2;noiseImprint=0;noiseFollow=0.85;grainSize=12;density=130;posRand=0.5;grainLevel=0.55;spread=1;delayMix=0.18;delayDiv=8;cutoff=900;filterType=2"},
  {"Vapour Speech","Granular Noise","noiseLevel=1;noiseColor=0;noiseImprint=1;noiseDensity=200;noiseSize=45;noiseFreq=3000;noiseSpread=4;noiseRes=0.3;noiseFollow=0.3;grainLevel=0.25;through=0;specDust=0.3;revMix=0.3;mix=1"},
  {"Brown Tide","Atmospheric","noiseLevel=0.7;noiseColor=2;noiseDensity=25;noiseSize=900;noiseFreq=300;noiseSpread=2;noiseRes=0.45;noiseFollow=0.4;pitch=-12;grainSize=700;density=12;reverse=0.4;cutoff=2200;filterRes=0.35;revSize=14;revMix=0.55;mod1Src=1;mod1Dst=@cutoff;mod1Amt=0.25;lfo1Rate=0.06"},
  {"Shatter Grid","Digital Glitch","grainSize=28;grainSync=2;burst=5;rhythmDiv=6;steps=16;hits=9;stutter=0.55;repeats=8;revRepeat=0.4;bits=7;downsample=5;pitchRand=12;scale=2;through=0.6;revMix=0.08;mix=0.95"},
  {"Buffer Fault","Digital Glitch","grainSize=45;density=25;stutter=0.7;repeats=16;skip=0.45;rhythmDiv=4;revRepeat=0.5;shift=137;through=0.9;grainLevel=0.45;driveMode=2;drive=9;revMix=0.05;mix=1"},
  {"Sixteenth Cutter","Rhythmic Glitch","grainSync=2;rhythmDiv=6;steps=16;hits=11;rotate=2;gate=0.95;polySteps=12;polyHits=5;burst=3;grainSize=70;stutter=0.25;repeats=3;through=0.7;delayMix=0.25;delayDiv=3;revMix=0.12"},
  {"Triplet Swarm","Rhythmic Glitch","grainSync=1;rhythmDiv=7;burst=14;grainSize=35;envShape=2;pitchRand=24;scale=5;polySteps=7;polyHits=3;gate=0.4;hits=13;steps=24;spread=1;delayMix=0.3;delayDiv=5;delayFb=0.55;revMix=0.2"},
  {"Skipping Halo","Rhythmic Glitch","rhythmDiv=3;skip=0.6;stutter=0.3;repeats=5;revRepeat=0.6;grainSize=180;density=28;octUp=0.35;through=0.5;shimmer=0.5;revSize=5;revMix=0.4"},
  {"Melting Tape","Abstract Textures","grainSize=340;density=18;pitch=-5;pitchRand=0.8;detune=45;reverse=0.35;grainFb=0.75;jitter=0.8;mod1Src=1;mod1Dst=@pitch;mod1Amt=0.05;lfo1Shape=6;lfo1Rate=0.7;mod2Src=2;mod2Dst=@grainSize;mod2Amt=0.3;lfo2Rate=0.13;driveMode=0;drive=8;cutoff=5000;revMix=0.3"},
  {"Particle Field","Abstract Textures","grainSize=8;density=330;posRand=0.9;position=0.3;pitchRand=19;scale=3;spread=1;envShape=1;grainFb=0.25;specSmear=0.2;revSize=3;revMix=0.3;air=0.4;mix=0.95"},
  {"Metal Orchard","Abstract Textures","combMix=0.8;combNote=50;combFb=0.96;grainSize=22;density=18;jitter=1;envShape=2;pitchRand=24;scale=4;ringMix=0.15;ringFreq=610;revSize=4;revMix=0.25;through=0.1"},
  {"Slow Aurora","Atmospheric","grainSize=1500;density=4;overlap=6;pitchRand=12;scale=4;octDown=0.25;position=0.35;posRand=0.4;specBlur=0.75;shimmer=0.4;revSize=16;revMix=0.6;width=1.6;mod1Src=1;mod1Dst=@spread;mod1Amt=0.3;lfo1Rate=0.05"},
  {"Held Breath","Frozen","freeze=0;specFreeze=0;grainSize=600;density=22;position=0.03;posRand=0.02;jitter=0.6;grainFb=0.9;detune=10;reverse=0.5;through=0;specBlur=0.9;revSize=9;revMix=0.45;mix=0.9"},
  {"Ice Loop","Frozen","specBlur=0.97;specSmear=0.15;grainSize=240;density=35;octUp=0.4;through=0;shimmer=0.35;revSize=8;revMix=0.4;air=0.7;cutoff=400;filterType=2"},
  {"Total Collapse","Chaotic","grainSize=55;density=90;pitchRand=24;reverse=0.5;grainFb=0.8;jitter=1;stutter=0.5;skip=0.4;rhythmDiv=6;drive=18;driveMode=3;shift=-260;bits=9;mod1Src=5;mod1Dst=@pitch;mod1Amt=0.4;mod2Src=5;mod2Dst=@shift;mod2Amt=0.6;mod3Src=3;mod3Dst=@position;mod3Amt=0.7;lfo3Shape=5;lfo3Sync=5;revMix=0.2"},
  {"Feral Machine","Chaotic","ringMix=0.55;ringFreq=90;driveMode=2;drive=20;downsample=9;grainSize=18;density=60;pitch=-7;pitchRand=17;stutter=0.6;repeats=12;rhythmDiv=8;mod1Src=2;mod1Dst=@ringFreq;mod1Amt=0.5;lfo2Shape=7;lfo2Sync=2;step1=0.9;step2=-0.6;step3=0.2;step4=-1;step5=0.5;step7=1;step8=-0.3;step11=0.7;step12=-0.8;step14=0.4;cutoff=7000;filterRes=0.6;mix=0.9"},
  {"Sequenced Orbit","Experimental","grainSize=95;density=40;mod1Src=1;mod1Dst=@pitch;mod1Amt=0.17;lfo1Shape=7;lfo1Sync=2;scale=3;step1=0;step2=1;step3=0;step4=-1;step5=0.45;step6=0;step7=1;step8=0;step9=-1;step10=0;step11=0.45;step12=0;mod2Src=1;mod2Dst=@cutoff;mod2Amt=-0.25;cutoff=3000;filterRes=0.55;delayMix=0.3;revMix=0.25"},
  {"Reactive Bloom","Experimental","mod1Src=4;mod1Dst=@density;mod1Amt=0.5;mod2Src=4;mod2Dst=@pitchRand;mod2Amt=0.6;mod3Src=4;mod3Dst=@cutoff;mod3Amt=0.5;cutoff=900;filterRes=0.3;scale=4;grainSize=110;density=12;shimmer=0.45;revMix=0.4;envSpeed=0.7"},
  {"Vowel Ghost","Vocal Manipulation","vowelAmt=0.85;vowel=0;mod1Src=2;mod1Dst=@vowel;mod1Amt=0.5;lfo2Sync=2;lfo2Shape=1;pitch=-12;octUp=0.5;grainSize=150;density=40;reverse=0.25;delayMix=0.25;delayDiv=1;revSize=5;revMix=0.35;through=0.1"},
  {"Syllable Scatter","Vocal Manipulation","grainSync=1;rhythmDiv=4;burst=4;grainSize=160;position=0.15;posRand=0.6;reverse=0.45;pitchRand=12;scale=2;skip=0.35;noiseLevel=0.3;noiseImprint=0.9;noiseFreq=6000;revMix=0.25;through=0"},
  {"Pad Disintegrator","Synth Manipulation","grainSize=75;density=55;grainFb=0.6;specDust=0.45;downsample=3;bits=11;noiseLevel=0.35;noiseColor=3;noiseImprint=0.6;mod1Src=1;mod1Dst=@specDust;mod1Amt=0.55;lfo1Rate=0.1;lfo1Shape=1;revSize=6;revMix=0.35"},
  {"Resonant Keys","Synth Manipulation","combMix=0.55;combNote=57;combFb=0.9;grainSize=120;density=25;pitchRand=12;scale=3;detune=12;delayMix=0.35;delayDiv=3;delayFb=0.6;width=1.7;shimmer=0.3;revMix=0.3"},
  };
  count=(int)(sizeof(p)/sizeof(p[0])); return p; }

inline int findParam(const char* id){ for(int i=0;i<numParams;++i) if(!std::strcmp(table()[i].id,id)) return i; return -1; }

// Returns false if any key or target name is unknown.
inline bool loadPreset(const Preset& pr,Values& out){
  out=Values(); bool ok=true; std::string s=pr.data; size_t a=0;
  while(a<s.size()){ size_t e=s.find(';',a); if(e==std::string::npos) e=s.size(); std::string kv=s.substr(a,e-a); a=e+1;
    size_t q=kv.find('='); if(q==std::string::npos){ ok=false; continue; }
    int i=findParam(kv.substr(0,q).c_str()); if(i<0){ ok=false; continue; }
    std::string val=kv.substr(q+1); float v;
    if(!val.empty()&&val[0]=='@'){ int d=findParam(val.c_str()+1); if(d<0||!isModDest(d)){ ok=false; continue; } int k=0; while(destParam(k)!=d) ++k; v=(float)k; }
    else v=(float)std::atof(val.c_str());
    if(v<table()[i].lo||v>maxValue(i)) ok=false;
    out[i]=std::clamp(v,table()[i].lo,maxValue(i)); }
  return ok; }
}
