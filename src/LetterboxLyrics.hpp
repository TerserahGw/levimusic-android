#pragma once
// Pure animation/accent math for the cinematic letterbox lyrics overlay.
// Bar geometry, fixed lyric layout and the duration bar live in
// LetterboxLayout.hpp (Beta13: solid black bars, no Beta12 gradient
// feather or album tint). Host-testable as-is
// (tests/letterbox_lyrics_smoke.cpp).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "LetterboxLayout.hpp"

namespace lyra_letterbox {

inline float smooth01(float t){t=unit(t);return t*t*(3.f-2.f*t);}
inline float easeOutCubic(float t){t=unit(t);const float u=1.f-t;return 1.f-u*u*u;}

// Karaoke accent: palette colour lifted toward white so it stays readable
// on the solid black bar; `pulse` (beat onset 0..1) brightens it further.
// (The bars themselves are always 0xff000000 -- see solidBars().)
inline uint32_t accentRgb(uint32_t rgb,float pulse,bool ultra){
    const float lift=std::clamp((ultra?.42f:.34f)+unit(pulse)*(ultra?.38f:.16f),0.f,.85f);
    uint32_t out=0;
    for(unsigned shift:{0u,8u,16u}){
        const float ch=float((rgb>>shift)&255u);
        out|=uint32_t(std::lround(ch+(255.f-ch)*lift))<<shift;
    }
    return out;
}

// ---- Line enter/exit animation -----------------------------------------------
// Driven by the worker's 25ms loop from cue-identity change timestamps.
constexpr float EnterMs=280.f,ExitMs=240.f;
struct Anim{float alpha=0,rise=0;}; // rise: 1 = fully dropped, 0 = settled
inline Anim enterAnim(float ageMs){
    const float t=easeOutCubic(ageMs/EnterMs);
    return {t,1.f-t};
}
inline Anim exitAnim(float ageMs){
    const float t=smooth01(ageMs/ExitMs);
    return {1.f-t,t*.4f}; // fades while sinking slightly
}
inline bool animating(float ageMs,float spanMs){return ageMs>=0.f&&ageMs<spanMs;}

// ---- Top-bar track title ------------------------------------------------------
// Shown briefly after a track-change card finishes; the top bar is otherwise
// clean. Envelope: fade in, hold, fade out. Like the lyric, size and
// position are fixed from screen height only -- they never track the
// moving bar height. titleNeedPx is the bar height that contains it; the
// worker gates visibility on that instead of resizing the title.
constexpr float TitleMs=4200.f;
inline float titleAlpha(float ageMs){
    if(!(ageMs>=0.f)||ageMs>=TitleMs)return 0.f;
    return smooth01(ageMs/300.f)*(1.f-smooth01((ageMs-(TitleMs-900.f))/900.f));
}
inline float titleFont(float height,float titleWidthEm){
    if(!(height>0.f)||!std::isfinite(height))return 0.f;
    return std::min(height*.022f,height*.86f/std::max(.1f,finiteOr(titleWidthEm,1.f)));
}
inline float titleBaseline(float height){return height>0.f?height*.034f:0.f;}
inline float titleNeedPx(float height){return height>0.f?height*.045f:0.f;}

} // namespace lyra_letterbox
