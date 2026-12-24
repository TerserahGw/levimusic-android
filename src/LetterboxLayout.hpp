#pragma once
// Pure layout/animation math for the Beta13 dynamic letterbox (Ana's rules):
//  - Bars are SOLID black. No gradient, feather or album tint (Beta12's
//    feather is gone): solidBars() emits exactly two opaque black rects.
//  - Bars narrow/widen with the song (instrumental/quiet narrow,
//    vocal/chorus wide) with slow cinematic easing.
//  - Lyric size AND position are FIXED: the layout below takes no bar
//    height input at all, so font/baselines cannot move as bars move.
//    Font derives from screen height + cineLetterSize only; the stack is
//    bottom-anchored at a fixed pad above the duration bar. The bar
//    target instead guarantees a minimum height that fits the stack.
// No draw commands, threads or platform state live here: LyraCinematic's
// overlay worker feeds plain numbers in and turns results into commands,
// so this header is host-testable (tests/letterbox_dynamic_smoke.cpp).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace lyra_letterbox {

inline float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
inline float finiteOr(float v,float fallback){return std::isfinite(v)?v:fallback;}

// ---- Solid black bars --------------------------------------------------------
constexpr uint32_t SolidBarColor=0xff000000u;
struct BarRect{float x=0,y=0,w=0,h=0;uint32_t color=SolidBarColor;};
// Exactly two rects (top, bottom), opaque black, hard edge. There is no
// feather/gradient/tint layer by construction.
inline std::array<BarRect,2> solidBars(float width,float height,float barsPx){
    std::array<BarRect,2> out{};
    if(!(width>0.f)||!(height>0.f)||!std::isfinite(barsPx))return out;
    const float h=std::clamp(barsPx,0.f,height*.5f);
    out[0]={0.f,0.f,width,h,SolidBarColor};
    out[1]={0.f,height-h,width,h,SolidBarColor};
    return out;
}

// ---- Fixed lyric layout ------------------------------------------------------
// Font from screen height + cineLetterSize ONLY. The width cap is a pure
// overflow guard for a line that would otherwise clip off-screen (the
// publisher already wraps long lines); it never depends on bar height.
inline float lyricFont(float height,int letterSize){
    if(!(height>0.f)||!std::isfinite(height))return 0.f;
    return height*.034f*std::clamp(letterSize,50,150)*.01f;
}
struct LyricInput{
    float width=0,height=0;
    bool split=false;      // two main lines
    bool reading=false;    // romanization present
    int letterSize=100;    // cineLetterSize 50..150
    int romanSize=75;      // cineLetterRoman 40..100
    float lineWidth=0,line2Width=0,readingWidth=0; // em (width at font 1)
};
struct LyricLayout{
    float font=0,romanFont=0;
    float lineY=0,line2Y=0,romanY=0; // baselines, absolute, bar-independent
    float stackTop=0,stackHeight=0,bottomPad=0;
    float needPx=0; // minimum bar height that contains the whole stack
};
inline LyricLayout lyricLayout(const LyricInput& in){
    LyricLayout out;
    if(!(in.width>0.f)||!(in.height>0.f))return out;
    const float romanRatio=std::clamp(in.romanSize,40,100)*.01f;
    float font=lyricFont(in.height,in.letterSize);
    const float widest=std::max({.1f,finiteOr(in.lineWidth,0.f),finiteOr(in.line2Width,0.f)});
    font=std::min(font,in.width*.92f/widest);
    if(!(font>0.f)||!std::isfinite(font))return LyricLayout{};
    out.font=font;
    out.romanFont=in.reading?std::min(font*romanRatio,in.width*.92f/std::max(.1f,finiteOr(in.readingWidth,0.f))):0.f;
    const float mainH=font*(in.split?2.14f:1.f); // two lines + .14 gap
    const float romanH=in.reading?.18f*font+out.romanFont:0.f;
    out.stackHeight=mainH+romanH;
    // Fixed pad above the screen bottom: clears the duration bar/dot
    // assembly (~12px at 1080p) with air to spare.
    out.bottomPad=std::max(10.f,in.height*.014f);
    out.stackTop=in.height-out.bottomPad-out.stackHeight;
    out.lineY=out.stackTop+font*.82f;
    out.line2Y=out.lineY+font*1.14f;
    out.romanY=out.stackTop+mainH+.18f*font+out.romanFont*.82f;
    // Bar must also leave a small pad above the stack.
    out.needPx=out.stackHeight+out.bottomPad+in.height*.008f;
    return out;
}
// How much of the lyric the current bar height covers, for entry/exit
// sync: the lyric fades in as the growing bar reaches it (ratio tracks
// letterboxAmount) and back out as the bar shrinks away. Steady state
// bars >= needPx, so this is 1; while the easer widens for a split line
// it only dips gently instead of hiding the lyric.
inline float lyricCoverage(float barsPx,float needPx){
    if(!(needPx>0.f))return 1.f;
    const float t=unit(finiteOr(barsPx,0.f)/needPx);
    return t*t*(3.f-2.f*t);
}

