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
inline float rowSpacing(const Direction& d,int strength,int pressure){
 return .24f+.025f*expression(d,strength,pressure)*unit(d.energy);
}
inline float instrumentGain(const Direction& d){
 return 1.f+.18f*unit(d.instrument)*(1.f-unit(d.anticipation))*unit(d.energy);
}
inline float ambientGain(const Direction& d,float visible){
 return std::clamp(1.f-.30f*unit(visible)+.12f*unit(d.instrument)*(1.f-unit(d.anticipation))*unit(d.energy),.70f,1.12f);
}
inline float barScale(const Direction& d,bool hasText){
 return hasText?1.f+.12f*unit(d.density):1.f-.12f*unit(d.instrument);
}
}
