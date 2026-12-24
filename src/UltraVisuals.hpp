#pragma once
// Beta12 native Ultra upgrades: pure, deterministic helpers shared by the
// compact HUD (LeviMusic.cpp), the 3D lyric pass and the environment pass
// (WorldLyrics3D.hpp). Everything here is gated on the global visual
// quality mode being Ultra (4); below Ultra callers must not apply any of
// it, so existing rendering is byte-for-byte unchanged.
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace lyra_ultra {
inline bool enabled(int globalVisualQuality){return globalVisualQuality==4;}
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
inline float smooth(float x){x=unit(x);return x*x*(3.f-2.f*x);}

// Restrained spring for HUD enter/exit: one small overshoot, settles at 1.
// spring(0)=0 and spring(1)=1 exactly so end states match the static HUD.
inline float spring(float t){
    t=unit(t);
    if(t>=1.f)return 1.f;
    const float v=1.f-std::exp(-6.5f*t)*std::cos(9.5f*t);
    return std::clamp(v,0.f,1.12f);
}
// Attack/release envelope with a hard slew limit: a one-frame spectrum
// spike can never flash the HUD cover or the lyric breathing (no flicker).
struct Envelope{
    float value=0.f;
    float step(float target,float dt){
        dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
        target=unit(target);
        const float tau=target>value?.07f:.38f;
        float next=value+(target-value)*(1.f-std::exp(-dt/tau));
        const float maxDelta=dt*5.f; // at most 5 units/second of travel
        next=value+std::clamp(next-value,-maxDelta,maxDelta);
        value=unit(next);
        return value;
    }
};
// Progress-bar shimmer: a soft highlight band flowing along the fill.
inline float shimmerCenter(float seconds){
    const float x=seconds*.32f;
    return x-std::floor(x);
}
inline float shimmerAlpha(float x01,float center){
    const float d=std::abs(unit(x01)-unit(center));
    const float wrapped=std::min(d,1.f-d);
    return smooth(1.f-wrapped/.16f);
}
// Track-change cover flip approximation (draw commands have no 3D
// transform): horizontal squash through edge-on at the midpoint.
inline float flipScale(float t){
    t=unit(t);
    if(t>=1.f)return 1.f;
    return std::max(.12f,std::abs(std::cos(3.14159265f*t)));
}
// Gradual per-word glow / line slide curves.
inline float wordGlow(float progress){return smooth(progress);}
inline float slideOffset(float phase,float distance){return (1.f-smooth(phase))*distance;}
// Per-word karaoke emphasis (emphasis is the already-smoothed 0..1 word
// weight): rise in glyph cells, extra scale, extra glow opacity.
inline float karaokeRise(float emphasis){return 2.4f*unit(emphasis);}
inline float karaokeScale(float emphasis){return 1.f+.10f*unit(emphasis);}
inline float karaokeGlow(float emphasis){return 1.f+.85f*unit(emphasis);}
// Line-transition morph: entering lines grow from .955, leaving lines
// shrink to .945 while their directional-blur trail stretches.
inline float morphScale(bool leaving,float progress){
    const float p=smooth(progress);
    return leaving?1.f-.055f*p:.955f+.045f*p;
}
inline float blurStretch(bool leaving,float progress){
    return leaving?1.f+1.6f*smooth(progress):1.f;
}
// Bass breathing from an enveloped bass value: slow swell, never a jump.
inline float bassBreath(float enveloped,float seconds){
    return 1.f+.034f*unit(enveloped)*(.65f+.35f*std::sin(seconds*1.9f));
}
// Higher glyph raster tier at Ultra (existing hdTier knob: 0=60em,
// 1=72em, 2=80em, Ultra adds 3=96em). Lyric quality is the last thing
// the frame-pressure guard gives up.
inline int rasterTier(int pressure){
    return pressure>=2?1:pressure==1?2:3;
}

// Frame-pressure guard. Order of sacrifice is deliberate: companion
// particles and blur/fog layers go first, then the extra particle
// budget, and only at sustained pressure 2 does anything lyric-side
// (raster tier) step down -- and even then only to tier 1.
struct Guard{
    float particleScale=1.f; // multiplier on Ultra particle budgets
    int blurLayers=0;        // extra glow/blur layers beyond base (0..3)
    int fogLayers=0;         // extra slow fog layers (0..1 beyond base)
    bool companion=false;    // companion lyric particles / trail echo
    int raster=0;            // Ultra glyph raster tier
};
inline Guard guard(bool ultra,int pressure,float frameMs){
    if(!ultra)return Guard{};
    pressure=std::clamp(pressure,0,2);
    if(!std::isfinite(frameMs))frameMs=16.7f;
    if(pressure>=2||frameMs>=45.f)
        return Guard{1.f,1,0,false,rasterTier(2)};
    if(pressure==1||frameMs>=32.f)
        return Guard{1.2f,2,1,true,rasterTier(1)};
    return Guard{1.5f,3,1,true,rasterTier(0)};
}
// Environment particle budget at Ultra, bounded by the fixed slot cap
// (newEnvP has 160 slots per environment). Below Ultra: unchanged.
inline int envParticleWant(int want,bool ultra,const Guard& g,int cap){
    if(!ultra||want<=0)return want;
    return std::clamp(int(float(want)*g.particleScale+.5f),want,std::max(want,cap));
}
// Ambient field particle budget at Ultra, bounded by the particle array.
inline int ambientParticleWant(int count,bool ultra,const Guard& g,int cap){
    if(!ultra||count<=0)return count;
    return std::clamp(int(float(count)*(1.f+.35f*(g.particleScale-1.f)/.5f)+.5f),
                       count,std::max(count,cap));
}
// Depth layers for environment particles: near layer bigger/brighter,
// far layer smaller/dimmer, so the field reads with parallax depth.
inline int depthLayer(int index){return ((index%3)+3)%3;}
inline float layerScale(int layer){return layer==0?1.18f:layer==1?1.f:.78f;}
inline float layerAlpha(int layer){return layer==0?1.f:layer==1?.82f:.58f;}
inline float layerDepth(int layer){return layer==0?-.9f:layer==1?0.f:1.1f;}
// Stronger beat ring / colour reaction at Ultra (guard trims the ring
// echo first via companion=false).
inline float ringGain(bool ultra){return ultra?1.5f:1.f;}
inline float colorGain(bool ultra){return ultra?1.4f:1.f;}
} // namespace lyra_ultra
