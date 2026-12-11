#include "../src/CinematicLyricsLayout.hpp"
#include "../src/CinematicSmart.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lyra_cine_lyrics;
 Controls small,large;
 small.update(4,100,5,70,1,16,true);
 large.update(4,200,5,70,1,16,true);
 float a=glyphScale(small,20,10,false,true,1),b=glyphScale(large,20,10,false,true,1);
 assert(b>a);
 auto x=fxEnvelope(a,20,10),y=fxEnvelope(b,20,10);
 assert(y.particleSize>x.particleSize&&y.particleX>x.particleX&&y.particleY>x.particleY&&y.trail>x.trail&&y.split>x.split&&y.lift>x.lift);
 assert(instrumentalSize(large,true)>instrumentalSize(small,true));
 assert(compositionLane(.34f,.5f,4.f,1.f)==.34f);
 assert(compositionLane(.34f,5.f,4.f,1.f)<.34f);
 assert(compositionLane(.34f,10.f,4.f,1.f)==0.f);
 Controls capped; capped.update(4,1000,12,70,1,16,true);
 assert(instrumentalSize(capped,true)<=capped.depth*.48f*capped.lens);
 assert(fxGain(.5f,0,1,1)==0.f&&fxGain(.5f,1,1,1)>fxGain(.5f,1,0,0));
 assert(std::isfinite(fxEnvelope(NAN,NAN,NAN).particleSize));
 using namespace lyra_cine_smart;
 Cue c;c.trackDuration=180000;c.elapsed=2000;c.timed=true;
 assert(phase(c)==Phase::Intro&&directedFamily(c)==2);
 c.elapsed=60000;c.vocal=true;c.localDensity=5;
 assert(phase(c)==Phase::Dense&&directedFamily(c)==1&&phasePace(c)>1.f);
 c.localDensity=1;c.audioValid=true;c.energy=.9f;c.onset=.8f;
 assert(phase(c)==Phase::Climax&&directedFamily(c)==3);
 assert(beatDolly(c,0)==0.f&&beatDolly(c,35)>0.f&&beatDolly(c,100)<=.055f);
 c.audioValid=false;assert(beatDolly(c,100)==0.f&&phase(c)==Phase::Vocal);
 c.elapsed=175000;assert(phase(c)==Phase::Outro);
}
