#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lyra_cosmos_director {
enum Sky : unsigned { Aurora=1, Meteor=2, Constellation=4, Clouds=8, Stream=16 };
// Single packed snapshot, valid only for a recently rendered world frame.
inline uint64_t stamp(unsigned mask,uint64_t now){return (now<<8)|(mask&31U);}
inline unsigned fresh(uint64_t packed,uint64_t now){
 const auto at=packed>>8;
 return at&&now>=at&&now-at<=350?unsigned(packed&31U):0U;
}
inline int preferred(unsigned mask,bool vocal,bool restricted,int previous,float energy){
 if(!mask||vocal||restricted)return -1;
 if(mask&Meteor)return previous==3?2:3;
 if(mask&Aurora)return previous==2?0:2;
 if(mask&Constellation)return previous==2?1:2;
 return energy>.65f&&previous!=0?0:-1;
}
inline float skyAim(unsigned mask,bool vocal,bool restricted,float energy){
 if(!mask||vocal||restricted)return 0.f;
 return (mask&(Aurora|Meteor|Constellation)? .24f:.10f)*(1.f+.35f*std::clamp(energy,0.f,1.f));
}
struct Point {float x,y,z;};
inline Point unit(Point p){
 const float n=std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);
 return std::isfinite(n)&&n>.0001f?Point{p.x/n,p.y/n,p.z/n}:Point{};
}
inline unsigned encode(Point p){
 p=unit(p);
 auto q=[](float v){return unsigned(std::lround((std::clamp(v,-1.f,1.f)+1.f)*127.f));};
 return (q(p.x)<<16)|(q(p.y)<<8)|q(p.z);
}
inline Point decode(unsigned packed){
 auto q=[](unsigned v){return float(v&255U)/127.f-1.f;};
 return unit({q(packed>>16),q(packed>>8),q(packed)});
}
// Pack mask, direction and timestamp in one atomic word, avoiding mixed frames.
struct Observation {unsigned mask=0;Point direction{};};
inline uint64_t observation(unsigned mask,Point p,uint64_t now){
 return (uint64_t(uint32_t(now))<<29)|(uint64_t(encode(p))<<5)|(mask&31U);
}
inline Observation readObservation(uint64_t value,uint64_t now){
 if(!value||uint32_t(now)-uint32_t(value>>29)>350U)return {};
 return {unsigned(value&31U),decode(unsigned((value>>5)&0xffffffU))};
}
inline float targetWeight(unsigned mask,bool vocal,bool restricted,float energy){
 if(!mask||vocal||restricted)return 0.f;
 return (mask&Meteor?.55f:mask&Aurora?.42f:mask&Constellation?.32f:.20f)*(1.f+.25f*std::clamp(energy,0.f,1.f));
}
inline float lyricRowOffset(unsigned mask,bool adaptive,bool vocal){
 return adaptive&&!vocal&&(mask&(Aurora|Meteor|Constellation))?-.12f:0.f;
}
inline float targetPriority(unsigned mask){
 return mask&Meteor?1.6f:mask&Aurora?1.25f:mask&Constellation?1.f:.65f;
}
// Open flowing arcs; phase is integrated separately from musical gain.
inline Point trail(float phase,float t,int lane,float radius,float lift){
 const float a=phase+t*1.6f+float(lane)*2.3999632f;
 const float r=radius*(.78f+.15f*std::sin(a*2.f+lane));
 return {r*std::cos(a),lift+.55f*std::sin(a*3.f+lane)+.45f*t,r*std::sin(a)};
}
inline float trailWidth(float t,float beat){
 t=std::clamp(t,0.f,1.f);
 return (.25f+.75f*std::sin(t*3.14159265f))*(1.f+.55f*std::clamp(beat,0.f,1.f));
}
inline float trailAlpha(float t,float reaction){
 t=std::clamp(t,0.f,1.f);return 4.f*t*(1.f-t)*(.25f+.55f*std::clamp(reaction,0.f,1.f));
}
}
