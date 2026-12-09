#pragma once
// Pure animation math: no Minecraft pointers, JNI, allocations, or render calls.
#include <algorithm>
#include <cmath>
namespace lm_lyrics_animation {
enum class Style : int { Classic=0, Edit=1, Karaoke=2, Cinematic=3, Typewriter=4, Wave=5, Impact=6, Elastic=7, Drift=8 };
inline constexpr int maxStyle=8;
inline Style styleFromInt(int value) {
    return static_cast<Style>(std::clamp(value,0,maxStyle));
}
struct Motion { float scale=1.f, lift=0.f, tilt=0.f, alpha=1.f, lateral=0.f; };
inline float unit(float x) { return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f; }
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
            const float p=unit(age/580.f);
            const float ease=1.f-(1.f-p)*(1.f-p)*(1.f-p);
            m.scale=1.f+strength*(-.72f*(1.f-ease)+.54f*std::sin(p*3.14159265f));
            m.lift=-.42f*strength*(1.f-ease);
            m.tilt=(part%2==0?1.f:-1.f)*.38f*strength*(1.f-ease);
            m.lateral=(part%2==0?-1.f:1.f)*.20f*strength*(1.f-ease);
            m.alpha=.12f+.88f*smooth(age/230.f);
            break;
        }
        case Style::Karaoke:
            m.alpha=.55f+.45f*smooth(age/180.f);
            m.scale=1.f+.20f*strength*std::sin(unit(age/420.f)*3.14159265f);
            break;
        case Style::Typewriter:
            m.alpha=1.f;
            break;
        case Style::Wave:
            m.alpha=.03f+.97f*smooth(age/100.f);
            break;
        case Style::Impact: {
            const float p=unit(age/440.f);
            m.scale=1.f+strength*(-.65f*(1.f-smooth(p))+.42f*std::sin(p*3.14159265f));
            m.alpha=.10f+.90f*smooth(age/125.f);
            m.tilt=.11f*strength*std::sin(p*9.f)*(1.f-p);
            break;
        }
        case Style::Elastic: {
            const float p=unit(age/780.f);
            m.scale=1.f-.55f*strength*std::exp(-5.f*p)*std::cos(p*12.f)*(1.f-p);
            m.lift=-.28f*strength*std::exp(-4.f*p)*std::cos(p*10.f)*(1.f-p);
            m.alpha=.12f+.88f*smooth(age/180.f);
            break;
        }
        case Style::Drift: {
            const float p=smooth(age/650.f);
            m.alpha=.10f+.90f*p;m.lift=-.23f*strength*(1.f-p);
            if(idle)m.lift+=.07f*strength*smooth(age/350.f)*std::sin(phase*.8f);
            break;
        }
        case Style::Cinematic: {
            const float p=smooth(age/1050.f);
            m.scale=1.f-.35f*strength*(1.f-p);
            m.lift=-.40f*strength*(1.f-p);
            m.lateral=(part%2==0?-1.f:1.f)*.28f*strength*(1.f-p);
            m.alpha=.10f+.90f*p;
            if(idle){const float blend=smooth(age/350.f);m.lift+=.11f*strength*blend*std::sin(phase*1.1f);
                m.tilt=.025f*strength*blend*std::sin(phase*.8f);}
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
    const float phase=age-float(group)*(style==Style::Typewriter?125.f:85.f);
    if(style==Style::Typewriter)return {phase>=0.f?1.f:0.f,0.f};
    if(style==Style::Wave){
        const float entry=phase<0.f?0.f:.15f+.85f*smooth(phase/220.f);
        const float wave=idle?std::sin(age*.006f-float(group)*.95f)*.20f*strength:0.f;
        return {entry,(-.22f*(1.f-entry)*strength+wave)*entry};
    }
    return {};
}
// Small, timestamp-locked motion for grouped words. The word onset is
// authoritative even at a seek or low frame rate; no delayed vocal clock.
struct WordMotion{float scale=1.f,lift=0.f,settled=1.f;};
inline WordMotion timedWord(float position,int start,int end,int entrance,int strength){
    const float s=unit(float(strength)*.01f);
    const float duration=float(std::max(1,end-start));
    const float age=std::max(0.f,position-float(start));
    const float window=std::clamp(duration*.65f,60.f,210.f);
    const float p=unit(age/window),remain=1.f-smooth(p);
    const float bounce=std::sin(p*3.14159265f);
    WordMotion out;
    if(entrance==1){out.scale=1.f+s*(-.12f*remain+.09f*bounce);out.lift=-.06f*s*remain;}
    else if(entrance==2){out.scale=1.f-.12f*s*std::exp(-4.f*p)*std::cos(p*10.f)*(1.f-p);out.lift=-.08f*s*remain;}
    else if(entrance==3||entrance==4)out.lift=-.12f*s*remain;
    else out.scale=1.f-.05f*s*remain;
    // Smoothly settle brightness after a vocal ends, never at an abrupt threshold.
    out.settled=1.f-.16f*smooth((position-float(end))/160.f);
    return out;
}
struct VocalExpression {float scale=1.f,lift=0.f,glow=0.f;};
inline VocalExpression expression(float position,int start,int end,float strength,float energy){
    if(position<float(start)||end<=start)return {};
    const float duration=float(end-start),age=position-float(start);
    const float attack=std::clamp(duration*.25f,55.f,160.f);
    const float release=1.f-smooth((position-float(end))/240.f);
    const float gate=smooth(age/attack)*release;
    const float quick=std::sin(unit(age/std::clamp(duration*.85f,100.f,320.f))*3.14159265f);
    const float sustained=unit((duration-220.f)/900.f);
    const float s=unit(strength)*(.75f+.25f*unit(energy));
    return {1.f+s*release*(.08f*quick+.055f*sustained*gate),s*gate*(.045f*sustained+.018f*std::sin(age*.009f)),s*gate*(.28f+.42f*sustained)};
}
inline bool groupVisible(Style style,float ageMs,unsigned group,int speedPercent){
    if(style!=Style::Typewriter&&style!=Style::Wave)return true;
    return std::max(0.f,ageMs)*float(std::clamp(speedPercent,50,200))*.01f>=float(group)*(style==Style::Typewriter?125.f:85.f);
}
// Layered motion is independent of the old style IDs and source timing.
inline Motion layered(int entrance,int idle,float ageMs,int entranceMs,int idleMs,
                      int entranceStrength,int idleStrength,int part,float beat){
    const float age=std::max(0.f,ageMs),p=unit(age/float(std::clamp(entranceMs,100,1600)));
    const float es=float(std::clamp(entranceStrength,0,100))*.01f;
    const float is=float(std::clamp(idleStrength,0,100))*.01f;
    const float ease=smooth(p),remain=1.f-ease;
    const float sign=part%2?1.f:-1.f;
    Motion m;
    switch(entrance){
      case 0:m.alpha=.03f+.97f*ease;break; // fade
      case 1:m.alpha=.08f+.92f*smooth(p*3.f);m.scale=1.f+es*(-.62f*remain+.30f*std::sin(p*3.14159265f));break;
      case 2:m.alpha=.08f+.92f*smooth(p*2.f);m.scale=1.f-.55f*es*std::exp(-4.f*p)*std::cos(p*11.f)*(1.f-p);m.lift=-.22f*es*remain;break;
      case 3:m.alpha=.03f+.97f*ease;m.lateral=sign*.36f*es*remain;break;
      case 4:m.alpha=.03f+.97f*ease;m.lift=-.30f*es*remain;break;
      case 5:m.alpha=1.f;break; // glyph-level reveal
    }
    const float t=std::max(0.f,age-float(entranceMs))*6.2831853f/float(std::clamp(idleMs,250,5000));
    const float blend=smooth((age-float(entranceMs))/250.f);
    switch(idle){
      case 1:m.lift+=.15f*is*blend*std::sin(t+float(part)*.45f);m.lateral+=.035f*is*blend*std::sin(t*.5f+float(part)*.3f);break;
      case 2:m.tilt+=.09f*is*blend*std::sin(t+float(part)*.65f);m.lift+=.075f*is*blend*std::sin(t+float(part)*.65f);break;
      case 3:m.scale*=1.f+.085f*is*blend*std::sin(t);break;
      case 4:m.scale*=1.f+is*blend*(.035f*std::sin(t)+.14f*unit(beat));break;
    }
    return m;
}
inline Motion layeredExit(int style,float progress,int strength,int part){
    const float p=smooth(progress),s=float(std::clamp(strength,0,100))*.01f;
    Motion m;m.alpha=1.f-p;
    switch(style){
      case 1:m.lift=.38f*s*p;break; // Drift
      case 2:m.scale=1.f-.65f*s*p;break;
      case 3:m.scale=1.f+.12f*s*p;break; // individual pixel dissolve applied in renderer
      case 4:m.lateral=(part%2?1.f:-1.f)*.37f*s*p;m.tilt=.12f*s*p;break;
    }
    return m;
}
inline int directorBand(float energy){return !std::isfinite(energy)?1:energy<.28f?0:energy>.68f?2:1;}
inline int directorBand(float energy,int previous){
    // Hysteresis keeps near-threshold phrases from flipping styles.
    if(previous==0&&energy<.34f)return 0;
    if(previous==2&&energy>.59f)return 2;
    return directorBand(energy);
}
struct Direction{int entrance,idle,exit,entranceMs,idleMs;float impact;};
inline Direction direction(int band,int stage){
    if(stage==3)return {0,1,3,700,3000,.15f};
    if(stage==2)return {0,band==2?4:2,1,500,1500,.55f};
    if(band==0)return {0,1,1,650,2800,.25f};
    if(band==2)return {1,4,2,300,1100,1.f};
    return {2,3,0,480,1900,.55f};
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
