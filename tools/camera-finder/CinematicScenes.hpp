#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lyra_cine {
inline constexpr const char* names[]={"Classic Orbit","Elevated Orbit","Low Angle Orbit","Spiral Orbit","Dolly In & Out","Cinematic Arc","Wide Orbit","Crane Shot"};
inline constexpr float pi=3.14159265358979323846f;
inline float ease(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
struct Timeline{float progress,black;};
inline Timeline timeline(uint64_t age,uint64_t duration){
    if(age<800)return {0,1-ease(float(age)/800.f)};
    if(age<duration+800)return {ease(float(age-800)/float(duration)),0};
    return {1,ease(float(age-duration-800)/800.f)};
}
struct Offset{float x,y,z;};
inline Offset path(int style,float p,float base,int direction){
    const float t=std::clamp(p,0.f,1.f);
    float radius=3.5f,height=1.1f,angle=base+direction*2*pi*t;
    switch(style){
        case 1: radius=4.2f;height=3.1f;break;
        case 2: radius=3.6f;height=-.65f;break;
        case 3: radius=3.1f+1.1f*t;height=.1f+2.7f*t;break;
        case 4: radius=4.8f-1.8f*std::sin(pi*t);height=.65f;angle=base;break;
        case 5: radius=3.8f;height=1.2f;angle=base+direction*(t-.5f)*pi;break;
        case 6: radius=5.f;height=1.9f;break;
        case 7: radius=3.7f;height=-.45f+3.3f*t;angle=base+direction*.5f*pi*t;break;
        default: break;
    }
    return {radius*std::sin(angle),height,radius*std::cos(angle)};
}
}
