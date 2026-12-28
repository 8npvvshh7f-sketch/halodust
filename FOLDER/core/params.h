#pragma once
#include <cmath>
#include <algorithm>
namespace hd {

// Page = UI tab. Group = which "Randomise" button touches it.
enum Page  { pGrain, pNoise, pRhythm, pPitch, pMod, pFx, pMaster, numPages };
enum Group { gNone, gGrain, gTexture, gRhythm, gMod, gPitch, gSpatial, gFx };

// X(id, name, page, group, min, max, default, skewMid(0=linear), randLo, randHi, choices, tooltip)
// randLo/randHi: safe randomisation window in normalised 0..1 units.
#define HD_PARAMS(X) \
 X(grainSize,"Grain Size",pGrain,gGrain,3,2000,90,120,0.05,0.85,"","Length of each grain in milliseconds") \
 X(density,"Density",pGrain,gGrain,0.5,400,35,30,0.2,0.85,"","Grains launched per second") \
 X(overlap,"Min Overlap",pGrain,gGrain,0,12,1.5,0,0,0.6,"","Lengthens grains so at least this many sound at once") \
 X(position,"Position",pGrain,gGrain,0,1,0.04,0,0,0.6,"","How far back in the 8 s buffer grains are read from") \
 X(posRand,"Position Random",pGrain,gGrain,0,1,0.08,0,0,0.8,"","Random spread of read position") \
 X(jitter,"Jitter",pGrain,gGrain,0,1,0.3,0,0,1,"","Irregular grain timing") \
 X(reverse,"Reverse",pGrain,gGrain,0,1,0.1,0,0,0.8,"","Probability a grain plays backwards") \
 X(envShape,"Envelope",pGrain,gGrain,0,4,0,0,0,1,"Hann|Gaussian|Exp Decay|Exp Swell|Custom","Grain amplitude shape") \
 X(envSkew,"Env Peak",pGrain,gGrain,0.02,0.98,0.5,0,0,1,"","Peak position of the Custom envelope") \
 X(grainFb,"Feedback",pGrain,gGrain,0,0.98,0.1,0,0,0.6,"","Grain output written back into the buffer") \
 X(freeze,"Freeze",pGrain,gNone,0,1,0,0,0,1,"Off|On","Stops recording and keeps granulating what is held") \
 X(grainLevel,"Grain Level",pGrain,gNone,0,1.5,1,0,0,1,"","Volume of the grain cloud") \
 X(through,"Source Level",pGrain,gNone,0,1,0.15,0,0,0.4,"","Unprocessed input sent into glitch, spectral and effects") \
 X(noiseLevel,"Noise Level",pNoise,gTexture,0,1,0,0,0,0.65,"","Volume of the noise cloud") \
 X(noiseColor,"Colour",pNoise,gTexture,0,3,1,0,0,1,"White|Pink|Brown|Dust","Noise source") \
 X(noiseDensity,"Noise Density",pNoise,gTexture,1,400,80,60,0.2,0.95,"","Noise grains per second") \
 X(noiseSize,"Noise Size",pNoise,gTexture,2,1500,60,90,0,0.8,"","Noise grain length in milliseconds") \
 X(noiseFreq,"Noise Pitch",pNoise,gTexture,60,16000,3500,1500,0.25,0.95,"","Centre frequency of noise grains") \
 X(noiseSpread,"Freq Spread",pNoise,gTexture,0,4,1.5,0,0,1,"","Random frequency range in octaves") \
 X(noiseRes,"Resonance",pNoise,gTexture,0,1,0.25,0,0,0.85,"","From airy (low) to pitched and glassy (high)") \
 X(noiseEnv,"Noise Envelope",pNoise,gTexture,0,4,0,0,0,1,"Hann|Gaussian|Exp Decay|Exp Swell|Custom","Noise grain shape") \
 X(noiseFollow,"Follow Input",pNoise,gTexture,0,1,0.7,0,0.3,1,"","Noise loudness tracks the input") \
 X(noiseImprint,"Imprint",pNoise,gTexture,0,1,0.4,0,0,1,"","Shapes the noise with the input's spectrum (16-band vocoder)") \
 X(rhythmDiv,"Division",pRhythm,gRhythm,0,9,5,0,0.2,0.8,"1/2|1/4|1/4T|1/8D|1/8|1/8T|1/16|1/16T|1/32|1/64","Step length, synced to host tempo") \
 X(grainSync,"Grain Trigger",pRhythm,gRhythm,0,2,0,0,0,1,"Free|Synced|Euclidean","Free uses Density; other modes fire bursts on steps") \
 X(burst,"Burst Grains",pRhythm,gRhythm,1,32,6,0,0,0.6,"","Grains per triggered step") \
 X(steps,"Steps",pRhythm,gRhythm,2,32,16,0,0.1,1,"","Euclidean pattern length") \
 X(hits,"Hits",pRhythm,gRhythm,1,32,7,0,0.05,0.5,"","Active steps in the pattern") \
 X(rotate,"Rotate",pRhythm,gRhythm,0,31,0,0,0,0.5,"","Rotates the pattern") \
 X(gate,"Gate Depth",pRhythm,gRhythm,0,1,0,0,0,0.8,"","Mutes steps outside the pattern") \
 X(stutter,"Stutter Chance",pRhythm,gRhythm,0,1,0,0,0,0.6,"","Probability a step repeats the previous slice") \
 X(repeats,"Max Repeats",pRhythm,gRhythm,1,16,4,0,0,0.6,"","Stutter loops per step (random up to this)") \
 X(skip,"Skip Chance",pRhythm,gRhythm,0,1,0,0,0,0.5,"","Probability of jumping to an older slice") \
 X(revRepeat,"Reverse Chance",pRhythm,gRhythm,0,1,0.2,0,0,0.8,"","Probability a repeated slice is reversed") \
 X(polySteps,"Poly Steps",pRhythm,gRhythm,2,32,12,0,0.05,0.5,"","Second Euclidean lane, adds grain bursts") \
 X(polyHits,"Poly Hits",pRhythm,gRhythm,0,32,0,0,0,0.3,"","Hits in the second lane (0 = off)") \
 X(pitch,"Grain Pitch",pPitch,gPitch,-36,36,0,0,0.33,0.67,"","Transpose grains, semitones") \
 X(pitchRand,"Pitch Random",pPitch,gPitch,0,24,0,0,0,0.6,"","Random pitch per grain, semitones") \
 X(scale,"Quantise",pPitch,gPitch,0,5,0,0,0,1,"Free|Semitones|Octaves|Fifths|Major|Pentatonic","Snaps grain pitch to intervals of the source") \
 X(detune,"Micro Detune",pPitch,gPitch,0,50,6,0,0,0.8,"","Random fine tuning in cents") \
 X(octUp,"Octave Up",pPitch,gPitch,0,1,0,0,0,0.6,"","Share of grains raised one octave") \
 X(octDown,"Octave Down",pPitch,gPitch,0,1,0,0,0,0.4,"","Share of grains lowered one octave") \
 X(specBlur,"Spectral Blur",pPitch,gPitch,0,1,0,0,0,0.85,"","Smears the spectrum over time") \
 X(specSmear,"Harmonic Smear",pPitch,gPitch,0,1,0,0,0,0.7,"","Spreads energy across neighbouring frequencies") \
 X(specDust,"Phase Dust",pPitch,gPitch,0,1,0,0,0,0.8,"","Randomises phase: turns audio into airy noise") \
 X(specFreeze,"Spectral Freeze",pPitch,gNone,0,1,0,0,0,1,"Off|On","Holds the current spectrum") \
 X(vowelAmt,"Vowel Amount",pPitch,gPitch,0,1,0,0,0,0.6,"","Formant filter strength") \
 X(vowel,"Vowel",pPitch,gPitch,0,4,0,0,0,1,"","Morphs A - E - I - O - U") \
 X(spread,"Stereo Spread",pGrain,gSpatial,0,1,0.7,0,0.3,1,"","Random grain panning") \
 X(pan,"Grain Pan",pGrain,gSpatial,-1,1,0,0,0.35,0.65,"","Centre of the grain cloud") \
 X(width,"Width",pFx,gSpatial,0,2,1,0,0.4,0.85,"","Mid/side width (0 = mono)") \
 X(bits,"Bit Depth",pFx,gFx,2,16,16,0,0.4,1,"","Bit reduction (16 = off)") \
 X(downsample,"Downsample",pFx,gFx,1,64,1,8,0,0.45,"","Sample-rate reduction (1 = off)") \
 X(driveMode,"Drive Type",pFx,gFx,0,3,0,0,0,1,"Soft|Hard Clip|Fold|Multiband","Distortion curve") \
 X(drive,"Drive",pFx,gFx,0,36,0,0,0,0.4,"","Drive in dB (0 = off)") \
 X(ringFreq,"Ring Freq",pFx,gFx,1,5000,220,200,0.1,0.8,"","Ring modulator frequency") \
 X(ringMix,"Ring Mix",pFx,gFx,0,1,0,0,0,0.35,"","Ring modulator amount") \
 X(shift,"Freq Shift",pFx,gFx,-1000,1000,0,0,0.3,0.7,"","Frequency shifter in Hz (0 = off)") \
 X(combNote,"Resonator Note",pFx,gFx,24,96,60,0,0.3,0.8,"","Root note of the resonators (MIDI number)") \
 X(combFb,"Resonance Decay",pFx,gFx,0,0.99,0.85,0,0.5,0.95,"","Resonator ring time") \
 X(combMix,"Resonator Mix",pFx,gFx,0,1,0,0,0,0.5,"","Tuned comb filters (root, fifth, octave)") \
 X(cutoff,"Filter Cutoff",pFx,gFx,30,20000,20000,1000,0.45,1,"","Filter frequency") \
 X(filterRes,"Filter Res",pFx,gFx,0,0.95,0.1,0,0,0.6,"","Filter resonance") \
 X(filterType,"Filter Type",pFx,gFx,0,2,0,0,0,0.6,"Low Pass|Band Pass|High Pass","Filter mode") \
 X(delayDiv,"Delay Time",pFx,gFx,0,9,3,0,0,0.8,"1/2|1/4|1/4T|1/8D|1/8|1/8T|1/16|1/16T|1/32|1/64","Tempo-synced delay") \
 X(delayFb,"Delay Feedback",pFx,gFx,0,0.95,0.35,0,0,0.75,"","Delay repeats") \
 X(delayMix,"Delay Mix",pFx,gFx,0,1,0,0,0,0.45,"","Ping-pong delay amount") \
 X(revSize,"Reverb Decay",pFx,gFx,0.3,30,4,4,0.2,0.85,"","Reverb time in seconds") \
 X(revDamp,"Reverb Damping",pFx,gFx,0,1,0.3,0,0,0.7,"","Darkens the tail") \
 X(diffusion,"Diffusion",pFx,gFx,0,1,0.7,0,0.3,1,"","Smoothness of the reverb onset") \
 X(shimmer,"Shimmer",pFx,gFx,0,1,0,0,0,0.75,"","Octave-up feedback inside the reverb") \
 X(revReverse,"Reverse Wash",pFx,gFx,0,1,0,0,0,0.6,"","Feeds reversed audio into the reverb") \
 X(air,"Air",pFx,gFx,0,1,0,0,0,0.7,"","High shelf sparkle") \
 X(revMix,"Reverb Mix",pFx,gFx,0,1,0.2,0,0,0.6,"","Reverb amount") \
 X(slot1,"Chain 1",pFx,gNone,0,7,0,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","First effect") \
 X(slot2,"Chain 2",pFx,gNone,0,7,1,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","Second effect") \
 X(slot3,"Chain 3",pFx,gNone,0,7,2,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","Third effect") \
 X(slot4,"Chain 4",pFx,gNone,0,7,3,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","Fourth effect") \
 X(slot5,"Chain 5",pFx,gNone,0,7,4,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","Fifth effect") \
 X(slot6,"Chain 6",pFx,gNone,0,7,5,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","Sixth effect") \
 X(slot7,"Chain 7",pFx,gNone,0,7,6,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","Seventh effect") \
 X(slot8,"Chain 8",pFx,gNone,0,7,7,0,0,1,"Crush|Drive|Ring+Shift|Resonator|Filter|Delay|Reverb|Width","Eighth effect") \
 X(mix,"Dry / Wet",pMaster,gNone,0,1,0.8,0,0,1,"","Balance of input and processed sound") \
 X(output,"Output",pMaster,gNone,-24,12,0,0,0,1,"","Output level in dB")

#define HD_MODPARAMS(X) \
 HD_LFO(X,1,0,0.2) HD_LFO(X,2,1,1.3) HD_LFO(X,3,5,3) \
 HD_SLOT(X,1) HD_SLOT(X,2) HD_SLOT(X,3) HD_SLOT(X,4) HD_SLOT(X,5) HD_SLOT(X,6) HD_SLOT(X,7) HD_SLOT(X,8) \
 X(envSpeed,"Follower Speed",pMod,gMod,0,1,0.5,0,0,1,"","Envelope follower response") \
 HD_STEP(X,1) HD_STEP(X,2) HD_STEP(X,3) HD_STEP(X,4) HD_STEP(X,5) HD_STEP(X,6) HD_STEP(X,7) HD_STEP(X,8) \
 HD_STEP(X,9) HD_STEP(X,10) HD_STEP(X,11) HD_STEP(X,12) HD_STEP(X,13) HD_STEP(X,14) HD_STEP(X,15) HD_STEP(X,16)

#define HD_LFO(X,n,shape,rate) \
 X(lfo##n##Shape,"LFO " #n " Shape",pMod,gMod,0,7,shape,0,0,1,"Sine|Triangle|Square|Saw|Rev Saw|Random|Smooth|Steps","LFO waveform (Steps uses the step sequencer)") \
 X(lfo##n##Rate,"LFO " #n " Rate",pMod,gMod,0.01,30,rate,1,0,0.7,"","Speed in Hz when Sync is Free") \
 X(lfo##n##Sync,"LFO " #n " Sync",pMod,gMod,0,6,0,0,0,1,"Free|4 bars|1 bar|1/2|1/4|1/8|1/16","Cycle length locked to tempo") \
 X(lfo##n##Phase,"LFO " #n " Phase",pMod,gMod,0,1,0,0,0,1,"","Phase offset")
#define HD_SLOT(X,n) \
 X(mod##n##Src,"Mod " #n " Source",pMod,gMod,0,5,0,0,0,1,"Off|LFO 1|LFO 2|LFO 3|Envelope|Sample+Hold","Modulation source") \
 X(mod##n##Dst,"Mod " #n " Target",pMod,gMod,0,1,0,0,0,1,"*DEST*","Parameter to move") \
 X(mod##n##Amt,"Mod " #n " Amount",pMod,gMod,-1,1,0,0,0.25,0.75,"","Depth, as a share of the target's range")
#define HD_STEP(X,n) X(step##n,"Step " #n,pMod,gMod,-1,1,0,0,0,1,"","Step sequencer value")

enum Id {
#define HD_E(id,...) id,
  HD_PARAMS(HD_E) HD_MODPARAMS(HD_E)
#undef HD_E
  numParams };

struct Info { const char* id; const char* name; int page, group; float lo, hi, def, mid, rlo, rhi; const char* choices; const char* tip; };
inline const Info* table() {
  static const Info t[] = {
#define HD_I(id,name,pg,gr,lo,hi,def,mid,rl,rh,ch,tip) { #id,name,pg,gr,(float)(lo),(float)(hi),(float)(def),(float)(mid),(float)(rl),(float)(rh),ch,tip },
    HD_PARAMS(HD_I) HD_MODPARAMS(HD_I)
#undef HD_I
  }; return t; }

inline bool isChoice(int i) { return table()[i].choices[0] != 0; }
inline bool isInteger(int i) { return isChoice(i) || i==burst||i==steps||i==hits||i==rotate||i==repeats||i==polySteps||i==polyHits||i==combNote; }
// Modulation targets: every continuous parameter before the chain/master block.
inline bool isModDest(int i) { return i < slot1 && !isInteger(i); }
inline int numDests() { int n=0; for (int i=0;i<slot1;++i) n+=isModDest(i); return n; }
inline int destParam(int k) { for (int i=0;i<slot1;++i) if (isModDest(i) && k--==0) return i; return grainSize; }
inline bool isDestChoice(int i) { return table()[i].choices[0]=='*'; }
inline float maxValue(int i) { return isDestChoice(i) ? (float)(numDests()-1) : table()[i].hi; }

inline float skewOf(const Info& p) { return p.mid>0 ? std::log(0.5f)/std::log((p.mid-p.lo)/(p.hi-p.lo)) : 1.0f; }
inline float toNorm(int i, float v) { const auto& p=table()[i]; float x=std::clamp((v-p.lo)/(maxValue(i)-p.lo),0.f,1.f); return std::pow(x,skewOf(p)); }
inline float fromNorm(int i, float n) { const auto& p=table()[i]; float v=p.lo+(maxValue(i)-p.lo)*std::pow(std::clamp(n,0.f,1.f),1.f/skewOf(p)); return isInteger(i)?std::round(v):v; }

struct Values { float v[numParams]; Values(){ for(int i=0;i<numParams;++i) v[i]=table()[i].def; } float operator[](int i) const {return v[i];} float& operator[](int i){return v[i];} };
}
