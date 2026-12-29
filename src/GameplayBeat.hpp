#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
// 1.9.10 Beta2 gameplay camera beat: a separate, lightweight,
// rotation-only micro influence for normal gameplay (first person and
// both third-person perspectives). It never translates the camera,
// never changes FOV and needs no new native reverse engineering: the
// consumer adds these bounded local pitch/roll angles to the same
// verified transform input the Cinematic AFK camera already uses,
// only while the AFK director is idle (stage 0), so the existing
// cinematic beat motion is neither doubled nor altered.
//
// Hard caps are in degrees at the output: roll <= 0.80, pitch <= 0.28,
// at strength 100 in a chorus with a full bass/onset impulse. Beta2
// capped roll at 0.15 degrees and Ana could not feel it on device:
// phase, drive and damping multiplied the default peak down to a
// few hundredths of a degree. The default strength 25 uses a
// square-root gain (0.5), so the default chorus peak is now about
// 0.3 degrees of roll -- clearly felt as a soft sway, not a shake.
// Reduced motion scales by 0.35 and removes pitch entirely.
namespace lyra_gameplay_beat {
inline constexpr float kMaxRollDeg=.80f;
inline constexpr float kMaxPitchDeg=.28f;
inline constexpr float kDegToRad=.01745329252f;
inline float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
inline float smooth01(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
// 1 below lo, 0 above hi, smooth between. Non-finite reads as 0 damp
// (fully damped) so a bad sensor value can never amplify motion.
inline float falloff(float v,float lo,float hi){
 if(!std::isfinite(v))return 0.f;
 if(v<=lo)return 1.f;
 if(v>=hi)return 0.f;
 return 1.f-smooth01((v-lo)/(hi-lo));
}
// Player speed damp: full while walking slowly, about half at sprint
// speed, gone at fast flight / elytra / vehicle speeds.
inline float speedDamp(float metresPerSecond){
 if(!std::isfinite(metresPerSecond))return 0.f;
 const float v=std::abs(metresPerSecond);
 return 1.f-.45f*(1.f-falloff(v,3.f,6.f))
           -.40f*(1.f-falloff(v,6.f,10.f))
           -.15f*(1.f-falloff(v,10.f,14.f));
}
// Look-turn damp: full for slow aiming, gone during fast flicks.
inline float yawDamp(float degreesPerSecond){
 if(!std::isfinite(degreesPerSecond))return 0.f;
 const float v=std::abs(degreesPerSecond);
 return 1.f-.65f*(1.f-falloff(v,25.f,90.f))
           -.35f*(1.f-falloff(v,90.f,180.f));
}
// Attack proxy: there is no verified attack signal, so a recent
// explicit touch/key/mouse activity timestamp damps the beat down
// (attacking, placing, using items all start with such an input)
// and it recovers smoothly over ~500 ms; Beta3 softened the floor
// to 0.35 so frequent taps no longer erase the sway entirely.
// activityAt==0 means no
// activity observed yet and does not damp.
inline float activityDamp(uint64_t now,uint64_t activityAt){
 if(!activityAt)return 1.f;
 if(now<activityAt)return .35f;
 const uint64_t age=now-activityAt;
 if(age>=500)return 1.f;
 return .35f+.65f*smooth01(float(age)/500.f);
}
inline float strengthGain(int strength,bool reduced){
 const float s=float(std::clamp(strength,0,100))*.01f;
 return std::sqrt(s)*(reduced?.35f:1.f);
}
// Heuristic song section, mapped by the consumer from the existing
// lyric cue phase + shared music signal. Bridge covers the quiet /
// instrumental sections; chorus is the high-energy climax.
enum class Phase {Neutral,Intro,Verse,Dense,Build,Chorus,Bridge,Outro};
inline float phaseGain(Phase phase){
 switch(phase){
  case Phase::Intro:return .55f;
  case Phase::Verse:return .80f;
  case Phase::Dense:return .80f;
  case Phase::Build:return .85f;
  case Phase::Chorus:return 1.f;
  case Phase::Bridge:return .55f;
  case Phase::Outro:return .45f;
  default:return .70f;
 }
}
struct PoseSample {
 float x=0,y=0,z=0,yawDeg=0;
 uint64_t stamp=0;
 uintptr_t actor=0,world=0;
};
struct Rates {float speed=0,yawRateDeg=0;bool valid=false;};
// Speed / yaw-rate between two player pose samples. A different
// actor/world, a stale gap or a teleport-sized jump is invalid, so
// the consumer holds the beat at zero for that frame instead of
// deriving a nonsense rate.
inline Rates rates(const PoseSample& prev,const PoseSample& next){
 Rates out;
 if(!prev.stamp||!next.stamp||next.stamp<=prev.stamp)return out;
 const uint64_t dtMs=next.stamp-prev.stamp;
 if(dtMs>500||prev.actor!=next.actor||prev.world!=next.world)return out;
 const float dx=next.x-prev.x,dy=next.y-prev.y,dz=next.z-prev.z;
 if(!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dz)||
    !std::isfinite(prev.yawDeg)||!std::isfinite(next.yawDeg))return out;
 const float distance=std::sqrt(dx*dx+dy*dy+dz*dz);
 if(distance>20.f)return out;
 const float dt=float(dtMs)*.001f;
 out.speed=distance/dt;
 out.yawRateDeg=std::abs(std::remainder(next.yawDeg-prev.yawDeg,360.f))/dt;
 out.valid=true;
 return out;
}
struct Input {
 bool enabled=false;        // cineGameplayBeat toggle
 bool playing=false;
 bool uiBlocked=false;
 bool terrainRestricted=false;
 bool reduced=false;        // cineGameplayBeatReduced
 bool sampleFresh=false;    // shared music signal freshness
 int strength=25;           // cineGameplayBeatStrength 0..100
 float bass=0,onset=0,energy=0;
 float futureEnergy=-1.f;   // -1 unknown
 float speed=0;             // player metres/second
 float yawRateDeg=0;        // player degrees/second
 Phase phase=Phase::Neutral;
 uint64_t now=0;
 uint64_t serial=0;         // music signal serial (beat identity)
 uint64_t beatAt=0;         // measured beat time, 0 unknown
 uint64_t sampleStamp=0;
 uint64_t activityAt=0;     // last explicit input (attack proxy)
};
struct Output {
 float roll=0,pitch=0;      // radians, hard-capped
 float pulse=0,gain=0;      // diagnostics / smoke
};
struct State {
 float pulse=0,roll=0,pitch=0;
 float phaseLevel=.70f;
 float sign=1.f;
 uint64_t serial=0,last=0;
 bool initialized=false;
 unsigned beats=0;
 void reset(){*this=State{};}
 Output update(const Input& in){
  const float dt=last&&in.now>=last?
      std::min(.1f,float(in.now-last)*.001f):0.f;
  if(last&&(in.now<last||in.now-last>500)){
   // Long gap (AFK shot, menu, world change): never reapply a
   // stale angle when gameplay resumes.
   pulse=0;roll=0;pitch=0;initialized=false;
  }
  last=in.now;
  // Section level eases slowly so chorus/bridge/outro transitions
  // never step the amplitude.
  const float phaseTarget=phaseGain(in.phase);
  phaseLevel+=(phaseTarget-phaseLevel)*
      (dt>0.f?1.f-std::exp(-dt/.8f):0.f);
  // Terrain restriction (room/cave/covered) only softens the
  // rotation-only gameplay sway to half in Beta3; it no longer
  // blocks it entirely indoors. Cinematic AFK keeps its own
  // terrain restriction unchanged.
  const bool gate=in.enabled&&in.playing&&!in.uiBlocked&&
      in.strength>0&&in.sampleFresh;
  if(gate){
   if(!initialized||in.serial<serial){
    // First sample after arming (or a restarted signal): adopt the
    // serial without replaying a beat that may already be old.
    serial=in.serial;initialized=true;
   }else if(in.serial>serial){
    serial=in.serial;
    const uint64_t age=in.beatAt&&in.now>=in.beatAt?
        in.now-in.beatAt:
        (in.sampleStamp&&in.now>=in.sampleStamp?in.now-in.sampleStamp:0);
    if(age<=350){
     float impulse=std::clamp(
         (.62f*unit(in.bass)+.38f*unit(in.onset))/.85f,0.f,1.f)*
         (.45f+.55f*unit(in.energy));
     // Look-ahead energy, when the publisher provides it: a rising
     // section lifts the impulse slightly, a falling one softens it.
     if(std::isfinite(in.futureEnergy)&&in.futureEnergy>=0.f)
      impulse*=1.f+.15f*std::clamp(unit(in.futureEnergy)-unit(in.energy),
                                   -1.f,1.f);
     if(impulse>=.08f){
      pulse=std::max(pulse,impulse*
          std::exp(-float(age)*.001f/.35f));
      sign=-sign;++beats;
     }
    }
   }
  }else{
   initialized=false;
  }
  pulse*=dt>0.f?std::exp(-dt/.35f):1.f;
  const float damp=speedDamp(in.speed)*yawDamp(in.yawRateDeg)*
      activityDamp(in.now,in.activityAt)*
      (in.terrainRestricted?.5f:1.f);
  const float gain=gate?strengthGain(in.strength,in.reduced)*
      phaseLevel*damp:0.f;
  // A small sustained bass term keeps the sway alive between
  // impulses without exceeding the pulse envelope's cap.
  const float drive=gate?std::clamp(
      pulse+.15f*unit(in.bass)*unit(in.onset),0.f,1.f):0.f;
  const float rollTarget=sign*kMaxRollDeg*kDegToRad*gain*drive;
  const float pitchTarget=in.reduced?0.f:
      -kMaxPitchDeg*kDegToRad*gain*drive;
  const auto approach=[&](float value,float target){
   if(dt<=0.f)return value;
   const float tau=std::abs(target)>std::abs(value)?.06f:.16f;
   return value+(target-value)*(1.f-std::exp(-dt/tau));
  };
  roll=std::clamp(approach(roll,rollTarget),
                  -kMaxRollDeg*kDegToRad,kMaxRollDeg*kDegToRad);
  pitch=std::clamp(approach(pitch,pitchTarget),
                   -kMaxPitchDeg*kDegToRad,kMaxPitchDeg*kDegToRad);
  if(!std::isfinite(roll))roll=0.f;
  if(!std::isfinite(pitch))pitch=0.f;
  return {roll,pitch,pulse,gain};
 }
};
}
