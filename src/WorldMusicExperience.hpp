#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lyra_world_music {
inline float unit(float x){return std::clamp(std::isfinite(x)?x:0.f,0.f,1.f);}
inline int style(int requested,int tier,int pressure){
    return std::min(std::clamp(requested,0,3),std::max(0,std::clamp(tier,0,3)-std::clamp(pressure,0,2)));
}
inline int coverGrid(int s){return s==0?0:s==1?12: s==2?16:24;}
inline int bars(int s){return s<2?0:s==2?12:20;}
inline float progress(int elapsed,int total){return total>0?unit(float(elapsed)/float(total)):0.f;}
struct Reveal{
    uint64_t track=0;float age=0,alpha=0;bool vocalStarted=false;
    float update(uint64_t key,bool playing,bool always,bool intro,bool vocal,int elapsed,int total,int seconds,float dt){
        dt=std::clamp(dt,0.f,.2f);
        if(key!=track){track=key;age=0;alpha=0;vocalStarted=false;}
        if(playing){age+=dt;vocalStarted=vocalStarted||vocal;}
        bool outro=intro&&total>0&&elapsed>=0&&total-elapsed<=1800;
        bool show=key&&playing&&(always||(intro&&age<float(std::clamp(seconds,1,20))&&!vocalStarted)||outro);
        float target=show?1.f:0.f;
        alpha+=std::clamp(target-alpha,-dt*5.f,dt*3.f);
        return unit(alpha);
    }
};
}
