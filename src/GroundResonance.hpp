#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
namespace lyra_ground {
constexpr int first=16,last=19;
constexpr float tau=6.28318530718f;
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
inline bool modern(int style){return style>=first&&style<=last;}
struct Plan {int segments=0,layers=0;bool glow=false;};
// Each layer uses at most 2 quads per segment. Fit complete layers,
// not partially rendered rings, within the shared native batch.
inline Plan plan(int tier,int desired,int available,int requested,bool glow){
 tier=std::clamp(tier,0,3);requested=std::clamp(requested,1,4);
 const int layers=std::min(requested,tier+1);
 const int maxSeg=std::min(desired,std::array<int,4>{16,24,36,48}[tier]);
 for(int l=layers;l>=1;--l){
  const bool g=glow&&tier>=1&&available>=l*16*2;
  const int n=std::min(maxSeg,available/(l*(g?2:1)));
  if(n>=8)return {n,l,g};
 }
 return {};
}
struct Ripple {float age=2,energy=0;};
struct Pulses {
 std::array<Ripple,4> values{};float cooldown=0;unsigned cursor=0;
 bool high=false;
 void update(float onset,float dt,bool reset){
  if(reset){*this={};return;}
  dt=std::clamp(dt,0.f,.2f);cooldown=std::max(0.f,cooldown-dt);
  for(auto& w:values)w.age=std::min(2.f,w.age+dt);
  const bool now=unit(onset)>.23f;
  if(now&&!high&&cooldown<=0){values[cursor]={0.f,unit(onset)};cursor=(cursor+1)%values.size();cooldown=.19f;}
  if(unit(onset)<.14f)high=false;else if(now)high=true;
 }
 static float fade(Ripple w){const float p=unit(w.age/1.35f);return unit(w.age/.075f)*(1-p)*(1-p)*w.energy;}
 static float radius(Ripple w){return .12f+.88f*unit(w.age/1.35f);}
};
template<class V> struct Anchor {
 V value{};bool ready=false,anchored=false;float alpha=1;
 V update(V player,float radius,bool stay,float dt,bool reset){
  if(reset||!ready||anchored!=stay){value=player;ready=true;anchored=stay;alpha=1;}
  if(!stay){value=player;alpha=1;return value;}
  const float distance=std::hypot(player.x-value.x,player.z-value.z);
  const float vertical=std::abs(player.y-value.y);
  const float edge=std::max(2.f,radius);
  const float target=unit(1.f-std::max(distance/edge,vertical/4.f));
  alpha+=std::clamp(target-alpha,-dt*3.f,dt*2.f);
  if(target<.015f&&alpha<.025f){value=player;alpha=0.f;}
  return value;
 }
};
inline float wave(float angle,float clock,float band,float mid,float layer){
 return .25f+.24f*std::sin(angle*3.f-clock*1.7f+layer)+.10f*std::sin(angle*7.f+clock*.8f)+.48f*unit(band)+.16f*unit(mid);
}
}
