#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace lyra_celestial {
constexpr float tau=6.28318530718f;
struct Point { float x,y,z; };
struct Plan { int layers=0,segments=0,bands=1,sparks=0; std::size_t cost=0; };
// Reserve complete strips; degradation reduces detail rather than truncating a ring.
inline Plan plan(std::size_t budget,int tier,int wanted,int density){
 if(budget<6)return {};
 tier=std::clamp(tier,0,3);wanted=std::clamp(wanted,1,4);density=std::clamp(density,10,100);
 int layers=std::min({wanted,tier+1,int(std::min<std::size_t>(budget/8,4))});
 layers=std::max(1,layers);
 int bands=tier>=2&&budget>=std::size_t(layers*20)?2:1;
 int sparks=tier>=1&&budget>=std::size_t(layers*(6*bands+1))?layers:0;
 const int ideal=std::max(6,(16+tier*12)*density/100);
 const int segments=std::min(ideal,int(std::min<std::size_t>((budget-sparks)/std::size_t(layers*bands),64)));
 if(segments<6)return {};
 return {layers,segments,bands,sparks,std::size_t(layers*segments*bands+sparks)};
}
inline float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
inline float phase(float clock,float speed){return float(std::remainder(double(clock)*speed,double(tau)));}
inline Point halo(float a,float clock,int layer,float radius,float altitude,float beat,float bass,float size=1.f){
 const float p=phase(clock,.027f+.011f*layer),yaw=p+layer*.85f,tilt=.31f+layer*.18f+.11f*std::sin(p);
 const float r=radius*(1.f-.115f*layer)*(1.f+.065f*unit(beat)+.025f*unit(bass));
 const float u=std::cos(a)*r,v=std::sin(a)*r;
 const float y=v*std::sin(tilt)+radius*.055f*std::sin(3.f*a+p)*std::clamp(size,.25f,2.f);
 return {u*std::cos(yaw)-v*std::cos(tilt)*std::sin(yaw),altitude+layer*radius*.065f+y,u*std::sin(yaw)+v*std::cos(tilt)*std::cos(yaw)};
}
inline float haloLight(float a,float clock,int layer){
 const float pulse=.5f+.5f*std::cos(a*5.f-phase(clock,.22f)-layer*1.3f);
 return .23f+.77f*std::pow(pulse,1.6f);
}
// Flowing lanes share a broad sky arc, but their vertical and radial waves differ.
inline Point stream(float u,float clock,int layer,float radius,float altitude,float mid,float treble,float size=1.f){
 const float p=phase(clock,.045f),a=(u-.5f)*4.65f+p+layer*.74f;
 const float s=std::clamp(size,.25f,2.5f),m=unit(mid),t=unit(treble);
 const float wave=std::sin(a*2.1f+phase(clock,.37f)+layer*1.7f);
 const float r=radius*(1.f+layer*.075f+.085f*s*wave*(1.f+.4f*m));
 const float y=altitude+radius*(.075f*layer+s*(.11f*wave+.045f*std::sin(a*4.1f-phase(clock,.31f)+layer))*(1.f+.25f*t));
 return {std::cos(a)*r,y,std::sin(a)*r};
}
inline float streamLight(float u,float clock,int lane){
 const float v=std::clamp(u,0.f,1.f),taper=std::min(1.f,std::min(v,1.f-v)*7.f);
 return taper*(.4f+.6f*(.5f+.5f*std::sin(v*tau*2.f-phase(clock,.75f)+lane)));
}
inline float cloudRim(float a,float seed,float depth,float clock,float energy){
 const float ridges=.17f*std::sin(3*a+seed+depth*.7f)+.075f*std::sin(5*a-seed+depth)+.035f*std::cos(9*a+seed);
 return 1.f+ridges+.04f*unit(energy)*std::sin(2*a+phase(clock,.17f)+depth);
}
inline float cloudBreath(float clock,float seed,float energy){
 return .88f+.10f*std::sin(phase(clock,.16f)+seed)+.11f*unit(energy);
}
}
