#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
namespace lyra_living {
constexpr float tau=6.28318530718f;
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
inline float smooth(float x){x=unit(x);return x*x*(3.f-2.f*x);}
inline float phase(float t,float rate){return float(std::remainder(double(t)*rate,double(tau)));}
inline bool living(int style){return style==2||style==3||style==6||style==9;}
inline int species(int style,unsigned mask,unsigned slot){
 if(style==10){constexpr int garden[]{2,3,6,3,2,6,9,3};return garden[slot%8];}
 if(style==7)mask=23U; // original Aurelis distribution
 else if(style!=8)return style;
 constexpr int ids[]{1,2,3,4,6,9};
 unsigned count=0;for(unsigned i=0;i<6;++i)if(mask&(1U<<i))++count;
 if(!count)return 0;
 unsigned n=slot%count;
 for(unsigned i=0;i<6;++i)if(mask&(1U<<i)){if(n==0)return ids[i];--n;}
 return 0;
}
struct Profile {float petals=1,fireflies=1,dust=1,spirit=1,wind=1,vertical=1,local=1;};
inline Profile target(int kind,bool water,bool enabled){
 if(!enabled)return {};
 if(water||kind==5)return {.22f,.40f,1.12f,.85f,.26f,.30f,.78f};
 switch(kind){
 case 2:return {.75f,1.08f,.95f,1.05f,.65f,.7f,.9f}; // covered
 case 3:return {.30f,.65f,1.f,1.10f,.25f,.55f,.65f}; // room
 case 4:return {.18f,.75f,1.15f,1.20f,.25f,.55f,.82f}; // cave
 default:return {}; // unknown must never invent a biome or enclosure
 }
}
inline Profile blend(Profile a,Profile b,float dt,bool reset){
 const float k=reset?1.f:1.f-std::exp(-std::clamp(dt,0.f,.2f)/.75f);
 auto mix=[&](float x,float y){return x+(y-x)*k;};
 return {mix(a.petals,b.petals),mix(a.fireflies,b.fireflies),mix(a.dust,b.dust),mix(a.spirit,b.spirit),mix(a.wind,b.wind),mix(a.vertical,b.vertical),mix(a.local,b.local)};
}
inline float gain(Profile p,int s){return s==2?p.petals:s==3?p.fireflies:s==6?p.dust:s==9?p.spirit:1.f;}
struct Motion {float x,y,z;};
struct EnvironmentLatch {
 int active=0,pending=0;float unknown=0.f,dwell=0.f;
 int update(int kind,bool water,bool enabled,float dt,bool reset){
  dt=std::clamp(dt,0.f,.2f);kind=water?5:std::clamp(kind,0,5);
  if(!enabled||reset){active=pending=enabled?kind:0;unknown=dwell=0.f;return active;}
  if(!kind){unknown+=dt;if(unknown<.7f)return active;}
  else unknown=0.f;
  if(kind==5){active=pending=5;dwell=0.f;return active;}
  if(kind!=pending){pending=kind;dwell=0.f;}
  dwell+=dt;if(dwell>=.24f)active=pending;
  return active;
 }
};
// Keep the spawn in the softly visible field and bias it ahead of travel,
// including vertical flight; never translate already-visible particles.
inline Motion spawnOffset(Motion offset,Motion velocity,float radius,float height,bool lead){
 radius=std::max(.1f,radius);height=std::max(.1f,height);
 if(lead){
  const float planar=std::hypot(velocity.x,velocity.z);
  const float factor=planar>.001f?std::min(.19f,radius*.42f/planar):0.f;
  offset.x+=velocity.x*factor;offset.z+=velocity.z*factor;
  offset.y+=std::clamp(velocity.y*.14f,-height*.35f,height*.35f);
 }
 const float d=std::hypot(offset.x,offset.z),edge=radius*.88f;
 if(d>edge){offset.x*=edge/d;offset.z*=edge/d;}
 offset.y=std::clamp(offset.y,-height*.84f,height*.84f);
 return offset;
}
inline Motion clusterOffset(float a,float r,float h){
 const float angle=tau*unit(a),distance=.35f+1.45f*unit(r);
 return {std::cos(angle)*distance,(unit(h)-.5f)*1.3f,std::sin(angle)*distance};
}
inline float travelFade(Motion relative,Motion velocity,float radius,float height,float stable){
 const float speed=std::hypot(std::hypot(velocity.x,velocity.z),velocity.y);
 const float mix=smooth((speed-4.f)/12.f)*unit(stable);
 const float look=.12f*mix;
 const float d=std::hypot(relative.x-velocity.x*look,relative.z-velocity.z*look);
 const float y=std::abs(relative.y-velocity.y*look);
 const float fade=smooth((radius-d)/std::max(1.f,radius*.18f))*smooth((height-y)/std::max(.5f,height*.19f));
 return 1.f+mix*(fade-1.f);
}
inline float detailGain(std::size_t available,std::size_t demand){
 return demand?std::sqrt(std::min(1.f,float(available)/float(demand))):0.f;
}
inline Motion wind(float time,float music,float strength,Profile p){
 const float a=phase(time,.094f)+.6f*std::sin(phase(time,.071f));
 const float force=std::clamp(strength,0.f,1.f)*p.wind*(.13f+.13f*std::sin(phase(time,.32f))+.20f*unit(music));
 return {force*std::cos(a),0.f,force*std::sin(a)};
}
// Beta9 per-type character, same speed envelope as before:
// petals flutter and glide (fall slows while tilted), fireflies
// dart-and-hover, dust settles with a slow two-frequency wander,
// spirit lights orbit with a breathing radius that swells on energy.
inline float dartFactor(float q){const float s=.5f+.5f*std::sin(q);return .30f+1.15f*s*s*s;}
inline Motion motion(int s,float time,float seed,float variation,Motion w,Profile p,float energy){
 const float v=.68f+.64f*unit(variation),q=phase(time,s==3?.63f:s==9?.24f:.34f)+seed;
 const float pulse=1.f+.22f*unit(energy);
 if(s==2){const float tilt=.5f+.5f*std::cos(q);
  return {(w.x+.14f*std::sin(q)+.05f*std::sin(q*2.3f+seed))*v,
          -(.13f+.13f*unit(variation))*(.55f+.65f*tilt)*p.vertical,
          w.z+.17f*std::cos(q)+.05f*std::cos(q*1.7f+seed)};}
 if(s==3){const float dart=dartFactor(q);
  return {w.x*.4f+.15f*v*dart*std::cos(q),.105f*p.vertical*(1.15f-.45f*dart)*std::sin(q+seed),w.z*.4f+.13f*v*dart*std::sin(q)};}
 if(s==6)return {w.x*.65f+.045f*std::cos(q)+.025f*std::cos(q*2.9f+seed),
                 (-.012f+.035f*std::sin(q+seed))*p.vertical,
                 w.z*.65f+.045f*std::sin(q)+.025f*std::sin(q*2.3f+seed)};
 const float orbit=.15f*v*pulse*(.82f+.30f*std::sin(q*.5f+seed));
 return {w.x*.25f+orbit*std::cos(q),.12f*p.vertical*std::sin(q+seed),w.z*.25f+orbit*std::sin(q)};
}
inline float pulse(int s,float t,float seed,float energy,float treble){
 const float a=.5f+.5f*std::sin(phase(t,s==3?1.25f:s==9?.82f:2.1f)+seed);
 if(s==3){ // double-blink: main flash plus a fainter echo half a cycle later
  const float echo=.5f+.5f*std::sin(phase(t,2.5f)+seed+2.4f);
  return std::min(1.f,.24f+.50f*smooth(a)+.18f*smooth(echo)*smooth(echo)+.14f*unit(energy));}
 if(s==9)return .50f+.33f*smooth(a)+.17f*unit(energy);
 if(s==6)return .35f+.45f*smooth(a)+.20f*unit(treble);
 return .78f+.15f*a+.07f*unit(energy);
}
inline float size(int s,float variation,float bass){return (.75f+.5f*unit(variation))*(s==9?2.4f:s==6?.60f:s==3?.82f:1.25f)*(1.f+.17f*unit(bass));}
// Optional geometry must never consume the remaining minimum particle allowance.
inline bool extras(std::size_t count,std::size_t limit,std::size_t remaining,std::size_t needed){
 return count<=limit&&needed<=limit-count&&limit-count-needed>=std::min(remaining,limit/4);
}
}
