#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>
namespace lm_lyrics_fx {
using Color=std::array<float,3>;
inline constexpr Color white{1,1,1};
inline constexpr std::array<Color,9> customColors{{
    {1,1,1},{.96f,.56f,.81f},{.61f,.53f,1},{.36f,.82f,1},
    {.42f,1,.77f},{1,.77f,.36f},{1,.43f,.43f},{.72f,.8f,1},{.88f,.95f,.56f}}};
inline Color mix(Color a,Color b,float t){
    t=std::clamp(t,0.f,1.f);
    for(size_t i=0;i<3;++i)a[i]+=(b[i]-a[i])*t;
    return a;
}
inline Color fromArgb(uint32_t v){
    return {float((v>>16)&255)/255.f,float((v>>8)&255)/255.f,float(v&255)/255.f};
}
inline Color colorChoice(int i){return customColors[size_t(std::clamp(i,0,8))];}
inline float gradient(float x,float y,float width,int direction){
    const float horizontal=std::clamp(x/std::max(width,1.f)+.5f,0.f,1.f);
    const float vertical=std::clamp(.5f-y/40.f,0.f,1.f);
    return direction==1?vertical:direction==2?(horizontal+vertical)*.5f:horizontal;
}
inline Color rainbow(float h){
    h-=std::floor(h);
    auto channel=[&](float offset){
        float v=h+offset;v-=std::floor(v);
        return .34f+.66f*std::clamp(std::abs(v*6.f-3.f)-1.f,0.f,1.f);
    };
    return {channel(0),channel(2.f/3.f),channel(1.f/3.f)};
}
inline Color color(int mode,Color legacy,float coordinate,float phase,Color a,Color b,
                   const std::array<Color,3>& cover){
    switch(mode){
        case 1:return a;
        case 2:return mix(a,b,coordinate);
        case 3:return rainbow(coordinate*.66f+phase);
        case 4:return coordinate<.5f?mix(cover[0],cover[1],coordinate*2.f):mix(cover[1],cover[2],coordinate*2.f-1.f);
        case 5:return mix(a,b,coordinate);
        case 6:{ // Aurora: three color stops, lifted midpoint for legibility.
            const auto mid=mix(mix(a,b,.5f),white,.60f);
            const float p=std::clamp(coordinate,0.f,1.f);
            return p<.5f?mix(a,mid,p*2.f):mix(mid,b,p*2.f-1.f);
        }
        default:return legacy;
    }
}
inline float vocalSparkle(float age,float duration){
    if(age<0.f)return 0.f;
    const float window=std::clamp(duration*.8f,150.f,420.f);
    const float p=std::clamp(age/window,0.f,1.f);
    return std::clamp(std::sin(p*3.14159265358979323846f)*(1.f-p),0.f,1.f);
}
// Smooth audio-driven pulse, with no synthetic beat when the signal is absent.
inline float reactivePulse(float age,float bass,float onset){if(age<0.f||age>500.f)return 0.f;const float t=std::clamp(age/500.f,0.f,1.f);return (1.f-t)*(1.f-t)*std::clamp(.45f*bass+.55f*onset,0.f,1.f);}
inline float reactiveParticleGain(float treble,float onset,float strength){return 1.f+std::clamp(strength,0.f,1.f)*(.65f*std::clamp(treble,0.f,1.f)+.45f*std::clamp(onset,0.f,1.f));}
// Independently weighted bass swell, mid-band ripple and treble shimmer.
// Sample once per glyph group; no synthetic energy or additional geometry.
inline float frequencyWave(float seconds,float coordinate,float bass,float mid,float treble,float strength){
    const float t=std::max(0.f,seconds),x=std::clamp(coordinate,0.f,1.f),s=std::clamp(strength,0.f,1.f);
    const float b=std::clamp(bass,0.f,1.f),m=std::clamp(mid,0.f,1.f),h=std::clamp(treble,0.f,1.f);
    return s*(.040f*b*std::sin(t*5.4f+x*3.14159f)+.030f*m*std::sin(t*8.5f-x*6.28318f)+.012f*h*std::sin(t*17.f+x*12.56637f));
}
// Auto honors the legacy detail selection; static presets select their own
// optional geometry budget. Hard frame-pressure limits always remain active.
inline int qualityTier(int profile,int configured){return profile==0?std::clamp(configured,0,3):std::clamp(profile-1,0,3);}
inline float qualityGain(int profile,bool automatic,float frameMs){(void)profile;return automatic?std::clamp(30.f/std::max(16.7f,frameMs),.30f,1.f):1.f;}
// Base glow and an independently budgeted Ultra halo.
struct GlowProfile{float size,opacity;};
inline GlowProfile softGlow(float gain,float strength,int tier){
    const float s=std::clamp(strength,0.f,1.f),g=std::clamp(gain,0.f,2.f);
    const float quality=1.f-.12f*float(std::clamp(tier,0,2));
    return {2.5f+.8f*s*quality,std::clamp((.22f+.25f*s)*g,0.f,.65f)};
}
inline GlowProfile outerGlow(const GlowProfile& inner){return {inner.size*1.55f,inner.opacity*.26f};}
// Block fonts have intentional one-cell gaps and corners. Keep the inner
// glow under half a cell of expansion and budget it only on silhouette edges.
inline GlowProfile pixelGlow(float gain,float strength,int tier){
    const float s=std::clamp(strength,0.f,1.f),g=std::clamp(gain,0.f,2.f);
    const float quality=1.f-.12f*float(std::clamp(tier,0,2));
    return {1.24f+.30f*s*quality,std::clamp((.10f+.10f*s)*g,0.f,.28f)};
}
inline GlowProfile pixelHalo(const GlowProfile& inner){return {std::min(1.88f,inner.size+.24f),inner.opacity*.30f};}
inline float centeredExpansion(float size,float cellWidth){return (size-1.f)*.5f*cellWidth;}
inline float shadowOpacity(float coverage){return .78f*std::clamp(coverage,0.f,1.f);}
// UltraGlow/Shadow/TrailEcho are Beta12 Ultra-only passes; they are only
// ever wanted when global visual quality is Ultra, so below-Ultra plans
// are unchanged.
enum Mask:unsigned { Glow=1, Split=2, Trail=4, Echo=8, Halo=16, UltraGlow=32, Shadow=64, TrailEcho=128 };
struct Plan{unsigned mask=0;size_t particles=0,quads=0;};
inline size_t budget(int quality,float frameMs){
    size_t n=quality==0?1600:quality==1?6000:quality==2?12000:16000;
    if(frameMs>40.f)n/=4;else if(frameMs>25.f)n/=2;
    return n;
}
// Reserve only optional geometry against the adaptive budget. The base
// lyric batch and word timestamps are never reduced by performance mode.
inline size_t optionalRoom(size_t base,float frameMs,float quality,int tier=2){
    const float pressure=std::clamp((frameMs-25.f)/30.f,0.f,1.f);
    const float extra=tier>=3?4500.f*(1.f-pressure):0.f;
    const size_t target=size_t(14000.f-9000.f*pressure+extra);
    const size_t room=target>base?target-base:0;
    return size_t(float(room)*std::clamp(quality,.25f,1.f));
}
// One optional pass at a time; never reserve against base geometry.
inline Plan plan(unsigned wanted,size_t samples,size_t glowSamples,size_t particles,size_t room){
    glowSamples=std::min(samples,glowSamples);
    Plan p;
    auto add=[&](unsigned mask,size_t cost){
        if((wanted&mask)&&cost>0&&cost<=room-p.quads){p.mask|=mask;p.quads+=cost;}
    };
    add(Glow,glowSamples);add(Split,samples*2);add(Trail,samples);add(Echo,samples);
    if(p.mask&Glow)add(Halo,glowSamples);
    // Ultra layers reserve after the base passes: under pressure the plan
    // drops UltraGlow/Shadow/TrailEcho before any base lyric geometry.
    if(p.mask&Glow)add(UltraGlow,glowSamples);
    add(Shadow,glowSamples);
    if(p.mask&Trail)add(TrailEcho,samples);
    p.particles=std::min(particles,room-p.quads);p.quads+=p.particles;
    return p;
}
inline Plan plan(unsigned wanted,size_t samples,size_t particles,size_t room){return plan(wanted,samples,samples,particles,room);}
// Choose sparse sampling instead of silently dropping every enabled pass
// on large glyph meshes. Exact emission counts are still reserved afterwards.
inline size_t passCost(unsigned mask){
 return size_t(bool(mask&Glow))+size_t(bool(mask&Split))*2+size_t(bool(mask&Trail))+size_t(bool(mask&Echo))+size_t(bool(mask&Halo)&&bool(mask&Glow))+size_t(bool(mask&UltraGlow)&&bool(mask&Glow))+size_t(bool(mask&Shadow))+size_t(bool(mask&TrailEcho)&&bool(mask&Trail));
}
inline unsigned cinematicStride(unsigned current,size_t visibleSamples,unsigned mask,size_t room){
 current=std::clamp(current,1U,64U);
 const size_t cost=passCost(mask);
 if(!cost||!visibleSamples||!room)return current;
 const size_t target=std::max<size_t>(1,room/cost);
 if(visibleSamples<=target)return current;
 const size_t factor=std::min<size_t>(64,(visibleSamples+target-1)/target);
 return unsigned(std::min<size_t>(64,size_t(current)*factor));
}
inline bool samplePixel(size_t index,unsigned stride){return index%std::max(1U,stride)==0;}
}
