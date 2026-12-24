#pragma once
// Pure layout/animation math for the cinematic letterbox lyrics overlay.
// No draw commands, threads or platform state live here: LyraCinematic's
// overlay worker feeds plain numbers in and turns the results into
// RectFilled/Text commands, so this header is host-testable as-is
// (tests/letterbox_lyrics_smoke.cpp).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace lyra_letterbox {

inline float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
inline float smooth01(float t){t=unit(t);return t*t*(3.f-2.f*t);}
inline float easeOutCubic(float t){t=unit(t);const float u=1.f-t;return 1.f-u*u*u;}

// ---- Album-tinted near-black bars -------------------------------------------
// Mix a palette colour down to a near-black tint. The floor keeps the bar
// from going pure 0x000000 even with no palette yet (rgb==0 -> 6,6,6), and
// the gain caps even a white cover at a dark tinted grey.
inline uint32_t tintedBarRgb(uint32_t rgb,bool ultra){
    const float gain=ultra?.22f:.16f;
    uint32_t out=0;
    for(unsigned shift:{0u,8u,16u}){
        const float ch=float((rgb>>shift)&255u);
        out|=uint32_t(std::lround(6.f+ch*gain))<<shift;
    }
    return out;
}
// Karaoke accent: palette colour lifted toward white so it stays readable
// on the tinted bar; `pulse` (beat onset 0..1) brightens it further.
inline uint32_t accentRgb(uint32_t rgb,float pulse,bool ultra){
    const float lift=std::clamp((ultra?.42f:.34f)+unit(pulse)*(ultra?.38f:.16f),0.f,.85f);
    uint32_t out=0;
    for(unsigned shift:{0u,8u,16u}){
        const float ch=float((rgb>>shift)&255u);
        out|=uint32_t(std::lround(ch+(255.f-ch)*lift))<<shift;
    }
    return out;
}

// ---- Gradient bar profile ----------------------------------------------------
// A bar is a solid tinted core at the screen edge plus a stepped gradient
// zone that runs through the rest of the nominal bar height and feathers
// past it into the scene, so there is no hard black edge. `solid` and
// `gradient` are measured from the screen edge; total reach is
// bars+feather. Ultra (globalVisualQuality==4, read in the worker via the
// visual-budget quality) gets a deeper feather and finer steps.
struct BarProfile{
    float solid=0,gradient=0,feather=0,coreAlpha=0;
    int steps=0;
};
inline BarProfile barProfile(float bars,bool ultra){
    BarProfile p;
    if(!(bars>0.f)||!std::isfinite(bars))return p;
    p.feather=bars*(ultra?.70f:.45f);
    p.solid=bars*(ultra?.50f:.55f);
    p.gradient=(bars-p.solid)+p.feather;
    p.coreAlpha=ultra?.98f:.96f;
    p.steps=ultra?10:6;
    return p;
}
struct BarSlice{float fromEdge=0,height=0,alpha=0;};
// Slice i of the gradient zone (i==0 touches the solid core). Alpha falls
// smoothly from just under coreAlpha to ~0 at the feather tip.
inline BarSlice barSlice(const BarProfile& p,int i){
    BarSlice s;
    if(p.steps<=0||p.gradient<=0.f||i<0||i>=p.steps)return s;
    const float h=p.gradient/float(p.steps);
    s.fromEdge=p.solid+h*float(i);
    s.height=h+.5f; // slight overlap avoids hairline seams between steps
    const float mid=(float(i)+.5f)/float(p.steps);
    s.alpha=p.coreAlpha*(1.f-smooth01(mid));
    return s;
}

// ---- Bottom-bar subtitle layout ----------------------------------------------
// Main lyric sits in the BOTTOM bar, film-subtitle style, with the
// romanization beneath it. The stack is bottom-anchored and may rise into
// the gradient feather (text carries a shadow), which is what frees the
// font from being locked to the bar height: the desired size also tracks
// screen height, and the cap is the stack fitting bars+feather, not bars
// alone. Widths are in em units (width at font size 1), as published in
// LetterCue. Baselines follow the overlay's existing convention
// (baseline ~= textTop + font*0.82).
struct LayoutInput{
    float width=0,height=0,bars=0;
    bool split=false;      // two main lines
    bool reading=false;    // romanization present
    int letterSize=100;    // cineLetterSize 50..150
    int romanSize=75;      // cineLetterRoman 40..100
    float lineWidth=0,line2Width=0,readingWidth=0; // em
    bool ultra=false;
};
struct Layout{
    float font=0,romanFont=0;
    float lineY=0,line2Y=0,romanY=0; // baselines, absolute
    float stackTop=0,stackHeight=0;
};
inline Layout layout(const LayoutInput& in){
    Layout out;
    if(!(in.width>0.f)||!(in.height>0.f)||!(in.bars>0.f))return out;
    const float sizeScale=std::clamp(in.letterSize,50,150)*.01f;
    const float romanRatio=std::clamp(in.romanSize,40,100)*.01f;
    const float feather=barProfile(in.bars,in.ultra).feather;
    // Stack height per unit of main font: lines + gaps + romanization.
    const float lines=in.split?2.14f:1.f;               // 2 lines + .14 gap
    const float stackPerFont=lines+(in.reading?.18f+romanRatio:0.f);
    const float pad=std::clamp(in.bars*.10f,4.f,in.height*.012f);
    float desired=std::max(in.bars*(in.split?.52f:.92f),in.height*.040f)*sizeScale;
    const float stackCap=(in.bars+feather*1.15f-pad)/stackPerFont;
    const float widthCap=in.width*.92f/std::max({.1f,in.lineWidth,in.line2Width});
    out.font=std::min({desired,stackCap,widthCap,in.height*.075f});
    if(!(out.font>0.f)||!std::isfinite(out.font))return Layout{};
    out.romanFont=in.reading?std::min({out.font*romanRatio,in.width*.92f/std::max(.1f,in.readingWidth),in.bars*.62f}):0.f;
    const float mainH=out.font*lines;
    const float romanH=in.reading?.18f*out.font+out.romanFont:0.f;
    out.stackHeight=mainH+romanH;
    out.stackTop=in.height-pad-out.stackHeight;
    out.lineY=out.stackTop+out.font*.82f;
    out.line2Y=out.lineY+out.font*1.14f;
    out.romanY=out.stackTop+mainH+.18f*out.font+out.romanFont*.82f;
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
// clean. Envelope: fade in, hold, fade out.
constexpr float TitleMs=4200.f;
inline float titleAlpha(float ageMs){
    if(!(ageMs>=0.f)||ageMs>=TitleMs)return 0.f;
    return smooth01(ageMs/300.f)*(1.f-smooth01((ageMs-(TitleMs-900.f))/900.f));
}
inline float titleFont(float bars,float height,float titleWidthEm){
    if(!(bars>0.f)||!(height>0.f))return 0.f;
    return std::min({bars*.34f,height*.024f,height*.86f/std::max(.1f,titleWidthEm)});
}

} // namespace lyra_letterbox
