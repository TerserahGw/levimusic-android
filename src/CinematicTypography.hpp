#pragma once
#include "CinematicSmart.hpp"
namespace lyra_cine_type {
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
struct Direction {
 float energy=0.f,accent=0.f,density=0.f,instrument=0.f,anticipation=0.f;
};
inline Direction target(const lyra_cine_smart::Cue& c){
 const float e=c.audioValid?unit(c.energy):0.f;
 const float d=c.timed&&c.vocal?unit(lyra_cine_smart::density(c)/5.f):0.f;
 const auto gap=int64_t(c.next)-c.elapsed;
 const float anticipation=c.timed&&!c.vocal&&gap>0&&gap<=1800?1.f-float(gap)/1800.f:0.f;
 return {e,c.audioValid?unit(c.onset):0.f,d,c.timed&&!c.vocal?1.f:0.f,anticipation};
}
struct Director {
 Direction value{};
 int position=-1;bool ready=false;
 Direction update(const lyra_cine_smart::Cue& c,float dt,bool reset){
  const auto wanted=target(c);
  if(reset||!ready||int64_t(c.elapsed)-position>2500||int64_t(position)-c.elapsed>250){value=wanted;ready=true;}
  else {
   const float a=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,100.f)/220.f);
   const float b=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,100.f)/100.f);
   value.energy+=(wanted.energy-value.energy)*a;value.accent+=(wanted.accent-value.accent)*b;
   value.density+=(wanted.density-value.density)*a;value.instrument+=(wanted.instrument-value.instrument)*a;
   value.anticipation+=(wanted.anticipation-value.anticipation)*a;
  }
  position=c.elapsed;return value;
 }
};
inline float expression(const Direction& d,int strength,int pressure){
 return std::clamp(strength,0,100)*.01f*(pressure>=2?0.f:pressure==1?.55f:1.f)*(1.f-.78f*unit(d.density));
}
inline float wordDepth(const Direction& d,float emphasis,int word,int strength,int pressure){
 const float spread=expression(d,strength,pressure);
 return spread*(.015f+.035f*unit(d.energy))*(float(std::clamp(word,0,3))-1.5f)-spread*.065f*unit(emphasis);
}
struct WordPose {float scale=1.f,cosine=1.f,sine=0.f,depth=0.f;};
inline WordPose wordPose(const Direction& d,float emphasis,int word,int strength,int pressure){
 const float gain=expression(d,strength,pressure),active=unit(emphasis);
 const float angle=gain*(float(std::clamp(word,0,3))-1.5f)*.045f*(1.f-.65f*active);
 return {1.f+gain*active*(.05f+.07f*unit(d.accent)),std::cos(angle),std::sin(angle),wordDepth(d,active,word,strength,pressure)};
}
// Padded footprint accounts for the largest bounded per-word scale and tilt.
// Reduce world attachment before it approaches the camera; preserve the screen fallback.
inline float anchorWeight(float blend,float visibility,float depth,bool protection){
 if(!std::isfinite(depth)||depth<.65f)return 0.f;
 const float near=protection?unit((depth-1.2f)/1.4f):1.f;
 return std::min(unit(blend),unit(visibility*2.f))*near;
}
// Recovery hysteresis: don't reattach to an unstable edge every frame.
// Immediate fallback remains mandatory for blocked or out-of-view anchors.
struct AnchorGate {
 bool attached=false;float stableMs=0.f;
 float update(float visibility,float depth,bool blocked,bool wanted,float dt){
  const float v=unit(visibility),step=std::clamp(std::isfinite(dt)?dt:0.f,0.f,100.f);
  if(blocked||!wanted||!std::isfinite(depth)||depth<1.2f||v<.18f){attached=false;stableMs=0.f;return 0.f;}
  if(!attached){
   if(v>=.72f&&depth>=2.6f)stableMs=std::min(320.f,stableMs+step);else stableMs=0.f;
   if(stableMs>=240.f)attached=true;
  }
  return attached?v:0.f;
 }
};
inline float smoothLane(float previous,float next,float dt,bool reset){
 next=std::clamp(std::isfinite(next)?next:.32f,0.f,.45f);
 if(reset||!std::isfinite(previous))return next;
 return previous+(next-previous)*(1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,100.f)/260.f));
}
inline float instrumentHandoff(const Direction& d){
 const float t=unit(d.anticipation);
 return 1.f-.35f*t*t*(3.f-2.f*t);
}
inline float fitScale(float scale,float width,float height,float depth,float lens){
 if(!std::isfinite(scale)||scale<=0.f)return 0.f;
 if(!std::isfinite(depth)||depth<=.65f)return scale;
 const float extent=std::max(.01f,std::isfinite(lens)?lens:1.f);
 const float cap=std::min(depth*.62f*extent/std::max(1.f,std::isfinite(width)?width:1.f),depth*.15f*extent/std::max(1.f,std::isfinite(height)?height:1.f));
 return std::min(scale,cap);
}
inline float rowSpacing(const Direction& d,int strength,int pressure){
 return .24f+.025f*expression(d,strength,pressure)*unit(d.energy);
}
inline float instrumentGain(const Direction& d){
 return 1.f+.18f*unit(d.instrument)*(1.f-unit(d.anticipation))*unit(d.energy);
}
inline float ambientGain(const Direction& d,float visible){
 return std::clamp(1.f-.30f*unit(visible)+.12f*unit(d.instrument)*(1.f-unit(d.anticipation))*unit(d.energy),.70f,1.12f);
}
// Lyric fly-by is a bounded modulation of an already validated path, never
// a new free-camera position. Fade the envelope at shot boundaries.
inline float flybyTarget(const lyra_cine_smart::Cue& c,float progress,float visibility,float distance,int strength,int pressure){
 if(!c.timed||!c.vocal||!std::isfinite(distance)||distance<.5f||distance>3.5f||pressure>=2)return 0.f;
 const float t=unit(progress);
 const float envelope=unit(std::min(t,1.f-t)/.22f);
 const float density=unit(lyra_cine_smart::density(c)/4.f);
 return envelope*envelope*(3.f-2.f*envelope)*unit(visibility)*(1.f-.85f*density)*std::clamp(strength,0,100)*.01f*(pressure==1?.5f:1.f);
}
inline int rasterTier(int quality,int pressure,bool cinematic){
 if(!cinematic||pressure>=2||quality==1)return 0;
 return pressure==0&&quality>=3?2:1;
}
// Upgrade on cue boundaries only; promptly degrade under sustained pressure.
struct RasterQualityLatch {
 int tier=0,cue=-1;bool initialized=false;
 int update(int wanted,int nextCue,bool reset){
  wanted=std::clamp(wanted,0,3); // 3 = Beta12 Ultra raster tier
  if(reset||!initialized||nextCue!=cue||wanted<tier){tier=wanted;initialized=true;}
  cue=nextCue;return tier;
 }
};
struct PhraseMotion{float scale=1.f,offset=0.f,tilt=0.f;};
inline PhraseMotion phraseMotion(const Direction& d,int family,int part,float age,float exit,int strength,int pressure){
 const float g=expression(d,strength,pressure);
 const float enter=unit(age/420.f),out=unit(exit);
 const float fade=(1.f-enter)*(1.f-enter),end=out*out;
 const float sign=(part&1)?1.f:-1.f;
 const float direction=family==2?sign:family==3?-sign:sign*.5f;
 return {1.f-g*.13f*fade+g*.045f*unit(d.accent)*(1.f-fade)*(1.f-end)-g*.12f*end,
         direction*g*(.07f*fade-.035f*end),direction*g*.025f*(fade+end)};
}
struct Passage{float x=0.f,z=0.f;};
// Tangential steering toward a lyric corridor before native path bounds.
inline Passage passage(float x,float z,float targetX,float targetZ,float gain){
 const float radius=std::hypot(x,z),distance=std::hypot(targetX,targetZ);
 if(!std::isfinite(radius)||!std::isfinite(distance)||radius<.5f||distance<.5f||distance>3.5f)return {};
 const float tx=-z/radius,tz=x/radius;
 const float lateral=std::clamp((targetX*tx+targetZ*tz)*.16f,-.38f,.38f)*unit(gain);
 return {tx*lateral,tz*lateral};
}
struct CorridorMotion {
 Passage value{};
 Passage update(Passage target,float dt,bool reset){
  if(reset){value={};return value;}
  const float a=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,100.f)/240.f);
  value.x+=(target.x-value.x)*a;value.z+=(target.z-value.z)*a;
  return value;
 }
};
// Instrumental camera breath: no new offsets, only a modest, smooth dolly
// within the native camera's existing safety envelope.
inline float instrumentalDolly(const Direction& d,int strength,int pressure){
 return 1.f+.05f*unit(d.instrument)*(1.f-unit(d.anticipation))*(.35f+.65f*unit(d.energy))*std::clamp(strength,0,100)*.01f*(pressure>=2?0.f:pressure==1?.5f:1.f);
}
inline float instrumentWidth(const Direction& d){return 1.f+.12f*unit(d.energy)*unit(d.instrument)*(1.f-unit(d.anticipation));}
inline int rowSlot(int part){return (part%3+3)%3;}
inline float barScale(const Direction& d,bool hasText,float textLoad=0.f){
 return hasText?1.f+.12f*unit(d.density)+.18f*unit(textLoad):1.f-.12f*unit(d.instrument);
}
}