// ---- Dynamic bar target ------------------------------------------------------
// Percent of screen height per edge. Bounds: never below 3% (or the lyric
// need), never above 17% (only reached when a large letter size + split +
// romanization demands it). cineBarSize stays the user's base size.
constexpr float BarMinPct=3.f,BarMaxPct=17.f;
struct BarInput{
    float basePct=9.f;     // cineBarSize 3..15
    bool dynamic=true;     // cineDynamicBars
    bool hasLyric=false;   // a letterbox lyric is on screen
    bool vocal=false;
    float energy=0,density=0,textLoad=0,anticipation=0; // 0..1, smoothed
    bool split=false,reading=false;
    float lineWidthEm=0;   // main line width, for short-line slimming
    float needPct=0;       // lyricLayout().needPx as % of height
};
inline float barTargetPct(const BarInput& in){
    const float base=std::clamp(finiteOr(in.basePct,9.f),BarMinPct,15.f);
    const float need=in.hasLyric?std::clamp(finiteOr(in.needPct,0.f),0.f,BarMaxPct):0.f;
    if(!in.dynamic)return std::clamp(std::max(base,need),BarMinPct,BarMaxPct);
    float pct;
    if(in.vocal||in.hasLyric){
        // Quiet vocal sits a touch under base; chorus (energy+density+
        // text load) opens the bars up. No single signal can flicker it:
        // inputs arrive smoothed and the easer below is slow.
        pct=base*(.92f+.28f*unit(in.energy)+.18f*unit(in.density)+.12f*unit(in.textLoad));
        if(in.split&&in.reading)pct*=1.06f;       // two lines + romanization: slightly wider
        else if(in.split||in.reading)pct*=1.03f;
        if(in.hasLyric&&!in.split&&!in.reading&&in.lineWidthEm>0.f&&in.lineWidthEm<=7.f)pct*=.88f; // short single line: slimmer
    }else{
        // Instrumental/quiet: narrow, opening a little with energy and
        // pre-widening as the next vocal line approaches (anticipation
        // ramps over the last ~1.8s of the gap, so this stays smooth).
        pct=base*(.52f+.18f*unit(in.energy)+.25f*unit(in.anticipation));
    }
    pct=std::max(pct,need); // lyric always fits inside the bar
    const float floorPct=std::max({BarMinPct,base*.45f,need});
    return std::clamp(pct,floorPct,BarMaxPct);
}

