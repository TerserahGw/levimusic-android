#include "../src/AdaptiveCinematic.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lyra_cine_adaptive;
 lyra_cine_smart::Cue c;c.elapsed=20000;c.trackDuration=100000;c.audioValid=true;c.energy=.7f;c.futureEnergy=.9f;
 auto instrumental=focus(c);assert(instrumental.spectacle>.6f&&instrumental.anticipation>.5f);
 c.timed=true;c.vocal=true;c.localDensity=5.f;
 auto vocal=focus(c);assert(vocal.lyrics==1.f&&vocal.spectacle<instrumental.spectacle);
 auto hidden=focus(c,0.f);assert(hidden.lyrics==0.f&&hidden.spectacle==instrumental.spectacle);
 auto partial=focus(c,.5f);assert(partial.lyrics==.5f&&partial.spectacle>vocal.spectacle&&partial.spectacle<hidden.spectacle);
 auto a=target(vocal,0.f,100,0);assert(a.roll<1.f&&a.particles<1.f);
 auto b=target(instrumental,0.f,100,0);assert(b.sky>1.f&&b.particles>1.f);
 auto neutral=target(vocal,1.f,100,2);assert(neutral.dolly==1.f&&neutral.roll==1.f&&neutral.particles==1.f);
 auto off=target(vocal,1.f,0,0);assert(off.dolly==1.f&&off.sky==1.f);
 lyra_music_signal::Sample s{};s.valid=true;s.stamp=1000;s.beatAt=600;s.bpm=120.f;s.confidence=.9f;
 assert(beatPreparation(c,s,1000)>0.f);assert(beatPreparation(c,s,1400)==0.f);
 s.confidence=.4f;assert(beatPreparation(c,s,1000)==0.f);
 s.confidence=.9f;c.trackDuration=20050;assert(beatPreparation(c,s,1000)==0.f);c.trackDuration=100000;
 c.audioValid=false;c.futureEnergy=NAN;assert(focus(c).anticipation==0.f&&beatPreparation(c,s,1000)==0.f);
 c.vocal=false;c.next=20100;assert(focus(c).lyrics>0.f);c.next=-1;assert(focus(c).lyrics==0.f);
 assert(style(0).motion==1.f&&style(5).motion<style(1).motion);
 assert(paceSpeed(100,2)>100&&paceSpeed(100,1)<100);
 assert(scaleStrength(100,style(2).motion)==100&&scaleStrength(0,style(4).motion)==0);
 assert(lyricMotion(1.f,true,1.f)<lyricMotion(0.f,false,0.f));
 const float pulse=prebeatEnvelope(0.f,1.f,45.f);assert(pulse>.6f&&pulse<.7f);
 assert(prebeatEnvelope(pulse,0.f,45.f)<pulse);
 assert(blendRgb(0xff000000u,0xffffffffu,.5f)==0xff808080u);
 assert(blendRgb(0xff123456u,0xffabcdefu,0.f)==0xff123456u);
 assert(lyricHandoff(0)==1.f&&lyricHandoff(96)==0.f&&lyricHandoff(48)==.5f);
 assert(visibleLyricFocus(false,.9f,false)==0.f);
 assert(visibleLyricFocus(true,0.f,false)==1.f);
 assert(visibleLyricFocus(false,.6f,true)==.6f);
 assert(visibleLyricFocus(false,NAN,true)==0.f);
 assert(pathStrength(80,0)==80&&pathStrength(80,5)<pathStrength(80,1)&&pathStrength(80,2)==100);
 const auto published=visibilityStamp(.6f,1000);
 assert(std::abs(freshVisibility(published,1100)-.6f)<.005f);
 assert(freshVisibility(published,1251)==0.f&&freshVisibility(published,999)==0.f&&freshVisibility(0,1000)==0.f);
 AnchorRecovery recovery;
 for(int i=0;i<5;++i)assert(!recovery.update(1,true,0.f,0.f,100.f));
 assert(recovery.update(1,true,0.f,0.f,100.f));
 for(int i=0;i<10;++i)assert(!recovery.update(1,true,0.f,0.f,100.f));
 for(int i=0;i<10;++i)assert(!recovery.update(2,true,.8f,0.f,100.f));
 for(int i=0;i<10;++i)assert(!recovery.update(2,true,0.f,.1f,100.f));
 for(int i=0;i<5;++i)assert(!recovery.update(2,true,0.f,0.f,100.f));
 assert(!recovery.update(2,false,0.f,0.f,100.f));
 for(int i=0;i<5;++i)assert(!recovery.update(2,true,0.f,0.f,100.f));
 assert(recovery.update(2,true,0.f,0.f,100.f));
 Blend blend;assert(blend.update(a,1000,16.f,false).roll==1.f);
 for(int i=1;i<=30;++i)blend.update(a,1000+i*16,16.f,false);
 assert(blend.value.roll<.9f&&blend.value.roll>a.roll);
 assert(blend.update(a,20,16.f,false).roll==1.f);
 assert(blend.update(a,40,16.f,true).roll==1.f);
}
