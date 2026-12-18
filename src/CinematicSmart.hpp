#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "TerrainSampler.hpp"
namespace lyra_cine_smart {
struct Cue {
 int elapsed=0,next=-1,end=-1,words=0,duration=0;
 float energy=0;
 int phraseEnd=-1;float localDensity=-1.f;
 bool timed=false,vocal=false;
 int trackDuration=0;float onset=0;bool audioValid=false;
 float futureEnergy=-1.f;
 bool hudLyrics=false;
 float hudTextLoad=0.f;
 int hologramStage=0;
};
inline float density(const Cue& c){return c.localDensity>=0.f?std::clamp(c.localDensity,0.f,8.f):c.words>0&&c.duration>0?std::min(8.f,1000.f*c.words/c.duration):0.f;}
struct Phrase{int end=-1;float density=-1.f;};
// A real word gap may be a useful transition boundary even within a long line.
template<class Words> inline Phrase wordPhrase(const Words& words,int elapsed,int lineEnd){
 if(words.empty())return {lineEnd,-1.f};
 auto next=std::upper_bound(words.begin(),words.end(),elapsed,[](int t,const auto& w){return t<w.startMs;});
 auto first=std::lower_bound(words.begin(),words.end(),elapsed-1000,[](const auto& w,int t){return w.startMs<t;});
 auto last=std::upper_bound(words.begin(),words.end(),elapsed+1000,[](int t,const auto& w){return t<w.startMs;});
 Phrase p{lineEnd,std::clamp(float(last-first)*.5f,0.f,8.f)};
 if(next!=words.begin()){
  auto it=next-1;
  for(;it!=words.end()&&it->startMs<=elapsed+2200;++it){
   const int end=it->endMs;
   const auto after=it+1;
   if(end<=elapsed||end>lineEnd)continue;
   if(after==words.end()||after->startMs-end>=180){p.end=end;break;}
  }
 }
 return p;
}
inline int preferredFamily(const Cue& c){
 if(c.timed&&!c.vocal)return 2;
 if(density(c)>3.5f)return 1;
 if(c.energy>.65f)return 3;
 return c.timed?0:-1;
}
// Heuristic musical phases, not claimed chorus/verse recognition.
// Timing is absolute track time, unlike Cue::duration (current lyric line).
enum class Phase {Neutral,Intro,Quiet,Vocal,Dense,Build,Climax,Instrumental,Outro};
inline Phase phase(const Cue& c){
 const float e=c.audioValid&&std::isfinite(c.energy)?std::clamp(c.energy,0.f,1.f):0.f;
 if(c.trackDuration>0&&c.elapsed>=std::max(c.trackDuration-12000,int(c.trackDuration*.9f)))return Phase::Outro;
 if(c.elapsed>=0&&c.elapsed<10000&&c.trackDuration>20000&&!c.vocal)return Phase::Intro;
 if(c.timed&&c.vocal&&density(c)>3.5f)return Phase::Dense;
 if(c.audioValid&&e>.72f)return Phase::Climax;
 if(c.audioValid&&e>.48f&&c.onset>.35f)return Phase::Build;
 if(c.timed&&!c.vocal)return Phase::Instrumental;
 if(c.timed&&c.vocal)return Phase::Vocal;
 if(c.audioValid&&e<.25f)return Phase::Quiet;
 return Phase::Neutral;
}
inline int directedFamily(const Cue& c){
 switch(phase(c)){
 case Phase::Intro:case Phase::Outro:case Phase::Instrumental:return 2;
 case Phase::Dense:case Phase::Quiet:return 1;
 case Phase::Build:case Phase::Climax:return 3;
 case Phase::Vocal:return 0;
 default:return preferredFamily(c);
 }
}
inline float phasePace(const Cue& c){
 switch(phase(c)){case Phase::Intro:case Phase::Outro:return 1.20f;case Phase::Dense:return 1.15f;case Phase::Quiet:return 1.12f;case Phase::Climax:return .93f;default:return 1.f;}
}
inline float beatDolly(const Cue& c,int intensity){
 if(!c.audioValid||!std::isfinite(c.onset))return 0.f;
 return .055f*std::clamp(c.onset,0.f,1.f)*std::clamp(intensity,0,100)*.01f;
}
// Ignore single-frame energy spikes. Only sustained changes of musical family
// can request an early shot, and manual shot groups never use this policy.
struct PhaseLatch{
 int family=-1,pending=-1;uint64_t since=0;bool initialized=false;
 void reset(int current,uint64_t now){family=pending=current;since=now;initialized=true;}
 int update(int candidate,uint64_t now){
  if(!initialized||now<since){reset(candidate,now);return family;}
  if(candidate<0){pending=family;since=now;return family;}
  if(candidate!=pending){pending=candidate;since=now;}
  else if(now-since>=2400)family=pending;
  return family;
 }
};
inline bool adaptiveCut(const Cue& c,uint64_t age,uint64_t duration,int currentFamily,int stableFamily){
 if(stableFamily<0||stableFamily==currentFamily||age<12000||duration<=age||duration-age<3500)return false;
 // Don't interrupt a word phrase if a nearby boundary is available.
 const int boundary=c.phraseEnd>c.elapsed?c.phraseEnd:c.end;
 if(c.timed&&c.vocal&&boundary>c.elapsed&&boundary-c.elapsed<=1800)return false;
 return true;
}
// Positive terrain evidence only. Unknown does not imply a clear ray.
inline bool restrictedTerrain(const lyra_terrain::Result& t,bool water){
 return water||t.kind==lyra_terrain::Kind::Underwater||t.kind==lyra_terrain::Kind::Room||
     t.kind==lyra_terrain::Kind::Cave||t.kind==lyra_terrain::Kind::Covered;
}
// The audited water query is contact-level evidence, not independently
// validated head submersion. Preserve the camera's enclosure and motion
// guards, but do not end a stationary shot solely on this ambiguous flag.
inline bool cameraTerrainRestricted(const lyra_terrain::Result& t){
 return t.kind==lyra_terrain::Kind::Room||t.kind==lyra_terrain::Kind::Cave||t.kind==lyra_terrain::Kind::Covered;
}
// Ignore uncommitted or stale ready timestamps, including a writer racing
// the render frame clock. No camera cut is requested for a cancelled card.
inline bool readyTrack(uint64_t now,uint64_t start,uint64_t ready,uint64_t seen){
 return start&&ready>=start&&ready<=now&&ready!=seen;
}
// Unlike alpha, this includes the first zero-alpha frame of the card.
inline bool trackCardActive(uint64_t now,uint64_t start,uint64_t ready,int duration,bool enabled){
 if(!enabled||!start||now<start||now-start>=16000)return false;
 return ready<start||now<ready||now-ready<uint64_t(std::clamp(duration,1000,6000));
}
inline float trackCardAlpha(uint64_t now,uint64_t start,uint64_t ready,int duration,bool enabled){
 if(!enabled||!start||now<start||now-start>=16000)return 0.f;
 const auto age=now-start;
 const float enter=std::clamp(float(age)/350.f,0.f,1.f);
 // The hard visibility limit must fade rather than abruptly cut off a slow track.
 float exit=std::clamp(float(16000-age)/450.f,0.f,1.f);
 if(ready>=start&&now>=ready){
  const auto hold=uint64_t(std::clamp(duration,1000,6000)),elapsed=now-ready;
  if(elapsed>=hold)return 0.f;
  exit=std::min(exit,std::clamp(float(hold-elapsed)/450.f,0.f,1.f));
 }
 const float a=std::min(enter,exit);return a*a*(3.f-2.f*a);
}
// Keep the full card (including title and artist) inside the viewport
// even on narrow aspect ratios or at maximum cover size.
struct CardLayout{float side,y,titleY,artistY;};
inline CardLayout cardLayout(float w,float h,int cover,float zoom,float envelope){
 if(!std::isfinite(w)||!std::isfinite(h)||w<=0||h<=0)return {};
 const float side=std::min({w*.34f*std::clamp(cover,50,150)*.01f,h*.38f*std::clamp(cover,50,150)*.01f,h*.54f})*std::clamp(std::isfinite(zoom)?zoom:1.f,.8f,1.f);
 const float y=h*.43f-side*.5f+(1.f-std::clamp(std::isfinite(envelope)?envelope:0.f,0.f,1.f))*h*.018f;
 return {side,y,y+side+h*.075f,y+side+h*.125f};
}
// A bounded camera dolly, not a native FOV/projection write.
inline float dollyTarget(const Cue& c,int dynamics){
 const float energy=std::isfinite(c.energy)?std::clamp(c.energy,0.f,1.f):0.f;
 const float strength=std::clamp(dynamics,0,100)*.01f;
 const float target=c.timed&&!c.vocal?1.08f:density(c)>3.5f?.98f:1.f-.09f*energy;
 return 1.f+(target-1.f)*strength;
}
inline float durationFactor(const Cue& c,int dynamics){
 const float amount=std::clamp(dynamics,0,100)*.01f;
 const float target=density(c)>3.5f?1.35f:c.timed&&!c.vocal?1.15f:c.energy>.65f?.88f:1.08f;
 return 1.f+(target-1.f)*amount;
}
inline bool holdForPhrase(const Cue& c,uint64_t overdue){
 return c.timed&&c.vocal&&c.end>c.elapsed&&c.end-c.elapsed<=2200&&overdue<2200;
}
// Extend only before the fade begins, never shorten a validated path.
inline uint64_t phraseExtension(const Cue& c,uint64_t remaining,uint64_t budget){
 const int boundary=c.phraseEnd>c.elapsed?(c.end>c.elapsed?std::min(c.phraseEnd,c.end):c.phraseEnd):c.end;
 if(!c.timed||!c.vocal||!budget||remaining>2200||boundary<=c.elapsed)return 0;
 const uint64_t until=uint64_t(int64_t(boundary)-c.elapsed);
 if(until<=remaining||until>remaining+2200)return 0;
 return std::min(budget,until-remaining);
}
inline int placement(int mode,int family,int chance,int part,float density,bool instrumental,uint32_t cue=0){
 if(mode>0)return std::clamp(mode,1,4);
 if(density>3.5f)return 1;
 if(instrumental)return 3;
 const uint32_t seed=(uint32_t(part+17)*2654435761u+uint32_t(family+1)*2246822519u)^(cue*3266489917u);
 if(int(seed%100)>=std::clamp(chance,0,100))return 1;
 return family==2?3:family==1?4:2;
}
inline float visibleWeight(float z,float x,float y,float lens,float halfWidth=0.f,float halfHeight=0.f){
 if(!std::isfinite(z)||!std::isfinite(x)||!std::isfinite(y)||z<.65f)return 0;
 const float edge=std::max((std::abs(x)+std::max(0.f,halfWidth))/(z*.9f*std::max(.5f,lens)),(std::abs(y)+std::max(0.f,halfHeight))/(z*.48f*std::max(.5f,lens)));
 const float u=std::clamp((1.f-edge)/.30f,0.f,1.f);
 return u*u*(3.f-2.f*u);
}
// Bounded player-first target: offset cannot exceed 0.38 blocks or pull aim
// toward a distant/stale lyric. Position paths remain independently guarded.
struct AimOffset{float x=0,y=0,z=0;};
inline AimOffset targetOffset(float x,float y,float z,float visibility,int priority){
 const float d=std::sqrt(x*x+y*y+z*z);
 if(!std::isfinite(d)||d<.001f||d>3.5f||!std::isfinite(visibility))return {};
 const float gain=std::clamp(visibility,0.f,1.f)*std::clamp(priority,0,100)*.01f;
 const float k=std::min(.20f,.38f/d)*gain;
 return {x*k,y*k,z*k};
}
inline float smooth(float old,float target,float ms,int strength){
 const float tau=90.f+std::clamp(strength,0,100)*3.f;
 return old+(target-old)*(1.f-std::exp(-std::clamp(ms,0.f,100.f)/tau));
}
}