// Slow cinematic easing: exponential approach (tau 900ms widening, 1400ms
// narrowing -- bars relax shut slower than they open) plus a hard rate cap
// so even a target flip (verse -> chorus -> instrumental) can never jump
// or beat-flicker. At 25ms steps the largest possible move is ~0.06
// percentage points (~0.7px at 1080p).
struct BarEaser{
    float pct=-1.f,target=0.f;
    void reset(float basePct){pct=target=std::clamp(finiteOr(basePct,9.f),BarMinPct,BarMaxPct);}
    float update(float wanted,float dtMs){
        wanted=std::clamp(finiteOr(wanted,pct<0.f?9.f:pct),BarMinPct,BarMaxPct);
        if(pct<0.f){reset(wanted);return pct;}
        target=wanted;
        const float dt=std::clamp(finiteOr(dtMs,0.f),0.f,100.f);
        if(dt<=0.f||wanted==pct)return pct;
        const bool widen=wanted>pct;
        const float tau=widen?900.f:1400.f;
        float step=(wanted-pct)*(1.f-std::exp(-dt/tau));
        const float maxStep=(widen?2.5f:1.6f)*dt*.001f; // pct-points per second cap
        step=std::clamp(step,-maxStep,maxStep);
        pct+=step;
        return pct;
    }
};

// Optional beat breath (cineBarBreath, default off): a tiny displayed-only
// offset on top of the eased size; never feeds back into the easer, so
// toggling it cannot make the bars drift. Amplitude <=0.12 pct-points
// (~1.3px at 1080p).
constexpr float BreathMaxPct=.12f;
inline float breathStep(float current,float pulse,float dtMs){
    const float dt=std::clamp(finiteOr(dtMs,0.f),0.f,100.f);
    const float a=1.f-std::exp(-dt/160.f);
    return std::clamp(finiteOr(current,0.f)+(unit(pulse)-finiteOr(current,0.f))*a,0.f,1.f);
}
inline float breathOffsetPct(float smoothedPulse,bool enabled){
    return enabled?BreathMaxPct*unit(smoothedPulse):0.f;
}

// ---- Duration bar ------------------------------------------------------------
// Thin progress line at the very bottom edge of the letterbox with a small
// position dot riding it. Geometry is bar-independent (fixed to the screen
// bottom, under the lyric pad). nearEnd ramps 0..1 over the last 10s for
// the subtle dot pulse/brighten cue.
struct DurationBar{
    bool visible=false;
    float trackX=0,trackY=0,trackW=0,trackH=0,fillW=0;
    float dotX=0,dotY=0,dotR=0; // dotY is the dot centre
    float progress=0,nearEnd=0;
};
inline DurationBar durationBar(float width,float height,float elapsedMs,float durationMs){
    DurationBar out;
    if(!(width>0.f)||!(height>0.f)||!(durationMs>0.f)||!std::isfinite(elapsedMs)||!std::isfinite(durationMs))return out;
    out.visible=true;
    out.progress=unit(elapsedMs/durationMs);
    const float remaining=durationMs-std::clamp(elapsedMs,0.f,durationMs);
    out.nearEnd=durationMs>10000.f?unit(1.f-remaining/10000.f):0.f;
    const float margin=width*.035f;
    out.trackX=margin;
    out.trackW=std::max(0.f,width-2.f*margin);
    out.trackH=std::max(2.f,height*.0035f);
    out.dotR=std::max(3.5f,height*.0045f);
    out.dotY=height-out.dotR-2.f; // whole dot stays on screen, at the edge
    out.trackY=out.dotY-out.trackH*.5f;
    out.fillW=out.trackW*out.progress;
    out.dotX=std::clamp(out.trackX+out.fillW,out.dotR+1.f,std::max(out.dotR+1.f,width-out.dotR-1.f));
    return out;
}
// Smooths the published progress (publisher updates + 100ms projection in
// currentCue) so the dot glides instead of stepping; snaps on seek/track
// change (a jump too large to be playback).
inline float smoothProgress(float current,float wanted,float dtMs){
    wanted=unit(wanted);
    if(!(current>=0.f)||!std::isfinite(current)||std::abs(wanted-current)>.02f)return wanted;
    const float dt=std::clamp(finiteOr(dtMs,0.f),0.f,100.f);
    return unit(current+(wanted-current)*(1.f-std::exp(-dt/120.f)));
}

} // namespace lyra_letterbox
