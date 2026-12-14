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
 if(mask&(Meteor|Aurora|Constellation))return previous==2?0:2;
 return energy>.65f&&previous!=0?0:-1;
}
inline float skyAim(unsigned mask,bool vocal,bool restricted,float energy){
 if(!mask||vocal||restricted)return 0.f;
 return (mask&(Aurora|Meteor|Constellation)? .24f:.10f)*(1.f+.35f*std::clamp(energy,0.f,1.f));
}
struct Point {float x,y,z;};
// Open flowing arcs; phase is integrated separately from musical gain.
inline Point trail(float phase,float t,int lane,float radius,float lift){
 const float a=phase+t*1.6f+float(lane)*2.3999632f;
 const float r=radius*(.78f+.15f*std::sin(a*1.7f+lane));
 return {r*std::cos(a),lift+.55f*std::sin(a*1.3f+lane)+.45f*t,r*std::sin(a)};
}
inline float trailAlpha(float t,float reaction){
 t=std::clamp(t,0.f,1.f);return 4.f*t*(1.f-t)*(.25f+.55f*std::clamp(reaction,0.f,1.f));
}
}
