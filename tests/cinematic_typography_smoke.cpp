#include "../src/CinematicTypography.hpp"
#include <cassert>
#include <limits>
int main(){
 using namespace lyra_cine_type;
 lyra_cine_smart::Cue c{};c.timed=true;c.vocal=true;c.audioValid=true;c.energy=1;c.onset=1;c.localDensity=5;
 Director director;auto d=director.update(c,16,true);
 assert(d.energy==1&&d.density==1);assert(expression(d,65,2)==0);
 assert(wordDepth(d,1,0,65,0)<wordDepth(d,0,3,65,0));
 assert(rowSpacing(d,65,0)>=.24f);assert(barScale(d,true)>1.f);
 c.vocal=false;c.next=1000;c.elapsed=500;d=director.update(c,16,true);
 assert(d.instrument==1&&d.anticipation>0);assert(instrumentGain(d)>1);
 assert(ambientGain(d,1)>=.70f&&ambientGain(d,0)<=1.12f);
 c.audioValid=false;c.energy=std::numeric_limits<float>::quiet_NaN();c.elapsed=4000;
 d=director.update(c,16,false);assert(d.energy==0&&d.accent==0&&d.anticipation==0);
 c.vocal=true;c.elapsed=100;d=director.update(c,16,false);assert(d.instrument==0);
}
