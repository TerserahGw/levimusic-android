#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lyra_studio {
constexpr uint64_t enterMs=850, exitMs=550;
constexpr float tau=6.283185307f;
constexpr float focusHeight=.92f, cameraLift=.48f, lookDrop=.28f;
inline float ease(float v){v=std::clamp(v,0.f,1.f);return v*v*(3.f-2.f*v);}
inline float entry(uint64_t age){return ease(float(age)/float(enterMs));}
inline float exit(uint64_t age){return 1.f-ease(float(age)/float(exitMs));}
// Reversing during a transition must preserve the current camera weight.
struct Blend {
 float value=0,from=0;uint64_t at=0;bool target=false;
 void reset(uint64_t now){value=from=0;at=now;target=true;}
 float update(uint64_t now,bool wanted){
  const float t=ease(float(now>=at?now-at:0)/float(target?enterMs:exitMs));
  value=from+((target?1.f:0.f)-from)*t;
  if(target!=wanted){from=value;at=now;target=wanted;}
  return value;
 }
};
struct Orbit {
 float angle=0,velocity=0,pending=0,radius=4.1f; uint64_t at=0;
 void reset(float initial,uint64_t now){angle=initial;at=now;velocity=pending=0;radius=4.1f;}
 void nudge(int degrees){pending=std::clamp(pending+float(degrees)*tau/360.f,-tau/3.f,tau/3.f);}
 float update(uint64_t now,bool moving,int zoom=0){
  float dt=now>=at?std::min(0.1f,float(now-at)*.001f):0.f;at=now;
  const float k=1.f-std::exp(-dt*5.f);
  velocity+=((moving?tau/36.f:0.f)-velocity)*k;
  const float step=pending*(1.f-std::exp(-dt*3.f));
  pending-=step;angle=std::remainder(angle+dt*velocity+step,tau);
  radius+=(4.1f+float(std::clamp(zoom,-1,1))*.65f-radius)*k;
  return angle;
 }
};
struct Frame{float dx,dy,dz,aimX,aimY,aimZ;};
// Nominal FOV framing; verified device projection is still required.
inline Frame frame(float angle,float aspect=1.78f,float radius=4.1f){
 float x=std::sin(angle),z=std::cos(angle);
 radius=std::clamp(radius,3.45f,4.75f);
 float offset=std::clamp(radius*.70f*std::clamp(aspect,.55f,3.f)*.43f,0.55f,3.2f);
 // Keep the lens around chest height. The earlier high orbit placed the feet
 // below the usable preview area on wide Android screens.
 return {x*radius,cameraLift,z*radius,-x*radius-z*offset,-.04f,-z*radius+x*offset};
}
}
