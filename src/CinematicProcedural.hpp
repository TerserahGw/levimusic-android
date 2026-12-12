#pragma once
#include "CinematicMotion.hpp"
#include "CinematicSmart.hpp"
#include "SharedMusicSignal.hpp"
namespace lyra_cine {
inline float boundedSlope(float a,float b){return a*b<=0.f?0.f:2.f*a*b/(a+b);}
inline float spline(float a,float b,float m0,float m1,float t){
 const float t2=t*t,t3=t2*t;
 return std::clamp((2*t3-3*t2+1)*a+(t3-2*t2+t)*m0+(-2*t3+3*t2)*b+(t3-t2)*m1,std::min(a,b),std::max(a,b));
}
// Fixed knots allocated once per shot; no per-frame randomization or allocation.
struct ProceduralPath {
 static constexpr int count=13;
 std::array<PolarShot,count> knots{};
 std::array<PolarShot,count> slopes{};
 bool ready=false;
 float travel=0;
 void build(int style,float azimuth,int direction,Variation variation,int strength,lyra_cine_smart::Phase phase,uint32_t& seed,const PolarShot* previous=nullptr){
  const float k=std::clamp(strength,0,100)*.01f;
  const auto rand=[&](){return float(randomNext(seed)%10001)/5000.f-1.f;};
  const float w1=rand(),w2=rand(),w3=rand(),w4=rand(),shift=rand()*pi;
  const float mood=(phase==lyra_cine_smart::Phase::Climax||phase==lyra_cine_smart::Phase::Build)?1.f:(phase==lyra_cine_smart::Phase::Quiet||phase==lyra_cine_smart::Phase::Dense)?.35f:.7f;
  for(int i=0;i<count;++i){
   const float t=float(i)/(count-1),window=std::sin(pi*t),wave=std::sin(2*pi*t+shift);
   auto q=polar(path(style,t,azimuth,direction,variation));
   q.radius=std::clamp(q.radius+k*mood*(.38f*w1*window+.22f*w2*window*wave),2.65f,5.f);
   q.height=std::clamp(q.height+k*mood*(.35f*w3*window+.18f*w4*window*wave),-.35f,3.15f);
   q.angle+=k*mood*.22f*w2*window*wave;
   if(i)q.angle=knots[i-1].angle+wrapAngle(q.angle-knots[i-1].angle);
   q.framing=std::clamp(q.framing+k*.12f*w4*window,-.5f,.5f);
   q.aimY=std::clamp(q.aimY+k*.08f*w3*window,-.25f,.3f);
   q.roll=std::clamp(q.roll+k*.018f*w1*window,-.085f,.085f);
   knots[i]=q;
  }
  // Align the new path's opening angle to the actual rendered camera, rather than crossing the player.
  if(previous){
   const float offset=wrapAngle(previous->angle-knots[0].angle);
   for(auto& q:knots)q.angle+=offset;
   for(int i=0;i<4;++i){
    const float u=1.f-cinemaEase(float(i)/3.f);
    auto& q=knots[i];
    q.radius=mixFloat(q.radius,std::clamp(previous->radius,2.65f,5.f),u);
    q.height=mixFloat(q.height,std::clamp(previous->height,-.35f,3.15f),u);
    q.framing=mixFloat(q.framing,previous->framing,u);q.aimY=mixFloat(q.aimY,previous->aimY,u);q.roll=mixFloat(q.roll,previous->roll,u);
   }
  }
  travel=0;
  for(int i=1;i<count;++i)travel+=std::abs(knots[i].angle-knots[i-1].angle);
  for(int i=0;i<count;++i){
   PolarShot m{0,0,0,0,0,0};
   if(i>0&&i+1<count){
    const auto a=knots[i-1],b=knots[i],c=knots[i+1];
    const auto slope=[](float x,float y,float z){return boundedSlope(y-x,z-y);};
    m={slope(a.radius,b.radius,c.radius),slope(a.angle,b.angle,c.angle),slope(a.height,b.height,c.height),slope(a.framing,b.framing,c.framing),slope(a.aimY,b.aimY,c.aimY),slope(a.roll,b.roll,c.roll)};
   }
   slopes[i]=m;
  }
  ready=true;
 }
 Shot sample(float progress)const{
  const float x=std::clamp(progress,0.f,1.f)*(count-1);
  const int i=std::min(count-2,int(x));const float t=x-i;
  const auto a=knots[i],b=knots[i+1],m=slopes[i],n=slopes[i+1];
  return cartesian({spline(a.radius,b.radius,m.radius,n.radius,t),spline(a.angle,b.angle,m.angle,n.angle,t),spline(a.height,b.height,m.height,n.height,t),spline(a.framing,b.framing,m.framing,n.framing,t),spline(a.aimY,b.aimY,m.aimY,n.aimY,t),spline(a.roll,b.roll,m.roll,n.roll,t)});
 }
 // Conservative bound derived from the steepest spline segment and the quintic time envelope.
 uint64_t minimumDuration()const{
  float need=7.5f;
  for(int i=0;i+1<count;++i){
   const auto a=knots[i],b=knots[i+1];
   const float factor=3.75f*float(count-1); // bounds monotone cubic and quintic progress
   need=std::max(need,factor*std::abs(b.angle-a.angle)/1.25f);
   need=std::max(need,factor*std::abs(b.radius-a.radius)/2.5f);
   need=std::max(need,factor*std::abs(b.height-a.height)/2.2f);
  }
  return uint64_t(std::clamp(need,7.5f,120.f)*1000);
 }
};
struct RhythmMotion {
 float pulse=0,sway=0,roll=0;
 uint64_t serial=0,last=0;bool initialized=false;
 void reset(){*this={};}
 void update(const lyra_music_signal::Sample& s,uint64_t now,bool enabled,int impact,int swayStrength,int rollStrength){
  const float dt=last&&now>=last?std::min(.1f,float(now-last)*.001f):0.f;last=now;
  const bool valid=enabled&&s.fresh(now);
  if(!valid){initialized=false;pulse*=std::exp(-dt/.12f);sway*=std::exp(-dt/.2f);roll*=std::exp(-dt/.2f);return;}
  if(!initialized||s.serial<serial){serial=s.serial;initialized=true;pulse=0;}
  else if(s.serial>serial){serial=s.serial;pulse=std::max(pulse,s.bass*.65f+s.onset*.35f);}
  pulse*=std::exp(-dt/.23f);
  float phase=0;if(s.tempoReady(now))phase=std::sin(2*pi*float(now-s.beatAt)*s.bpm/60000.f);
  const float gain=.35f+.65f*s.energy;
  sway=mixFloat(sway,phase*.055f*gain*std::clamp(swayStrength,0,100)*.01f,motionResponse(dt,.16f));
  roll=mixFloat(roll,phase*.045f*gain*std::clamp(rollStrength,0,100)*.01f,motionResponse(dt,.17f));
  if(impact<=0)pulse=0;
 }
 float dolly(int impact)const{return .055f*pulse*std::clamp(impact,0,100)*.01f;}
};
}
