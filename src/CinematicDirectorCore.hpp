#pragma once
#include "CinematicIntelligence.hpp"
#include "CinematicMotion.hpp"
namespace lyra_cine_intel {
// Pure director: no game pointers, render hooks, player writes or clock access.
struct Settings {
 int group=0,preferred=-1,duration=20,speed=100,dynamics=50;
 bool intelligent=true,audioAware=true,terrainRestricted=false;
 int beatDelayMs=0;
 uint64_t entryOverhead=0;
 int mood=0;
 unsigned sky=0;int pressure=0;
};
struct Decision {
 int shot=-1,family=-1;
 uint64_t duration=0;
 Timeline timeline{};
 Phase phase=Phase::Neutral;
 bool intelligent=false;
};
class DirectorCore {
 lyra_cine::Director bag_{};
 Story story_{};
 ShotMemory memory_{};
 lyra_cine_smart::PhaseLatch latch_{};
 int usedHologram_=0;
public:
 void resetStory(){story_.reset();latch_={};usedHologram_=0;}
 // A cover card may hold a completed path, not restart it repeatedly.
 static bool shouldAdvance(uint64_t age,uint64_t end,bool covered){return !covered&&age>=end;}
 Phase phase()const{return story_.phase;}
 int cursor()const{return bag_.cursor;}
 int count()const{return bag_.count;}
 int earlyCut(const lyra_cine_smart::Cue& c,uint64_t now,uint64_t age,uint64_t duration,int currentShot,const lyra_cine_v2::Context& context={}){
  if(currentShot<0||currentShot>=lyra_cine::shotCount)return -1;
  const bool initial=!story_.last;
  const bool seek=story_.last&&(int64_t(c.elapsed)+250<story_.position||int64_t(c.elapsed)-story_.position>2500);
  story_.update(c,now);
  const int family=story_.family(c);
  if(initial||seek){if(seek)usedHologram_=0;latch_.reset(lyra_cine::family(currentShot),now);return -1;}
  if(lyra_cine_v2::specialCut(context,usedHologram_,age,duration)){return lyra_cine_v2::family(context,family);}
  const int stable=latch_.update(family,now);
  return lyra_cine_smart::adaptiveCut(c,age,duration,lyra_cine::family(currentShot),stable)?stable:-1;
 }
 // Hold the completed endpoint briefly for a fresh beat, never retime an active path.
 uint64_t endpointBeatHold(const lyra_cine_smart::Cue& cue,const lyra_music_signal::Sample& signal,uint64_t now,int delayMs,uint64_t budget)const{
  if(!cue.audioValid||!budget)return 0;
  const int next=lyra_music_signal::nextBeatMs(signal,now,cue.elapsed);
  if(next<0)return 0;
  const double period=60000.0/signal.bpm;
  const double until=double(next-cue.elapsed)+std::clamp(delayMs,0,500);
  const auto wait=uint64_t(std::max(0.0,std::round(std::fmod(until,period))));
  if(wait>std::min<uint64_t>(budget,250)||(cue.trackDuration>0&&int64_t(cue.elapsed)+int64_t(wait)>=cue.trackDuration))return 0;
  return wait;
 }
 Decision choose(uint32_t& seed,const lyra_cine_smart::Cue& cue,const lyra_music_signal::Sample& signal,uint64_t now,int previous,const Settings& s){
  Decision d;
  auto effective=cue;
  if(!s.audioAware){effective.audioValid=false;effective.energy=0.f;effective.onset=0.f;effective.futureEnergy=-1.f;}
  d.intelligent=s.intelligent&&s.group==0;
  if(d.intelligent)story_.update(effective,now);
  else resetStory();
  d.phase=story_.phase;
  auto context=d.intelligent?lyra_cine_v2::context(effective,signal,now,s.sky,s.pressure):lyra_cine_v2::Context{};
  // Consume a staging opportunity only when selecting a new shot.
  // Subsequent shots during the same card window return to normal scoring.
  if(context.holo!=lyra_cine_v2::Hologram::None){
   if(int(context.holo)==usedHologram_)context.holo=lyra_cine_v2::Hologram::None;
   else usedHologram_=int(context.holo);
  }
  d.family=s.preferred>=0?s.preferred:(d.intelligent?lyra_cine_v2::family(context,story_.family(effective)):lyra_cine_smart::preferredFamily(effective));
  d.timeline=d.intelligent?plan(effective,signal,now,d.family):Timeline{};
  if(d.timeline.beat>=0&&s.audioAware){
   const int64_t shifted=int64_t(d.timeline.beat)+std::clamp(s.beatDelayMs,0,500);
   d.timeline.beat=shifted<=std::numeric_limits<int>::max()&&(cue.trackDuration<=0||shifted<=cue.trackDuration)?int(shifted):-1;
  }
  d.shot=d.intelligent?memory_.select(seed,d.family,d.phase,s.terrainRestricted,previous,s.mood,context):bag_.next(seed,s.group,d.family);
  latch_.reset(d.family,now);
  const int duration=std::clamp(s.duration+int(lyra_cine::randomNext(seed)%7)-3,8,60);
  const float pace=lyra_cine_smart::durationFactor(effective,s.dynamics)*(d.intelligent?lyra_cine_smart::phasePace(effective):1.f);
  const int speed=std::clamp(int(std::lround(s.speed/pace)),50,200);
  d.duration=lyra_cine::shotDuration(duration,speed,lyra_cine::angularTravel(d.shot)*1.08f,4.5f);
  if(d.intelligent&&s.audioAware){
   const auto full=d.duration+s.entryOverhead;
   d.duration=alignDuration(full,d.timeline,signal,cue.elapsed)-s.entryOverhead;
  }
  return d;
 }
};
}
