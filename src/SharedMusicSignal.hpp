#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <atomic>

namespace lyra_music_signal {
inline float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
struct Sample {
 float bass=0,mid=0,treble=0,onset=0,energy=0,bpm=0,confidence=0;
 uint64_t serial=0,stamp=0,beatAt=0;
 bool valid=false;
 float futureEnergy=-1.f;
 bool fresh(uint64_t now)const{return valid&&stamp&&now>=stamp&&now-stamp<=350;}
 bool tempoReady(uint64_t now)const{return fresh(now)&&confidence>=.55f&&bpm>=45.f&&bpm<=220.f&&beatAt&&now>=beatAt&&now-beatAt<=1800;}
};
// Adjustable, allocation-free conditioning shared by all visual consumers.
inline std::atomic<bool> resonanceEnabled{true},resonanceBalance{true};
inline std::atomic<int> resonanceMode{0},resonanceSensitivity{65},resonanceIntensity{75},resonanceSmoothing{70};
struct Resonance {
 float baseline=.18f;
 bool enhanced=false;
 Sample apply(Sample raw,const Sample& prev){
  if(!resonanceEnabled.load()){baseline=.18f;enhanced=false;return raw;}
  const bool contiguous=enhanced&&prev.fresh(raw.stamp)&&raw.serial>=prev.serial;
  if(!contiguous)baseline=std::max(.10f,raw.energy);
  enhanced=true;
  const float dt=contiguous?std::clamp(float(raw.stamp-prev.stamp)*.001f,0.f,.35f):.04f;
  if(contiguous&&dt==0.f&&raw.serial==prev.serial)return prev;
  baseline+=(raw.energy-baseline)*(1.f-std::exp(-dt/3.5f));
  const int mode=std::clamp(resonanceMode.load(),0,3);
  const float gain=(mode==1?.72f:mode==3?1.16f:mode==0?.85f+.20f*raw.energy:1.f)*std::clamp(resonanceIntensity.load(),0,100)/75.f;
  const float norm=resonanceBalance.load()?std::clamp(.32f/std::max(.10f,baseline),.80f,1.28f):1.f;
  const float smooth=std::clamp(resonanceSmoothing.load(),0,100)*.01f;
  auto response=[&](float old,float target){target=unit(target);return contiguous?old+(target-old)*(1.f-std::exp(-dt/(target>old?.025f+.12f*smooth:.09f+.30f*smooth))):target*.35f;};
  raw.bass=response(prev.bass,raw.bass*gain*norm);
  raw.mid=response(prev.mid,raw.mid*gain*norm);
  raw.treble=response(prev.treble,raw.treble*gain*norm);
  const float onset=unit(raw.onset*gain*(.55f+std::clamp(resonanceSensitivity.load(),0,100)*.007f));
  raw.onset=contiguous&&raw.serial>prev.serial?onset:response(prev.onset,onset);
  if(gain==0.f)raw.bass=raw.mid=raw.treble=raw.onset=0.f;
  raw.energy=response(prev.energy,raw.energy);
  return raw;
 }
};
// One coherent sample per publication. Readers never wait on the render thread.
class Bus {
 std::mutex mutex_;
 Sample value_{};
 Resonance conditioner_;
 bool condition_;
public:
 explicit Bus(bool condition=false):condition_(condition){}
 Sample publish(float bass,float mid,float treble,float onset,float energy,float bpm,float confidence,uint64_t serial,uint64_t now,float futureEnergy=-1.f,int measuredBeatAge=-1){
  std::lock_guard lock(mutex_);
  // A repeated Java snapshot may have the same or slightly earlier derived stamp.
  if(value_.valid&&serial==value_.serial&&now<value_.stamp)return value_;
  const bool continuous=value_.fresh(now)&&serial>=value_.serial;
  uint64_t beat=continuous?value_.beatAt:0;
  if(continuous&&serial>value_.serial)beat=now;
  // Age relative to the PCM frame, not the JNI polling instant. -1 retains the legacy estimate.
  if(measuredBeatAge>=0)beat=measuredBeatAge<=1800&&now>=uint64_t(measuredBeatAge)?now-uint64_t(measuredBeatAge):0;
  Sample raw={unit(bass),unit(mid),unit(treble),unit(onset),unit(energy),
          std::isfinite(bpm)?std::clamp(bpm,0.f,240.f):0.f,unit(confidence),serial,now,beat,true,std::isfinite(futureEnergy)&&futureEnergy>=0.f?unit(futureEnergy):-1.f};
  value_=condition_?conditioner_.apply(raw,value_):raw;return value_;
 }
 void clear(){std::lock_guard lock(mutex_);value_={};conditioner_={};}
 bool tryRead(Sample& out){
  std::unique_lock lock(mutex_,std::try_to_lock);
  if(!lock)return false;
  out=value_;return true;
 }
 Sample read(){Sample out{};tryRead(out);return out;}
};
inline Bus shared{true};
// JNI status can repeat the same Java PCM frame. Never refresh its lifetime simply by polling again.
struct FrameAge {
 uint64_t stamp=0,seenAt=0,blocked=0;
 int initial=1000;
 void invalidate(){blocked=stamp;}
 int update(uint64_t id,int age,uint64_t now){
  if(!id||id==blocked||age<0||age>350)return 1000;
  if(id!=stamp||now<seenAt){stamp=id;seenAt=now;initial=age;}
  return std::max(age,initial+int(std::min<uint64_t>(1000,now-seenAt)));
 }
};
inline int nextBeatMs(const Sample& s,uint64_t now,int position){
 if(!s.tempoReady(now)||position<0||position>2147482000)return -1;
 const double period=60000.0/s.bpm,age=double(now-s.beatAt);
 // Estimate from measured pulse arrival, not a decoded-audio presentation timestamp.
 const double remaining=period-std::fmod(age,period);
 return position+int(std::lround(remaining));
}
}
