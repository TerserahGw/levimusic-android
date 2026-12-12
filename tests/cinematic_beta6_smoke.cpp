#include "../src/CinematicLyricsLayout.hpp"
#include "../src/CinematicSmart.hpp"
#include "../src/LyricsEffects.hpp"
#include "../src/LyricsVisualizer.hpp"
#include "../src/CinematicMotion.hpp"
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
 Controls medium;medium.update(4,298,5,70,1,16,true);
 Controls bigger=medium;bigger.multiplier=6.f;
 assert(glyphScale(bigger,20,10,false,true,1)>glyphScale(medium,20,10,false,true,1));
 assert(instrumentalSize(bigger,true)>instrumentalSize(medium,true));
 assert(softFit(.4f,1.f)==.4f&&softFit(3.f,1.f)>softFit(2.f,1.f)&&softFit(3.f,1.f)<1.f);
 float reveal=revealAfterCard(1,16,true);assert(reveal==0.f);
 for(int i=0;i<36;++i)reveal=revealAfterCard(reveal,10,false);
 assert(reveal>.99f&&reveal<=1.f);
 const auto mask=unsigned(lm_lyrics_fx::Glow|lm_lyrics_fx::Halo|lm_lyrics_fx::Trail);
 assert(lm_lyrics_fx::passCost(mask)==3);
 auto stride=lm_lyrics_fx::cinematicStride(1,900,mask,300);
 assert(stride==9&&lm_lyrics_fx::plan(mask,100,0,300).quads==300);
 assert(lm_lyrics_fx::cinematicStride(2,10,mask,300)==2);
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
 PhaseLatch latch;latch.reset(1,1000);
 assert(latch.update(3,1200)==1&&latch.update(1,1800)==1);
 assert(latch.update(3,2000)==1&&latch.update(3,4399)==1&&latch.update(3,4400)==3);
 assert(latch.update(-1,4500)==3);
 c.elapsed=60000;c.end=61000;c.phraseEnd=61000;
 assert(!adaptiveCut(c,15000,60000,1,3));
 c.end=64000;c.phraseEnd=64000;
 assert(adaptiveCut(c,15000,60000,1,3));
 assert(!adaptiveCut(c,10000,60000,1,3)&&!adaptiveCut(c,58000,60000,1,3));
 assert(!adaptiveCut(c,15000,60000,3,3));
 for(float w:{320.f,1080.f,2400.f})for(float h:{320.f,1080.f,2400.f}){
  auto card=cardLayout(w,h,150,1,1);
  assert(card.side<=w&&card.y>=0&&card.artistY<h&&card.titleY<card.artistY);
 }
 using namespace lm_lyrics_visualizer;
 Signal signal;signal.valid=true;signal.bands.fill(.64f);signal.trace.fill(.3f);
 for(int style:{7,8})for(int tier:{0,2}){
  const auto count=cinematicSegments(style,tier);
  assert(count>0&&count<=48);
  for(size_t i=0;i<count;++i){
   auto line=cinematicSegment(style,i,count,signal,2,.8f);
   assert(std::isfinite(line.x0)&&std::isfinite(line.y1));
   assert(std::abs(line.x0)<=.76f&&std::abs(line.x1)<=.76f&&std::abs(line.y0)<=.76f&&std::abs(line.y1)<=.76f);
  }
 }
 auto first=cinematicSegment(8,0,46,signal,0,0),second=cinematicSegment(8,23,46,signal,0,0);
 assert(first.y0!=second.y0);
 signal.valid=false;auto empty=cinematicSegment(7,0,48,signal,0,0);assert(empty.x0==0&&empty.y1==0);
 lyra_cine::Motion motion;
 motion.update({0,1,4,0,0,0},1,1000000,0,400);
 motion.update({4,3,0,.5f,.5f,.2f},2,1016667,0,400);
 const auto before=motion.current;
 motion.update({-4,3,0,.5f,.5f,.2f},2,1116667,0,400);
 assert(std::abs(lyra_cine::wrapAngle(motion.current.angle-before.angle))<=.131f);
 assert(std::abs(motion.current.height-before.height)<=.221f);
 assert(std::abs(motion.current.roll-before.roll)<=.021f);
}
