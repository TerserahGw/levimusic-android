#pragma once
// Pure animation math: no Minecraft pointers, JNI, allocations, or render calls.
#include <algorithm>
#include <cmath>
namespace lm_lyrics_animation {
enum class Style : int { Classic=0, Edit=1, Karaoke=2, Cinematic=3, Typewriter=4, Wave=5 };
inline constexpr int maxStyle=5;
inline Style styleFromInt(int value) {
    return static_cast<Style>(std::clamp(value,0,maxStyle));
}
struct Motion { float scale=1.f, lift=0.f, tilt=0.f, alpha=1.f; };
inline float unit(float x) { return std::clamp(x,0.f,1.f); }
inline float smooth(float x) { x=unit(x);return x*x*(3.f-2.f*x); }
// These transforms never change the source cue or word timestamps.
inline Motion sample(Style style,float ageMs,int part,int speedPercent,
                     int strengthPercent,bool idle) {
    const float age=std::max(0.f,ageMs)*float(std::clamp(speedPercent,50,200))*.01f;
    const float strength=float(std::clamp(strengthPercent,0,100))*.01f;
    const float phase=age*.001f+float(part)*.32f;
    Motion m;
    switch(style) {
        case Style::Classic: break; // original renderer path is retained
        case Style::Edit: {
            const float p=unit(age/330.f);
            const float ease=1.f-(1.f-p)*(1.f-p)*(1.f-p);
            m.scale=1.f+strength*(-.32f*(1.f-ease)+.20f*std::sin(p*3.14159265f));
            m.lift=-.10f*strength*(1.f-ease);
            m.tilt=(part%2==0?1.f:-1.f)*.08f*strength*(1.f-ease);
            m.alpha=.03f+.97f*smooth(age/160.f);
            break;
        }
        case Style::Karaoke:
            m.alpha=.03f+.97f*smooth(age/120.f);
            break;
        case Style::Typewriter:
        case Style::Wave:
            m.alpha=.03f+.97f*smooth(age/100.f);
            break;
        case Style::Cinematic: {
            const float p=smooth(age/700.f);
            m.scale=1.f-.13f*strength*(1.f-p);
            m.lift=-.10f*strength*(1.f-p);
            m.alpha=.03f+.97f*p;
            if(idle){m.lift+=.025f*strength*std::sin(phase*1.1f);
                m.tilt=.009f*strength*std::sin(phase*.8f);}
            break;
        }
    }
    return m;
}
// Individual bitmap glyphs use true character indices. Shaped Unicode
// runs remain atomic to avoid breaking combining characters or ligatures.
struct GroupMotion { float alpha=1.f,lift=0.f; };
inline GroupMotion groupMotion(Style style,float ageMs,unsigned group,
                               int speedPercent,int strengthPercent,bool idle){
    const float age=std::max(0.f,ageMs)*float(std::clamp(speedPercent,50,200))*.01f;
    const float strength=float(std::clamp(strengthPercent,0,100))*.01f;
    const float phase=age-float(group)*60.f;
    if(style==Style::Typewriter)return {smooth(phase/65.f),0.f};
    if(style==Style::Wave){
        const float entry=smooth(phase/130.f);
        const float wave=idle?std::sin(age*.006f-float(group)*.8f)*.045f*strength:0.f;
        return {entry,(-.06f*(1.f-entry)*strength+wave)*entry};
    }
    return {};
}
inline bool discontinuity(float predicted,float observed){
    return std::abs(predicted-observed)>900.f;
}
inline float karaokeWeight(float position,int start,int end) {
    if(position<float(start))return 0.f;
    if(position>=float(end))return .68f;
    return 1.f;
}
}
