#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>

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
// One coherent sample per publication. Readers never wait on the render thread.
class Bus {
 std::mutex mutex_;
 Sample value_{};
public:
 void publish(float bass,float mid,float treble,float onset,float energy,float bpm,float confidence,uint64_t serial,uint64_t now,float futureEnergy=-1.f,int measuredBeatAge=-1){
  std::lock_guard lock(mutex_);
  // A repeated Java snapshot may have the same or slightly earlier derived stamp.
  if(value_.valid&&serial==value_.serial&&now<value_.stamp)return;
  const bool continuous=value_.fresh(now)&&serial>=value_.serial;
  uint64_t beat=continuous?value_.beatAt:0;
  if(continuous&&serial>value_.serial)beat=now;
  // Age relative to the PCM frame, not the JNI polling instant. -1 retains the legacy estimate.
  if(measuredBeatAge>=0)beat=measuredBeatAge<=1800&&now>=uint64_t(measuredBeatAge)?now-uint64_t(measuredBeatAge):0;
  value_={unit(bass),unit(mid),unit(treble),unit(onset),unit(energy),
          std::isfinite(bpm)?std::clamp(bpm,0.f,240.f):0.f,unit(confidence),serial,now,beat,true,std::isfinite(futureEnergy)&&futureEnergy>=0.f?unit(futureEnergy):-1.f};
 }
 void clear(){std::lock_guard lock(mutex_);value_={};}
 bool tryRead(Sample& out){
  std::unique_lock lock(mutex_,std::try_to_lock);
  if(!lock)return false;
  out=value_;return true;
 }
 Sample read(){Sample out{};tryRead(out);return out;}
};
inline Bus shared;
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
