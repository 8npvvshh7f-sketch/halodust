#pragma once
#include "params.h"
#include "dsp.h"
namespace hd {
// group == gNone randomises every group. `base` is the last loaded preset, so the
// same preset + seed + intensity always gives the same result. Each parameter has
// its own stream, so locking one does not change what the others get.
inline void randomise(Values& out,const Values& base,int group,float intensity,uint32_t seed,const bool* locked){
  for(int i=0;i<numParams;++i){
    const Info& p=table()[i];
    if(p.group==gNone || (group!=gNone && p.group!=group) || (locked && locked[i])) continue;
    Rng r; r.seed(seed*31u+(uint32_t)i*101u+7u);
    float u=r.uni(), v=r.uni();
    float target=p.rlo+(p.rhi-p.rlo)*u;
    if(isChoice(i)) out[i]= v<intensity ? fromNorm(i,target) : base[i];
    else out[i]=fromNorm(i, toNorm(i,base[i])+intensity*(target-toNorm(i,base[i])));
  }
}
}
