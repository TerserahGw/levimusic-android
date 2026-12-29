#include "../src/GameplayBeat.hpp"
#include <cassert>
#include <cmath>
using namespace lyra_gameplay_beat;
namespace {
Input base(uint64_t now,uint64_t serial){
 Input in;
 in.enabled=true;in.playing=true;in.sampleFresh=true;
 in.strength=25;in.bass=.9f;in.onset=.8f;in.energy=.9f;
 in.phase=Phase::Chorus;in.now=now;in.serial=serial;
 in.beatAt=now;in.sampleStamp=now;
 return in;
}
// Drive a state with a fresh beat every 500 ms for `seconds`.
Output drive(State& s,Input in,int seconds){
 Output out{};
 uint64_t serial=in.serial;
 for(int i=0;i<seconds*20;++i){
  in.now+=50;
  if(i%10==0){++serial;in.serial=serial;in.beatAt=in.now;in.sampleStamp=in.now;}
  out=s.update(in);
  assert(std::abs(out.roll)<=kMaxRollDeg*kDegToRad+1e-9f);
  assert(std::abs(out.pitch)<=kMaxPitchDeg*kDegToRad+1e-9f);
 }
 return out;
}
float peakRoll(Input in){
 State s;float peak=0;uint64_t serial=in.serial;
 s.update(in);
 for(int i=0;i<625;++i){ // ~10 s at 16 ms frames, beat every ~500 ms
  in.now+=16;
  if(i%31==0){++serial;in.serial=serial;in.beatAt=in.now;in.sampleStamp=in.now;}
  peak=std::max(peak,std::abs(s.update(in).roll));
 }
 return peak;
}
}
int main(){
 // Caps and default softness: strength 100 chorus approaches but
 // never exceeds 0.80 deg roll / 0.28 deg pitch; default 25 peaks
 // near half of that (square-root gain) and, unlike Beta2, above
 // the 0.2-degree felt threshold Ana's device test demanded.
 Input full=base(1000,1);full.strength=100;
 const float fullPeak=peakRoll(full);
 assert(fullPeak>kMaxRollDeg*kDegToRad*.6f);
 assert(fullPeak<=kMaxRollDeg*kDegToRad+1e-9f);
 const float defaultPeak=peakRoll(base(1000,1));
 assert(defaultPeak>fullPeak*.35f&&defaultPeak<fullPeak*.65f);
 assert(defaultPeak>.20f*kDegToRad&&defaultPeak<.45f*kDegToRad);
 assert(fullPeak>.45f*kDegToRad);
 // Strength 0 and every hard gate produce exactly no motion.
 for(int variant=0;variant<5;++variant){
  Input in=base(1000,1);
  if(variant==0)in.strength=0;
  if(variant==1)in.enabled=false;
  if(variant==2)in.playing=false;
  if(variant==3)in.uiBlocked=true;
  if(variant==4)in.sampleFresh=false;
  State s;const Output out=drive(s,in,3);
  assert(out.roll==0.f&&out.pitch==0.f&&out.gain==0.f);
 }
 // Terrain restriction softens to about half, never blocks (Beta3).
 {
  Input in=base(1000,1);in.terrainRestricted=true;
  const float indoor=peakRoll(in);
  assert(indoor>defaultPeak*.35f&&indoor<defaultPeak*.65f);
 }
 // Reduced motion: smaller roll, no pitch at all.
 {
  Input in=base(1000,1);in.reduced=true;
  State s;const Output out=drive(s,in,5);
  assert(out.pitch==0.f);
  assert(peakRoll(in)<defaultPeak*.5f);
 }
 // Section gains: chorus > verse > bridge > outro.
 {
  Input in=base(1000,1);
  in.phase=Phase::Chorus;const float chorus=peakRoll(in);
  in.phase=Phase::Verse;const float verse=peakRoll(in);
  in.phase=Phase::Bridge;const float bridge=peakRoll(in);
  in.phase=Phase::Outro;const float outro=peakRoll(in);
  in.phase=Phase::Intro;const float intro=peakRoll(in);
  assert(chorus>verse&&verse>bridge&&bridge>outro);
  assert(intro>outro&&intro<verse);
 }
 // Bass/onset drive: a quiet sample makes no beat, bass alone and
 // onset alone both move, together move most.
 {
  Input in=base(1000,1);in.bass=0;in.onset=0;in.energy=.2f;
  assert(peakRoll(in)==0.f);
  in.bass=.9f;const float bassOnly=peakRoll(in);
  in.bass=0;in.onset=.9f;const float onsetOnly=peakRoll(in);
  in.bass=.9f;const float both=peakRoll(in);
  assert(bassOnly>0.f&&onsetOnly>0.f&&both>bassOnly&&both>onsetOnly);
 }
 // No replay: the first sample after arming and a stale beat age
 // never create a pulse; a fresh serial does, alternating sign.
 {
  State s;Input in=base(1000,7);
  assert(s.update(in).pulse==0.f);
  in.now=1050;in.serial=8;in.beatAt=650;in.sampleStamp=1050;
  assert(s.update(in).pulse==0.f); // beat 400 ms old: too stale
  in.now=1100;in.serial=9;in.beatAt=1100;in.sampleStamp=1100;
  const Output first=s.update(in);
  assert(first.pulse>0.f&&s.beats==1);
  const float firstSign=s.sign;
  in.now=1600;in.serial=10;in.beatAt=1600;in.sampleStamp=1600;
  s.update(in);
  assert(s.beats==2&&s.sign==-firstSign);
  // Same serial again: no double trigger.
  in.now=1650;s.update(in);assert(s.beats==2);
 }
 // Damping: speed, yaw rate and recent activity (attack proxy) all
 // reduce the peak; extreme speed/yaw remove it.
 {
  Input in=base(1000,1);
  const float still=peakRoll(in);
  in.speed=5.6f;const float sprint=peakRoll(in);
  in.speed=14.f;const float flight=peakRoll(in);
  in.speed=0;in.yawRateDeg=120.f;const float turning=peakRoll(in);
  in.yawRateDeg=180.f;const float flick=peakRoll(in);
  assert(sprint<still&&sprint>0.f);
  assert(flight<still*.01f);
  assert(turning<still&&turning>0.f);
  assert(flick<still*.01f);
  assert(activityDamp(5000,0)==1.f);
  assert(activityDamp(5000,5000)>.3f&&activityDamp(5000,5000)<.4f);
  assert(activityDamp(5250,5000)>.6f&&activityDamp(5250,5000)<.75f);
  assert(activityDamp(5500,5000)==1.f);
  assert(speedDamp(0)==1.f&&speedDamp(6.f)>.4f&&speedDamp(6.f)<.7f);
  assert(yawDamp(0)==1.f&&yawDamp(90.f)>.2f&&yawDamp(90.f)<.5f);
  assert(strengthGain(0,false)==0.f&&strengthGain(25,false)==.5f);
  assert(strengthGain(100,false)==1.f);
  assert(strengthGain(100,true)<strengthGain(100,false));
 }
 // Decay: after the music stops the output returns to ~zero
 // smoothly instead of sticking at an angle.
 {
  State s;Input in=base(1000,1);s.update(in);
  in.now=1050;in.serial=2;in.beatAt=1050;in.sampleStamp=1050;
  assert(std::abs(s.update(in).roll)>0.f);
  in.playing=false;in.sampleFresh=false;
  Output out{};
  for(int i=0;i<40;++i){in.now+=50;out=s.update(in);}
  assert(std::abs(out.roll)<kMaxRollDeg*kDegToRad*.02f);
  assert(std::abs(out.pitch)<kMaxPitchDeg*kDegToRad*.02f);
 }
 // Non-finite signals never produce non-finite or amplified output.
 {
  Input in=base(1000,1);
  in.bass=NAN;in.onset=INFINITY;in.energy=NAN;in.speed=NAN;
  State s;const Output out=drive(s,in,2);
  assert(std::isfinite(out.roll)&&std::isfinite(out.pitch));
  assert(out.roll==0.f);
 }
 // Pose rates: walking speed, yaw wrap, teleport/world change.
 {
  PoseSample a{0,64,0,179.f,1000,11,22};
  PoseSample b{0.43f,64,0,-179.f,1100,11,22};
  const Rates r=rates(a,b);
  assert(r.valid&&r.speed>4.f&&r.speed<4.6f);
  assert(r.yawRateDeg>19.f&&r.yawRateDeg<21.f);
  b.x=100.f;assert(!rates(a,b).valid);
  b.x=.43f;b.world=23;assert(!rates(a,b).valid);
  b.world=22;b.stamp=2000;assert(!rates(a,b).valid);
 }
}
