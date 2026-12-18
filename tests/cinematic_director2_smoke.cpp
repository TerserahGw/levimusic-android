#include "../src/CinematicDirectorCore.hpp"
#include "../src/CinematicProcedural.hpp"
#include <cassert>
int main(){
 using namespace lyra_cine_v2;
 using lyra_cine_smart::Cue;
 assert(lyra_cine::shotCount==40);
 assert(hologramIntent(false,true,true,false,0,60000,5)==Hologram::None);
 assert(hologramIntent(true,true,true,false,2000,60000,5)==Hologram::Intro);
 assert(hologramIntent(true,true,true,true,2000,60000,5)==Hologram::None);
 assert(hologramIntent(true,true,true,false,52000,60000,5)==Hologram::Outro);
 assert(hologramIntent(true,true,true,false,52000,60000,5,1)==Hologram::None);
 assert(hologramIntent(true,true,true,false,2000,60000,5,1)==Hologram::Intro);
 assert(hologramIntent(true,true,true,false,2000,60000,5,2)==Hologram::None);
 assert(hologramIntent(true,true,false,false,52000,60000,5)==Hologram::None);
 lyra_music_signal::Sample s{.9f,.5f,.3f,.8f,.85f,140.f,.9f,1,1000,1000,true};
 Cue cue;cue.elapsed=1000;cue.trackDuration=60000;cue.audioValid=true;cue.energy=.85f;cue.hologramStage=1;
 auto intro=context(cue,s,1050,1,0);assert(intro.fresh&&intro.holo==Hologram::Intro&&family(intro,2)==1);
 assert(shotBias(intro,37,0,Phase::Intro)>shotBias(intro,32,0,Phase::Intro));
 assert(!specialCut(intro,0,5000,40000)&&specialCut(intro,0,7000,40000)&&!specialCut(intro,1,7000,40000));
 auto imminent=intro;imminent.nextLyricMs=400;assert(!specialCut(imminent,0,7000,40000));
 auto end=intro;end.holo=Hologram::Outro;end.remainingMs=2000;assert(!specialCut(end,0,7000,40000));
 end.remainingMs=6000;assert(specialCut(end,0,7000,40000));end.vocal=true;assert(!specialCut(end,0,7000,40000));
 cue.hologramStage=0;cue.vocal=true;cue.timed=true;cue.localDensity=6;
 const auto dense=context(cue,s,1050,1,0);assert(family(dense,3)==1);
 assert(shotBias(dense,33,0,Phase::Dense)>shotBias(dense,39,0,Phase::Dense));
 const auto look=target(dense,0,100);assert(look.roll<1.f&&look.framing<1.f);
 const auto slow=approach({},look,16);assert(slow.roll<1.f&&slow.roll>look.roll);
 const auto stale=context(cue,s,3000,0,2);assert(!stale.fresh&&stale.energy==0&&target(stale,0,100).roll==1);
 assert(lyricMotionGain(39,cue,2)<lyricMotionGain(32,cue,0));
 const auto card=cardLayout(1,37,.5f,true);assert(card.y<0.f&&card.x>.25f&&card.size<.65f);
 assert(!cardVisible(2,38,.5f,false,true,false));
 assert(cardVisible(1,0,.5f,false,true,false));
 assert(!cardVisible(1,38,.5f,false,false,true));
 assert(cardVisible(0,38,.5f,false,false,false));
 assert(!cardVisible(0,38,.5f,true,true,false));
 assert(cardLayout(1,37,.5f,false).size==1.f);
 VocalEnvelope envelope;
 for(int i=0;i<60;++i)envelope.update(true,.016f);
 const float sustained=envelope.value;
 for(int i=0;i<15;++i)envelope.update(false,.016f);
 assert(envelope.value>=sustained);
 for(int i=0;i<90;++i)envelope.update(false,.016f);
 assert(envelope.value<.06f);
 CardLayoutBlend layout;
 const auto first=layout.update(card,.016f,true);assert(first.y==card.y&&first.x==card.x);
 for(int i=0;i<90;++i)layout.update(card,.016f,true);
 assert(std::abs(layout.current.y-card.y)<.001f);
 const auto exit=layout.update({},.016f,true);assert(exit.y<0&&exit.y>card.y);
 assert(layout.update(card,.016f,false).size==1.f);
 assert(layout.update(card,.016f,true).x==card.x);
 CardPresence presence;assert(presence.updateMode(true)&&presence.alpha==0.f);
 assert(presence.update(true,.016f)<.1f);assert(presence.updateMode(false)&&presence.alpha==0.f);
 assert(cardScale(4.f,4.f,1.f)<=.581f);
 assert(!cardVisible(0,-1,.5f,false,true,false));assert(!cardVisible(1,38,.99f,false,true,false));
 lyra_cine_intel::ShotMemory memory;
 uint32_t historySeed=456;int previous=-1;
 std::array<int,3> last{{-1,-1,-1}};
 for(int i=0;i<200;++i){
  const int shot=memory.select(historySeed,1,Phase::Intro,false,previous,3,intro);
  for(int recent:last)assert(shot!=recent);
  last[i%3]=shot;previous=shot;
 }
 lyra_cine_intel::DirectorCore dir;lyra_cine_intel::Settings settings;settings.group=0;settings.sky=1;
 cue={};cue.elapsed=2000;cue.trackDuration=120000;cue.hologramStage=1;
 uint32_t seed=123;auto decision=dir.choose(seed,cue,s,1050,-1,settings);
 assert(decision.shot==36||decision.shot==37);
 for(int i=0;i<4;++i) {
  cue.elapsed+=300;
  decision=dir.choose(seed,cue,s,1050+300*(i+1),decision.shot,settings);
  assert(decision.shot>=0&&decision.shot<lyra_cine::shotCount);
 }
 settings.group=4;decision=dir.choose(seed,cue,s,1050,decision.shot,settings);
 assert(!decision.intelligent&&lyra_cine::family(decision.shot)==3);
 for(int shot=32;shot<40;++shot){
  lyra_cine::ProceduralPath p;p.build(shot,.8f,1,{},75,Phase::Build,seed,nullptr,2,0);
  assert(p.minimumDuration()>=7500&&p.minimumDuration()<=120000);
  for(int i=0;i<100;++i){auto a=p.sample(i*.01f);assert(std::hypot(a.x,a.z)>=2.649f&&std::hypot(a.x,a.z)<=5.001f&&a.y>=-.351f&&a.y<=3.151f);}
 }
}
