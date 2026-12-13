#include "../src/CinematicTypography.hpp"
#include <cassert>
#include <limits>
int main(){
 using namespace lyra_cine_type;
 lyra_cine_smart::Cue c{};c.timed=true;c.vocal=true;c.audioValid=true;c.energy=1;c.onset=1;c.localDensity=5;
 Director director;auto d=director.update(c,16,true);
 assert(d.energy==1&&d.density==1);assert(expression(d,65,2)==0);
 assert(wordDepth(d,1,0,65,0)<wordDepth(d,0,3,65,0));
 const auto expressive=wordPose(d,1,0,100,0),limited=wordPose(d,1,0,100,2);
 assert(expressive.scale>1&&std::abs(expressive.sine)<.07f);
 assert(limited.scale==1&&limited.cosine==1&&limited.sine==0&&limited.depth==0);
 assert(anchorWeight(1,1,.5f,true)==0);
 assert(anchorWeight(1,1,1.2f,true)==0);
 assert(anchorWeight(1,1,3.f,true)==1);
 assert(fitScale(1,100,20,3,1)<=.02f);
 assert(flybyTarget(c,0.f,1.f,2.f,65,0)==0.f);
 assert(flybyTarget(c,.5f,1.f,2.f,65,0)>0.f);
 assert(flybyTarget(c,.5f,1.f,4.f,65,0)==0.f);
 assert(flybyTarget(c,.5f,1.f,2.f,65,2)==0.f);
 AnchorGate gate;
 assert(gate.update(1,3,false,true,100)==0);
 assert(gate.update(1,3,false,true,100)==0);
 assert(gate.update(1,3,false,true,100)==1);
 assert(gate.update(.4f,2,false,true,16)==.4f);
 assert(gate.update(.1f,2,false,true,16)==0);
 assert(gate.update(1,3,false,true,100)==0);
 assert(gate.update(1,3,true,true,100)==0);
 assert(smoothLane(.30f,.34f,16,false)>.30f&&smoothLane(.30f,.34f,16,false)<.34f);
 assert(smoothLane(.30f,.34f,16,true)==.34f);
 assert(rowSpacing(d,65,0)>=.24f);assert(barScale(d,true)>1.f);
 c.vocal=false;c.next=1000;c.elapsed=500;d=director.update(c,16,true);
 assert(d.instrument==1&&d.anticipation>0);assert(instrumentGain(d)>1);assert(instrumentHandoff(d)<1.f&&instrumentHandoff(d)>=.65f);
 assert(ambientGain(d,1)>=.70f&&ambientGain(d,0)<=1.12f);
 c.audioValid=false;c.energy=std::numeric_limits<float>::quiet_NaN();c.elapsed=4000;
 d=director.update(c,16,false);assert(d.energy==0&&d.accent==0&&d.anticipation==0);
 c.vocal=true;c.elapsed=100;d=director.update(c,16,false);assert(d.instrument==0);
}
