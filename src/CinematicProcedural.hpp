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
// Authored motion accents distinguish the shot's intent rather than applying one random wobble.
struct ShotAccent {float radius=0,height=0,angle=0,framing=0,aim=0;};
inline ShotAccent accent(int style,float t){
 const float w=std::sin(pi*t),s=std::sin(2*pi*t),e=cinemaEase(t),d=e-t;
 switch(style){
  case 5:case 12:case 16:case 24:case 28:case 34:return {.12f*w,.55f*d,.22f*d,.08f*w,.08f*w};
  case 6:case 7:case 10:case 33:case 37:return {-.30f*w,.10f*w,.08f*s,-.10f*w,.08f*w};
  case 8:case 15:case 27:case 31:case 38:return {.40f*w,.18f*w,-.12f*s,.12f*w,.04f*w};
  case 11:case 17:case 21:case 22:case 25:case 29:case 35:case 39:return {.12f*s,.14f*s,.30f*d,.16f*s,.025f*s};
  case 18:case 20:case 23:case 30:return {.24f*s,.28f*s,.12f*s,.10f*s,.05f*s};
  case 19:case 26:case 32:case 36:return {-.12f*w,.05f*w,.06f*s,.04f*w,.025f*w};
  default:return {.14f*w,.17f*w,.10f*s,.06f*w,0};
 }
}
inline int pathKnots(int quality,int pressure){
 if(pressure>=2||quality==0)return 7;
 if(pressure==1||quality==1)return 9;
 return 13;
}
// Fixed knots allocated once per shot; no per-frame randomization or allocation.
struct ProceduralPath {
 static constexpr int count=13;
 std::array<PolarShot,count> knots{};
 std::array<PolarShot,count> slopes{};
 bool ready=false;
 int used=count;
 float travel=0;
 void build(int style,float azimuth,int direction,Variation variation,int strength,lyra_cine_smart::Phase phase,uint32_t& seed,const PolarShot* previous=nullptr,int quality=2,int pressure=0){
  used=pathKnots(quality,pressure);
  const float k=std::clamp(strength,0,100)*.01f;
  const auto rand=[&](){return float(randomNext(seed)%10001)/5000.f-1.f;};
  const float w1=rand(),w2=rand(),w3=rand(),w4=rand(),shift=rand()*pi;
  const float mood=(phase==lyra_cine_smart::Phase::Climax||phase==lyra_cine_smart::Phase::Build)?1.f:(phase==lyra_cine_smart::Phase::Quiet||phase==lyra_cine_smart::Phase::Dense)?.35f:.7f;
  for(int i=0;i<used;++i){
   const float t=float(i)/(used-1),window=std::sin(pi*t),wave=std::sin(2*pi*t+shift);
   auto q=polar(path(style,t,azimuth,direction,variation));
   const auto a=accent(style,t);
   q.radius=std::clamp(q.radius+k*mood*(a.radius+.22f*w1*window+.13f*w2*window*wave),2.65f,5.f);
   q.height=std::clamp(q.height+k*mood*(a.height+.18f*w3*window+.10f*w4*window*wave),-.35f,3.15f);
   q.angle+=k*mood*(a.angle*(direction<0?-1.f:1.f)+.12f*w2*window*wave);
   if(i)q.angle=knots[i-1].angle+wrapAngle(q.angle-knots[i-1].angle);
   q.framing=std::clamp(q.framing+k*(a.framing*variation.side+.06f*w4*window),-.5f,.5f);
   q.aimY=std::clamp(q.aimY+k*(a.aim+.04f*w3*window),-.25f,.3f);
   q.roll=std::clamp(q.roll+k*.018f*w1*window,-.085f,.085f);
   knots[i]=q;
  }
  // Align the new path's opening angle to the actual rendered camera, rather than crossing the player.
  if(previous){
   const float offset=wrapAngle(previous->angle-knots[0].angle);
   for(int i=0;i<used;++i)knots[i].angle+=offset;
   const int blendCount=std::max(2,(used-1)/4+1);
   for(int i=0;i<blendCount;++i){
    const float u=1.f-cinemaEase(float(i)/(blendCount-1));
    auto& q=knots[i];
    q.radius=mixFloat(q.radius,std::clamp(previous->radius,2.65f,5.f),u);
    q.height=mixFloat(q.height,std::clamp(previous->height,-.35f,3.15f),u);
    q.framing=mixFloat(q.framing,previous->framing,u);q.aimY=mixFloat(q.aimY,previous->aimY,u);q.roll=mixFloat(q.roll,previous->roll,u);
   }
  }
  travel=0;
  for(int i=1;i<used;++i)travel+=std::abs(knots[i].angle-knots[i-1].angle);
  for(int i=0;i<used;++i){
   PolarShot m{0,0,0,0,0,0};
   if(i>0&&i+1<used){
    const auto a=knots[i-1],b=knots[i],c=knots[i+1];
    const auto slope=[](float x,float y,float z){return boundedSlope(y-x,z-y);};
    m={slope(a.radius,b.radius,c.radius),slope(a.angle,b.angle,c.angle),slope(a.height,b.height,c.height),slope(a.framing,b.framing,c.framing),slope(a.aimY,b.aimY,c.aimY),slope(a.roll,b.roll,c.roll)};
   }
   slopes[i]=m;
  }
  ready=true;
 }
 Shot sample(float progress)const{
  const float x=std::clamp(std::isfinite(progress)?progress:0.f,0.f,1.f)*(used-1);
  const int i=std::min(used-2,int(x));const float t=x-i;
  const auto a=knots[i],b=knots[i+1],m=slopes[i],n=slopes[i+1];
  return cartesian({spline(a.radius,b.radius,m.radius,n.radius,t),spline(a.angle,b.angle,m.angle,n.angle,t),spline(a.height,b.height,m.height,n.height,t),spline(a.framing,b.framing,m.framing,n.framing,t),spline(a.aimY,b.aimY,m.aimY,n.aimY,t),spline(a.roll,b.roll,m.roll,n.roll,t)});
 }
 // Conservative bound derived from the steepest spline segment and the quintic time envelope.
 uint64_t minimumDuration()const{
  float need=7.5f;
  for(int i=0;i+1<used;++i){
   const auto a=knots[i],b=knots[i+1];
   const float factor=3.75f*float(used-1); // bounds monotone cubic and quintic progress
   need=std::max(need,factor*std::abs(b.angle-a.angle)/1.25f);
   need=std::max(need,factor*std::abs(b.radius-a.radius)/2.5f);
   need=std::max(need,factor*std::abs(b.height-a.height)/2.2f);
  }
  return uint64_t(std::clamp(need,7.5f,120.f)*1000);
 }
};
// Rank candidates only against sampled positive blocks. Zero hits is NOT proof of clearance.
inline int positiveRisk(const ProceduralPath& p,const lyra_terrain::Result& terrain,float x,float y,float z,float radiusScale,float heightOffset){
 int hits=0;Shot previous{};
 for(int i=0;i<=8;++i){
  auto s=p.sample(i/8.f);s.x*=radiusScale;s.z*=radiusScale;
  const float radius=std::hypot(s.x,s.z);if(radius>5.f){s.x*=5.f/radius;s.z*=5.f/radius;}
  s.y=std::clamp(s.y+heightOffset,-.35f,3.15f);
  const bool radial=lyra_terrain::cameraObstructed(terrain,x,y,z,x+s.x,y+s.y,z+s.z);
  const bool sweep=i>0&&lyra_terrain::cameraObstructed(terrain,x+previous.x,y+previous.y,z+previous.z,x+s.x,y+s.y,z+s.z);
  if(radial||sweep)++hits;
  previous=s;
 }
 return hits;
}
// Keep framing and movement readable on dense lyrics. This modifies only
// the automatically selected composition, not explicit user framing modes.
struct CompositionGain {float framing=1.f,aim=1.f,roll=1.f;};
inline CompositionGain compositionGain(const lyra_cine_smart::Cue& cue,bool enabled){
 if(!enabled)return {};
 const float dense=cue.timed&&cue.vocal?std::clamp((lyra_cine_smart::density(cue)-2.f)/3.f,0.f,1.f):0.f;
 const float energy=cue.audioValid?lyra_music_signal::unit(cue.energy):0.f;
 return {1.f-.45f*dense,.65f+.35f*(cue.timed&&cue.vocal?1.f:energy),1.f-.55f*dense};
}
inline int continuityDirection(float angularVelocity,int randomDirection,bool continuous){
 return continuous&&std::abs(angularVelocity)>.12f?(angularVelocity<0.f?-1:1):(randomDirection<0?-1:1);
}
// Repeated positive-obstruction exits get longer recovery. A long successful
// session forgives earlier failures. No recovery path weakens native guards.
struct RecoveryGate {
 uint64_t until=0,started=0;
 unsigned failures=0;
 void reset(){*this={};}
 bool ready(uint64_t now)const{return now>=until;}
 void begin(uint64_t now){started=now;}
 void obstructed(uint64_t now){
  if(started&&now>=started&&now-started>=30000)failures=0;
  failures=std::min(3u,failures+1);
  until=now+(15000ull<<(failures-1));started=0;
 }
};
struct TargetLead {
 lyra_cine_smart::AimOffset value{},velocity{};
 uint64_t stamp=0;
 void reset(){*this={};}
 void observe(float x,float y,float z,uint64_t now){
  if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)){reset();return;}
  const auto dt=stamp&&now>=stamp?now-stamp:0;
  const float dx=x-value.x,dy=y-value.y,dz=z-value.z;
  const float distance=std::sqrt(dx*dx+dy*dy+dz*dz);
  if(dt>=16&&dt<=250&&distance<=.65f){
   const float inv=1000.f/float(dt),g=motionResponse(float(dt)*.001f,.12f);
   velocity={mixFloat(velocity.x,std::clamp(dx*inv,-1.f,1.f),g),mixFloat(velocity.y,std::clamp(dy*inv,-1.f,1.f),g),mixFloat(velocity.z,std::clamp(dz*inv,-1.f,1.f),g)};
  }else if(!dt||dt>250||distance>.65f)velocity={};
  if(dt<16&&stamp&&now>=stamp&&distance<=.65f)return;
  value={x,y,z};stamp=now;
 }
 lyra_cine_smart::AimOffset lead(uint64_t now)const{
  if(!stamp||now<stamp||now-stamp>250)return {};
  const float horizon=.12f;
  return {std::clamp(velocity.x*horizon,-.12f,.12f),std::clamp(velocity.y*horizon,-.12f,.12f),std::clamp(velocity.z*horizon,-.12f,.12f)};
 }
};
struct RhythmMotion {
 float pulse=0,sway=0,roll=0;
 uint64_t serial=0,last=0;bool initialized=false;
 void reset(){*this={};}
 void update(const lyra_music_signal::Sample& s,uint64_t now,bool enabled,int impact,int swayStrength,int rollStrength){
  if(last&&(now<last||now-last>350))reset();
  const float dt=last&&now>=last?std::min(.1f,float(now-last)*.001f):0.f;last=now;
  const bool valid=enabled&&s.fresh(now);
  if(!valid){initialized=false;pulse*=std::exp(-dt/.12f);sway*=std::exp(-dt/.2f);roll*=std::exp(-dt/.2f);return;}
  if(!initialized||s.serial<serial){serial=s.serial;initialized=true;pulse=0;}
  else if(s.serial>serial){
   serial=s.serial;
   // Do not replay a beat already older than the useful visual impulse.
   const uint64_t age=s.beatAt&&now>=s.beatAt?now-s.beatAt:now-s.stamp;
   if(age<=250)pulse=std::max(pulse,(s.bass*.65f+s.onset*.35f)*std::exp(-float(age)*.001f/.23f));
  }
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
