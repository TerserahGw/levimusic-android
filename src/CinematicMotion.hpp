#pragma once
#include "CinematicScenes.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lyra_cine {
inline float wrapAngle(float x){return std::remainder(x,2.f*pi);}
inline float mixFloat(float a,float b,float t){return a+(b-a)*t;}
struct PolarShot {
 float radius=4.f,angle=0.f,height=1.f,framing=0.f,aimY=0.f,roll=0.f;
};
inline PolarShot polar(Shot s){
 return {std::clamp(std::hypot(s.x,s.z),1.65f,5.f),std::atan2(s.x,s.z),std::clamp(s.y,-.35f,3.15f),s.framing,s.aimY,s.roll};
}
inline Shot cartesian(PolarShot p){
 return {p.radius*std::sin(p.angle),p.height,p.radius*std::cos(p.angle),p.framing,p.aimY,p.roll};
}
inline PolarShot interpolate(PolarShot a,PolarShot b,float t){
 return {mixFloat(a.radius,b.radius,t),a.angle+wrapAngle(b.angle-a.angle)*t,mixFloat(a.height,b.height,t),mixFloat(a.framing,b.framing,t),mixFloat(a.aimY,b.aimY,t),mixFloat(a.roll,b.roll,t)};
}
inline float motionResponse(float dt,float tau){return -std::expm1(-std::clamp(dt,0.f,.1f)/std::max(.001f,tau));}
inline uint64_t shotDuration( int requestedSeconds,int speedPercent, float travelRadians, float meanRadius){
 // Limit the peak speed of the quintic timing curve; 1.875 is its peak derivative.
 const float base=float(std::clamp(requestedSeconds,8,60))*100.f/float(std::clamp(speedPercent,50,200));
 const float angular=std::abs(travelRadians)*1.875f/1.25f;
 const float linear=std::abs(travelRadians)*std::max(2.f,meanRadius)*1.875f/5.4f;
 return uint64_t(std::clamp(std::max({base,angular,linear}),7.5f,120.f)*1000.f);
}
// Rate-limit velocity changes in the procedural engine. Position remains
// within the original audited envelope even when a shot is interrupted.
inline float accelerate(float wanted,float& velocity,float dt,float maxSpeed,float maxAccel,float remaining){
 if(dt<=0.f)return 0.f;
 const float braking=std::sqrt(2.f*maxAccel*std::abs(remaining));
 const float limit=std::min(maxSpeed,braking);
 const float target=std::clamp(wanted/dt,-limit,limit);
 velocity=std::clamp(velocity+std::clamp(target-velocity,-maxAccel*dt,maxAccel*dt),-maxSpeed,maxSpeed);
 return velocity*dt;
}
struct Motion {
 PolarShot current{},start{},target{};
 PolarShot velocity{0,0,0,0,0,0};
 uint64_t stampUs=0,transitionUs=0;
 float transitionSeconds=1.8f;
 int serial=-1;
 bool ready=false;
 void reset(){*this=Motion{};}
 Shot update(Shot wanted,int sceneSerial,uint64_t nowUs,int smooth,int transitionMs,bool continuous=false){
  PolarShot goal=polar(wanted);
  const bool stale=ready&&(nowUs<stampUs||nowUs-stampUs>350000);
  if(!ready||stale){velocity={0,0,0,0,0,0};current=start=target=goal;stampUs=transitionUs=nowUs;serial=sceneSerial;ready=true;return cartesian(current);}
  const float dt=float(nowUs-stampUs)*.000001f;
  if(serial!=sceneSerial){
   current.angle=wrapAngle(current.angle);
   goal.angle=current.angle+wrapAngle(goal.angle-current.angle);
   serial=sceneSerial;start=current;target=goal;transitionUs=nowUs;
   transitionSeconds=std::clamp(float(transitionMs)*.001f,.4f,5.f);
   // Never sweep rapidly through a 180 degree cut or through the player.
   const float sweep=std::abs(wrapAngle(goal.angle-start.angle));
   transitionSeconds=std::max(transitionSeconds,sweep*1.875f/1.3f);
  }else goal.angle=target.angle+wrapAngle(goal.angle-target.angle);
  const float age=float(nowUs-transitionUs)*.000001f;
  const float t=cinemaEase(age/transitionSeconds);
  // Blend from the previous rendered pose, not the previous unsmoothed target.
  PolarShot desired=interpolate(start,goal,t);
  desired.angle=mixFloat(start.angle,goal.angle,t);
  const float tau=.035f+float(std::clamp(smooth,0,100))*.0025f;
  const float g=motionResponse(dt,tau);
  // Bound changes even after an early music-aware cut or a long frame.
   // Normal continuous paths below the limits retain the original response.
   const auto next=interpolate(current,desired,g);
   const float step=std::clamp(dt,0.f,.1f);
   if(continuous){
    current.radius+=accelerate(next.radius-current.radius,velocity.radius,step,2.5f,4.f,desired.radius-current.radius);
    current.angle+=accelerate(wrapAngle(next.angle-current.angle),velocity.angle,step,1.3f,2.4f,wrapAngle(desired.angle-current.angle));
    current.height+=accelerate(next.height-current.height,velocity.height,step,2.2f,3.5f,desired.height-current.height);
    current.framing+=accelerate(next.framing-current.framing,velocity.framing,step,.65f,1.8f,desired.framing-current.framing);
    current.aimY+=accelerate(next.aimY-current.aimY,velocity.aimY,step,.60f,1.6f,desired.aimY-current.aimY);
    current.roll+=accelerate(next.roll-current.roll,velocity.roll,step,.20f,.6f,desired.roll-current.roll);
    const auto bound=[](float& v,float& speed,float lo,float hi){
     const float clamped=std::clamp(v,lo,hi);if(clamped!=v)speed=0;v=clamped;
    };
    bound(current.radius,velocity.radius,1.65f,5.f);bound(current.height,velocity.height,-.35f,3.15f);
    bound(current.framing,velocity.framing,-.5f,.5f);bound(current.aimY,velocity.aimY,-.25f,.3f);bound(current.roll,velocity.roll,-.085f,.085f);
   }else{
   velocity={0,0,0,0,0,0};
   current.radius+=std::clamp(next.radius-current.radius,-2.5f*step,2.5f*step);
   current.angle+=std::clamp(wrapAngle(next.angle-current.angle),-1.3f*step,1.3f*step);
   current.height+=std::clamp(next.height-current.height,-2.2f*step,2.2f*step);
   current.framing+=std::clamp(next.framing-current.framing,-.65f*step,.65f*step);
   current.aimY+=std::clamp(next.aimY-current.aimY,-.60f*step,.60f*step);
   current.roll+=std::clamp(next.roll-current.roll,-.20f*step,.20f*step);
   }
  // Keep the unwrapped angle within a shot; normalize only at shot changes.
  stampUs=nowUs;target=goal;
  return cartesian(current);
 }
};
inline float angularTravel(int style){
 switch(style){
 case 7:return .22f*pi;case 8:return .3f*pi;case 19:return .35f*pi;case 25:case 26:return .5f*pi;
 case 15:return .48f*pi;case 12:case 21:return .6f*pi;case 6:return .65f*pi;case 10:return .55f*pi;
 case 20:return 1.4f*pi;case 18:return 2.f*pi+1.28f*pi;case 23:return 2.1f*pi;
 case 28:return .32f*pi;case 29:return .8f*pi;case 30:return 1.15f*pi;case 31:return .7f*pi;
 case 11:return 1.2f*pi;case 9:return 1.4f*pi;case 13:return 1.1f*pi;case 16:case 27:return 1.3f*pi;
 case 32:return .68f*pi;case 33:return .36f*pi;case 34:return .44f*pi;case 35:return 1.25f*pi;
 case 36:return .45f*pi;case 37:return .18f*pi;case 38:return .58f*pi;case 39:return 1.41f*pi;
 case 17:return 1.55f*pi;case 22:return .4f*pi;case 24:return .85f*pi;default:return 2.f*pi;
 }
}
}
