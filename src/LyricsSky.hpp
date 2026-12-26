#pragma once
// Beta12 Sky Lyrics pure helpers: Sky Horizon topology, per-letter karaoke
// fill, staggered spring entrances, hopping note, intensity profiles,
// optional thin background darkness and speed-aware readability. No
// Minecraft state; every function is deterministic and smoke-testable.
#include <algorithm>
#include <cmath>
namespace lm_lyrics_sky {
inline float clamp01(float v){return std::clamp(v,0.f,1.f);}
inline float smooth(float v){v=clamp01(v);return v*v*(3.f-2.f*v);}
// Stepped horizon: words climb a shallow stair toward the centre-right,
// varied scale, depth receding with height. x in [-.40,.40], y above the
// crosshair band so gameplay centre stays clear.
struct SkySlot{float x=0,y=0,z=0,scale=1;};
inline SkySlot slot(int index,int count){
    const int n=std::max(1,count),i=std::clamp(index,0,n-1);
    const float u=n==1?.5f:float(i)/float(n-1);
    SkySlot s;
    s.x=-.40f+.80f*u;
    const float step=std::floor(u*4.f)/4.f; // four visible terraces
    s.y=.14f+.16f*step+.05f*std::sin(u*3.14159265f);
    s.z=.10f*step+.04f*std::sin(float(i)*1.7f);
    s.scale=.82f+.36f*std::sin(u*3.14159265f)+.06f*std::sin(float(i)*2.39996f);
    return s;
}
inline bool crosshairClear(const SkySlot& s){return s.y>.10f||std::abs(s.x)>.18f;}
// Per-letter karaoke fill inside the active word: 0 pending, 1 sung.
// letterFrac is the letter centre within the word (0..1).
inline float letterFill(float wordProgress,float letterFrac){
    return smooth((clamp01(wordProgress)*1.15f-clamp01(letterFrac))/.12f);
}
inline float wordProgress(float positionMs,int startMs,int endMs){
    if(endMs<=startMs)return positionMs>=startMs?1.f:0.f;
    return clamp01((positionMs-float(startMs))/float(endMs-startMs));
}
// Staggered spring entrance: delay grows with index, settle overshoots
// slightly (pop-settle 80 -> 110 -> 100 percent in scale terms).
inline float springDelayMs(int index,float lineMs){
    return float(std::clamp(index,0,15))*std::clamp(lineMs*.018f,14.f,42.f);
}
inline float springScale(float ageMs,int index,float lineMs){
    const float t=(ageMs-springDelayMs(index,lineMs))/std::clamp(lineMs*.16f,180.f,420.f);
    if(t<=0.f)return .80f;
    if(t>=1.f)return 1.f;
    const float e=1.f-std::exp(-3.2f*t)*std::cos(5.2f*t);
    return .80f+.20f*std::clamp(e,0.f,1.12f);
}
inline float springAlpha(float ageMs,int index,float lineMs){
    return smooth((ageMs-springDelayMs(index,lineMs))/std::clamp(lineMs*.10f,120.f,300.f));
}
// Hopping note: parabolic hop between active word centres.
struct Hop{float x=0,lift=0,alpha=0;};
inline Hop hop(float fromX,float toX,float progress){
    const float p=clamp01(progress);
    Hop h;h.x=fromX+(toX-fromX)*p;
    h.lift=std::sin(p*3.14159265f);
    h.alpha=std::sin(std::min(1.f,p*1.15f)*3.14159265f);
    return h;
}
// Intensity profiles wrapping existing effects. preset: 0 Chill,
// 1 Normal, 2 Hype, 3 Dreamy, 4 Minimal, 5 Custom (neutral).
struct Intensity{float motion=1,fx=1,shake=0,split=0,sparkle=0,hop=1;};
inline Intensity intensity(int preset){
    switch(std::clamp(preset,0,5)){
        case 0:return {.45f,.40f,0.f,0.f,0.f,.5f};
        case 1:return {1.f,1.f,.15f,0.f,.3f,1.f};
        case 2:return {1.35f,1.45f,.8f,1.f,1.f,1.25f};
        case 3:return {.65f,.85f,0.f,0.f,.5f,.75f};
        case 4:return {.25f,.10f,0.f,0.f,0.f,0.f};
        default:return {};
    }
}
// Optional thin gradient darkness behind lyrics (default 0 = off).
// Returns peak alpha; never a flat box (caller gradients the edges).
inline float darknessAlpha(int percent){return std::clamp(percent,0,40)*.01f*.55f;}
// Speed-aware readability: fade non-active context at high speed,
// keep the active line readable.
inline float speedFade(float speed,bool active){
    const float t=smooth((speed-6.f)/18.f);
    return active?1.f-.18f*t:1.f-.55f*t;
}
// Instrumental treatment: floating note bob + title return weight.
inline float instrumentalBob(float ageSec){return std::sin(ageSec*1.9f)*.5f+.5f;}
inline float titleReturn(float gapMs){return smooth((gapMs-2500.f)/2500.f);}
}
