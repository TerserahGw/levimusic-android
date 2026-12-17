#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace lyra_afk {
// Use an anchored comparison, not successive-frame deltas: genuine slow
// motion still accumulates, while controller noise and camera bob do not.
inline bool playerMotion(float distance,float yaw,float pitch){
 return !std::isfinite(distance)||!std::isfinite(yaw)||!std::isfinite(pitch)
  ||distance>.065f||std::abs(std::remainder(yaw,360.f))>1.15f||std::abs(pitch)>1.15f;
}
enum class Phase { Idle, Entry, Settle };
inline bool cameraMotion(float distance,float forwardDot,float upDot,Phase phase){
 if(!std::isfinite(distance)||!std::isfinite(forwardDot)||!std::isfinite(upDot))return true;
 const float pos=phase==Phase::Settle?.13f:phase==Phase::Entry?.23f:.18f;
 const float facing=phase==Phase::Settle?.9995f:.99935f;
 // Roll is not a reliable source of user intent (view bob, controller sway).
 return distance>pos||forwardDot<facing||upDot<.9975f;
}
// Raw render-camera noise is secondary evidence. A genuine large change
// is instant; a moderate change needs persistence. Player movement and
// explicit button/key activity are never delayed by this filter.
struct CameraEvidence {
 uint64_t since=0;
 void reset(){since=0;}
 bool moved(float d,float f,float u,Phase phase,uint64_t now){
  if(!std::isfinite(d)||!std::isfinite(f)||!std::isfinite(u)||d>.72f||f<.992f){reset();return true;}
  if(!cameraMotion(d,f,u,phase)){reset();return false;}
  if(!since||now<since){since=now;return false;}
  return now-since>=180;
 }
};
struct Warmup {
 uint64_t since=0;
 unsigned frames=0;
 void reset(){since=0;frames=0;}
 bool update(uint64_t now){
  if(!since||now<since){reset();since=now;}
  if(frames<12)++frames;
  return frames>=12&&now-since>=2000;
 }
};
}
