#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace lyra_ambient {
struct Budget{int count;float radius,height;int segments;};
inline Budget budget(int quality,int pressure,float frameMs){
 constexpr std::array<Budget,3> tiers{{{32,8.f,3.f,24},{96,16.f,6.f,40},{240,25.f,10.f,64}}};
 return tiers[std::max(0,std::clamp(quality,0,2)-std::clamp(pressure,0,2)-(frameMs>42.f?1:0))];
}
inline float rand01(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return float(x&0xffffffU)/16777216.f;}
inline float fade(float x){x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);}
inline float response(float dt,float s){return 1.f-std::exp(-std::clamp(dt,0.f,.2f)/std::max(s,.01f));}
struct Particle{float x=0,y=0,z=0,age=0,life=0,phase=0;uint32_t serial=0;};
inline void spawn(Particle& p,uint32_t seed,float x,float y,float z,const Budget& b){
 ++p.serial;seed^=p.serial*2654435761U;
 const float a=6.2831853f*rand01(seed),r=b.radius*std::sqrt(rand01(seed+1));
 p={x+r*std::cos(a),y+(rand01(seed+2)*2.f-1.f)*b.height,z+r*std::sin(a),0.f,4.f+8.f*rand01(seed+3),6.2831853f*rand01(seed+4),p.serial};
}
inline float opacity(const Particle& p,float d,float r){return fade(p.age/.65f)*fade((p.life-p.age)/1.f)*fade((r-d)/std::max(1.f,r*.22f));}
inline int style(int selected,float energy){return selected==0?(energy>.65f?5:energy<.25f?3:7):std::clamp(selected,1,8);}
}
