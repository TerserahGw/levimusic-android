#pragma once
// Pure motion math, independent of Minecraft memory or block access.
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lm_lyrics_motion {
template<class V> inline float length(V v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
template<class V> inline V limit(V v,float cap){const float n=length(v);return n>cap&&n>0.f?v*(cap/n):v;}
template<class V> struct MotionState{
    V sample{},velocity{};int64_t time=0;float speed=0.f;bool discontinuity=false;
    // A render frame may observe the same player tick repeatedly. Never
    // divide by frame time or decay velocity on duplicate samples.
    bool observe(V p,int64_t stamp){
        discontinuity=false;
        if(stamp==time)return false;
        const auto elapsed=stamp-time;
        if(!time||elapsed<=0||elapsed>350){sample=p;time=stamp;velocity={};speed=0;discontinuity=elapsed>350;return true;}
        const float dt=float(elapsed)*.001f;
        const V delta=p-sample;
        sample=p;time=stamp;
        // Reject teleport-like displacements, while allowing fast Elytra
        // samples (up to 100 blocks/s, with a small tick jitter allowance).
        if(length(delta)>std::max(8.f,dt*100.f)){velocity={};speed=0;discontinuity=true;return true;}
        const V raw=limit(delta*(1.f/dt),100.f);
        const float blend=1.f-std::exp(-float(elapsed)/(length(raw)>speed?70.f:130.f));
        velocity=velocity+(raw-velocity)*blend;
        speed=length(velocity);
        return true;
    }
    float freshSpeed(int64_t now)const{
        const auto age=std::max<int64_t>(0,now-time);
        return time?speed*std::clamp(1.f-float(std::max<int64_t>(0,age-100))/200.f,0.f,1.f):0.f;
    }
    V prediction(int64_t now,int lead)const{
        if(!time||now-time>150||discontinuity)return {};
        const float ms=float(std::clamp<int64_t>(now-time,0,std::clamp(lead,0,75)));
        return limit(velocity*(ms*.001f),.65f);
    }
};
inline bool supportedLayout(int mode){return mode>=1&&mode<=7&&mode!=5;}
inline float blendTarget(float speed,int sensitivity,int mode,bool latched){
    if(mode==3)return 1.f;
    const float factor=1.35f-.50f*float(std::clamp(sensitivity,0,100))*.01f;
    const float sprint=4.5f*factor,fast=8.f*factor,flight=16.f*factor;
    const float threshold=(mode==2?fast:sprint)*(latched?.82f:1.f);
    if(speed<threshold)return 0.f;
    if(mode==1&&speed>fast*1.25f)return 0.f;
    if(mode==1)return .65f;
    if(mode==2)return std::clamp(.52f+.48f*(speed-fast)/std::max(1.f,flight-fast),.52f,1.f);
    return std::clamp(.48f+.52f*(speed-sprint)/std::max(1.f,flight-sprint),.48f,1.f);
}
inline float blendStep(float current,float target,float dt){
    const float tau=target>current?100.f:420.f;
    float next=current+(target-current)*(1.f-std::exp(-std::clamp(dt,0.f,200.f)/tau));
    return target==0.f&&next<.012f?0.f:std::clamp(next,0.f,1.f);
}
template<class V> inline V follow(V current,V target,float weight,float maxLag){
    const V next=current+(target-current)*std::clamp(weight,0.f,1.f);
    return target+limit(next-target,std::clamp(maxLag,.1f,1.f));
}
inline float effectFraction(float blend){return 1.f-.75f*std::clamp(blend,0.f,1.f);}
inline float visualMotion(float blend){return 1.f-.78f*std::clamp(blend,0.f,1.f);}
}
