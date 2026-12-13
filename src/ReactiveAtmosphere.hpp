#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "CinematicSmart.hpp"
namespace lyra_atmosphere {
inline float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
struct Look {
 float aurora=1.f,nebula=1.f,celestial=1.f,particles=1.f,ground=1.f,flow=1.f,palette=0.f;
};
inline Look target(const lyra_cine_smart::Cue& c,int strength,bool enabled){
 if(!enabled)return {};
 using P=lyra_cine_smart::Phase;
 Look l;
 switch(lyra_cine_smart::phase(c)){
 case P::Intro:case P::Quiet:l={.83f,.95f,.85f,.72f,.78f,.74f,.16f};break;
 case P::Dense:case P::Vocal:l={.90f,.88f,.82f,.75f,.92f,.88f,.10f};break;
 case P::Build:l={1.12f,1.08f,1.15f,1.12f,1.16f,1.25f,.38f};break;
 case P::Climax:l={1.28f,1.18f,1.24f,1.24f,1.28f,1.38f,.55f};break;
 case P::Instrumental:l={1.15f,1.18f,1.15f,1.08f,1.12f,1.10f,.32f};break;
 case P::Outro:l={.78f,.88f,.78f,.75f,.72f,.72f,.12f};break;
 default:break;
 }
 const float gain=std::clamp(strength,0,100)*.01f;
 return {1+(l.aurora-1)*gain,1+(l.nebula-1)*gain,1+(l.celestial-1)*gain,1+(l.particles-1)*gain,1+(l.ground-1)*gain,1+(l.flow-1)*gain,l.palette*gain};
}
struct Director {
 Look value{};int position=-1;bool ready=false;
 Look update(const lyra_cine_smart::Cue& c,int strength,bool enabled,float dt,bool reset){
  const auto t=target(c,strength,enabled);
  if(reset||!ready||int64_t(c.elapsed)-position>2200||int64_t(position)-c.elapsed>300){value=t;ready=true;}
  else {
   const float a=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f)/.75f);
   auto f=[&](float& x,float y){x+=(y-x)*a;};
   f(value.aurora,t.aurora);f(value.nebula,t.nebula);f(value.celestial,t.celestial);f(value.particles,t.particles);f(value.ground,t.ground);f(value.flow,t.flow);f(value.palette,t.palette);
  }
  position=c.elapsed;return value;
 }
};
struct Wave {float x=0,y=0,z=0,age=2.f,energy=0;};
struct Waves {
 std::array<Wave,3> waves{};uint64_t serial=0;float cooldown=0;bool ready=false;unsigned cursor=0;
 void update(uint64_t nextSerial,bool fresh,float onset,float x,float y,float z,float dt,bool reset){
  if(reset||!fresh){*this={};return;}
  dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
  cooldown=std::max(0.f,cooldown-dt);
  for(auto& w:waves)w.age=std::min(2.f,w.age+dt);
  if(!ready||nextSerial<serial){serial=nextSerial;ready=true;return;}
  if(nextSerial==serial)return;
  serial=nextSerial;
  if(!cooldown&&unit(onset)>.18f&&std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z)){
   waves[cursor]={x,y,z,0.f,unit(onset)};cursor=(cursor+1)%waves.size();cooldown=.25f;
  }
 }
 static float opacity(const Wave& w){const float p=unit(w.age/1.3f);return w.age>=1.3f?0.f:unit(w.age/.12f)*(1.f-p)*(1.f-p)*w.energy;}
 static float radius(const Wave& w,float maxRadius){return std::max(.1f,maxRadius)*(.08f+.92f*unit(w.age/1.3f));}
};
inline int waveSegments(int tier){return std::array<int,4>{12,20,32,48}[std::clamp(tier,0,3)];}
inline size_t waveReserve(int tier,bool enabled){return enabled?size_t(3*waveSegments(tier)):0;}
}
