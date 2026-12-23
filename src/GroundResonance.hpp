#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
namespace lyra_ground {
constexpr int first=16,last=19;
constexpr float tau=6.28318530718f;
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
inline bool modern(int style){return style>=first&&style<=last;}
struct Plan {int segments=0,layers=0;bool glow=false;};
// Each layer uses at most 2 quads per segment. Fit complete layers,
// not partially rendered rings, within the shared native batch.
inline Plan plan(int tier,int desired,int available,int requested,bool glow,int style=16){
 tier=std::clamp(tier,0,3);requested=std::clamp(requested,1,4);
 const int layers=std::min(requested,tier+1);
 const int maxSeg=std::min(desired,std::array<int,4>{16,24,36,48}[tier]);
 const int alignment=style==18?6:4;
 const int minimum=style==18?12:8;
 for(int l=layers;l>=1;--l){
  // Preserve silhouette resolution before allocating decorative glow.
  const int core=std::min(maxSeg,available/l)/alignment*alignment;
  if(core<minimum)continue;
  const bool g=glow&&tier>=1&&available>=l*core*2;
  return {core,l,g};
 }
 return {};
}
inline int cost(Plan p){return p.segments*p.layers*(p.glow?2:1);}
struct Ripple {float age=2,energy=0;};
struct Pulses {
 std::array<Ripple,4> values{};float cooldown=0;unsigned cursor=0;
 bool high=false,ready=false;uint64_t serial=0;
 void update(float onset,float strength,uint64_t nextSerial,float dt,bool reset,bool fresh=true){
  if(reset){*this={};return;}
  dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);cooldown=std::max(0.f,cooldown-dt);
  for(auto& w:values)w.age=std::min(2.f,w.age+dt);
  if(!fresh||strength<=0){high=false;ready=false;return;}
  if(ready&&nextSerial==serial)return;
  if(ready&&nextSerial<serial){*this={};}
  ready=true;serial=nextSerial;
  const bool now=unit(onset)>.23f;
  if(now&&!high&&cooldown<=0){values[cursor]={0.f,unit(onset)*unit(strength)};cursor=(cursor+1)%values.size();cooldown=.19f;}
  if(unit(onset)<.14f)high=false;else if(now)high=true;
 }
 static float fade(Ripple w){const float p=unit(w.age/1.35f);return unit(w.age/.075f)*(1-p)*(1-p)*w.energy;}
 static float radius(Ripple w){return .12f+.88f*unit(w.age/1.35f);}
 int active()const{int n=0;for(auto w:values)if(w.energy>0&&w.age<1.35f)++n;return n;}
};
template<class V> struct Anchor {
 V value{};bool ready=false,anchored=false;float alpha=1;
 V update(V player,float radius,bool stay,float dt,bool reset){
  if(reset||!ready||anchored!=stay){value=player;ready=true;anchored=stay;alpha=1;}
  if(!stay){value=player;alpha=1;return value;}
  dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
  const float distance=std::hypot(player.x-value.x,player.z-value.z);
  const float vertical=std::abs(player.y-value.y);
  const float edge=std::max(2.f,radius);
  const float progress=unit(std::max(distance/edge,vertical/4.f));
  const float target=1.f-progress*progress*progress*(progress*(progress*6.f-15.f)+10.f); // smootherstep distance fade
  alpha+=std::clamp(target-alpha,-dt*3.f,dt*2.f);
  if(target<.015f&&alpha<.025f){value=player;alpha=0.f;}
  return value;
 }
};
inline float spectrumPosition(int j,int segments){
 const int n=std::max(1,segments);const float p=float((j%n+n)%n)/n;
 return 1.f-std::abs(2.f*p-1.f);
}
inline float hexRadius(float angle,float radius){
 constexpr float sector=tau/6.f;
 return radius*.8660254f/std::max(.8660254f,std::cos(std::remainder(angle,sector)));
}
// Beta9 Harmonic Waves pattern: two counter-rotating harmonics form
// standing-wave nodes (0..1) that modulate height/alpha per segment.
inline float interference(float angle,float clock,float layer){
 const float a=.5f+.5f*std::sin(angle*5.f-clock*1.3f+layer*2.1f);
 const float b=.5f+.5f*std::sin(angle*8.f+clock*.9f-layer*1.4f);
 return a*b;
}
inline float wave(float angle,float clock,float band,float mid,float layer){
 return std::max(.025f,.25f+.24f*std::sin(angle*3.f-clock*1.7f+layer)+.10f*std::sin(angle*7.f+clock*.8f)+.48f*unit(band)+.16f*unit(mid));
}
}
