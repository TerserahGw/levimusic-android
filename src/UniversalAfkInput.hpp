#pragma once
#include <cmath>
#include <algorithm>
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
}
