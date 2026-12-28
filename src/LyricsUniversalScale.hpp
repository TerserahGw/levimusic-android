#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
namespace lm_lyrics_scale {
inline constexpr std::array<const char*,5> keys{"lyricScaleMode","lyricScaleAll","lyricScaleFirst","lyricScaleBack","lyricScaleFront"};
inline constexpr std::array<int,5> defaults{0,135,135,150,150};
inline int bounded(int value){return std::clamp(value,25,400);}
inline int placement(int value){return std::clamp(value,1,10);}
inline int legacy(int global,int font){return bounded(std::clamp(global,50,200)*std::clamp(font,60,200)/100);}
inline int selected(int mode,int all,int first,int back,int front,int view){
    return bounded(mode==1?(view==1?back:view==2?front:first):all);
}
inline float multiplier(int percent){return bounded(percent)*.01f;}
inline float ordinaryFactor(bool cameraActive,float factor){return cameraActive?1.f:factor;}
// Expand following compositions moderately rather than fitting away a large font.
inline float spacingGain(float factor){return std::clamp(std::sqrt(std::max(1.f,factor)),1.f,1.8f);}
inline int parse(const std::string& text,int fallback){
    try{size_t n=0;int value=std::stoi(text,&n);return n==text.size()?value:fallback;}catch(...){return fallback;}
}
template<class Settings> inline void migrate(Settings& settings,bool fresh){
    auto read=[&](const char* key,int fallback){auto it=settings.find(key);return it==settings.end()?fallback:parse(it->second,fallback);};
    const int global=read("lyricGlobalScale",100);
    const int first=legacy(global,read("lyricFontSize",115)),third=legacy(global,read("otherFontSize",140));
    const std::array<int,5> values=fresh?defaults:std::array<int,5>{first==third?0:1,first,first,third,third};
    for(size_t i=0;i<keys.size();++i){
        auto [it,inserted]=settings.try_emplace(keys[i],std::to_string(values[i]));(void)inserted;
        const int v=parse(it->second,values[i]);
        it->second=std::to_string(i==0?std::clamp(v,0,1):bounded(v));
    }
}
// Changes from a slider in the current camera are immediate. Only actual
// perspective switches interpolate. No per-cue resets or allocations.
struct LiveScale {
    int view=-1,target=100;
    float value=1.f;
    bool transitioning=false;
    float update(int perspective,int percent,float dt,bool reset){
        percent=bounded(percent);
        if(reset||view<0){view=perspective;target=percent;value=multiplier(percent);transitioning=false;return value;}
        if(view!=perspective){view=perspective;target=percent;transitioning=true;}
        else if(target!=percent){target=percent;value=multiplier(percent);transitioning=false;}
        if(transitioning){
            value+=(multiplier(target)-value)*(1.f-std::exp(-std::clamp(dt,0.f,200.f)/85.f));
            if(std::abs(value-multiplier(target))<.001f){value=multiplier(target);transitioning=false;}
        }
        return value;
    }
};
}
