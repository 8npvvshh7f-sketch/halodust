#include "../core/granular.h"
#include <cstdio>
using namespace hd;
int main(){ Values p; p[pitchRand]=12; Granulator g; g.prepare(48000); float peak=0; double e=0;
  for(int i=0;i<96000;++i){ float x=0.4f*std::sin(i*0.03f); g.cap.write(x,x); g.schedule(p); float l,r; g.render(l,r); if(i%32==0) g.setNorm(p); peak=std::max(peak,std::abs(l)); e+=l*l; }
  printf("granular: peak %.3f rms %.3f\n",peak,std::sqrt(e/96000)); }
