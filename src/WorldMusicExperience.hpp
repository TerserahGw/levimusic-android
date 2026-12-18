#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace lyra_world_music {
inline float unit(float x){return std::clamp(std::isfinite(x)?x:0.f,0.f,1.f);}
inline float approach(float x,float target,float dt,float speed){
    return x+(target-x)*(1.f-std::exp(-std::clamp(dt,0.f,.2f)*speed));
}
inline int style(int requested,int tier,int pressure){
    return std::min(std::clamp(requested,0,3),std::max(0,std::clamp(tier,0,3)-std::clamp(pressure,0,2)));
}
inline int coverGrid(int s){return s==0?0:s==1?12: s==2?16:24;}
inline int resolutionTier(int global,int custom,int manual,int pressure){
    const int requested=global==4?3:global==3?(manual?manual-1:custom):global;
    return std::max(0,std::clamp(requested,0,3)-std::clamp(pressure,0,2));
}
// Beta6's maximum 24x24 geometry is the Low baseline.
inline int resolutionGrid(int tier){return std::array<int,4>{24,36,48,72}[std::clamp(tier,0,3)];}
inline int spectrumBars(int s,int tier){return s<2?0:(s==2?12:20)+4*std::clamp(tier,0,3);}
inline int bars(int s){return s<2?0:s==2?12:20;}
inline float progress(int elapsed,int total){return total>0?unit(float(elapsed)/float(total)):0.f;}
struct Detail{
    int current=-1;float restored=0;
    int update(int wanted,float dt){
        wanted=std::clamp(wanted,0,3);
        if(current<0||wanted<current){current=wanted;restored=0;}
        else if(wanted>current){
            restored+=std::clamp(dt,0.f,.2f);
            if(restored>=1.2f){++current;restored=0;}
        }else restored=0;
        return current;
    }
};
struct Reveal{
    uint64_t track=0;float age=0,alpha=0;bool vocalStarted=false;
    int lastPosition=-1;
    float update(uint64_t key,bool playing,bool always,bool intro,bool vocal,int elapsed,int total,int seconds,float dt){
        dt=std::clamp(dt,0.f,.2f);
        const int window=1000*std::clamp(seconds,1,20);
        // Restart only on a new song or a genuine jump to its beginning.
        const bool restarted=key==track&&key&&lastPosition>=window+2500&&elapsed>=0&&elapsed<1000;
        if(key!=track||restarted){track=key;age=0;alpha=0;vocalStarted=false;}
        if(playing){age+=dt;vocalStarted=vocalStarted||vocal;lastPosition=elapsed;}
        bool outro=intro&&total>=3000&&elapsed>=0&&elapsed<=total&&total-elapsed<=1800;
        bool opening=intro&&elapsed>=0&&elapsed<window&&age<float(std::clamp(seconds,1,20))&&!vocalStarted;
        bool show=key&&playing&&(always||opening||outro);
        float target=show?1.f:0.f;
        alpha+=std::clamp(target-alpha,-dt*5.f,dt*3.f);
        return unit(alpha);
    }
};
}
