#pragma once
// Beta12/Beta13 Sky Lyrics pure helpers: Sky Horizon topology, per-letter karaoke
// fill, staggered spring entrances, hopping note, intensity profiles,
// optional thin background darkness and speed-aware readability. No
// Minecraft state; every function is deterministic and smoke-testable.
#include <algorithm>
#include <cmath>
#include <array>
#include <span>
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

// Beta13: letter fraction from the word's own pixel-x bounds. Beta12 used
// panel glyph-group / lastGlyphGroup, but lastGlyphGroup is only filled
// for East-Asian progressive script, so Latin words all shared frac~0/1
// wiring that kept them dark until the word was nearly over.
inline float letterFraction(float x,float left,float right){
    if(!(right>left))return .5f;
    return clamp01((x-left)/(right-left));
}
struct WordBounds{float left=0,right=0;bool known=false;};
inline WordBounds wordBounds(std::span<const float> xs){
    WordBounds b;if(xs.empty())return b;
    b.left=b.right=xs.front();b.known=true;
    for(float x:xs){b.left=std::min(b.left,x);b.right=std::max(b.right,x);}
    return b;
}
struct Rgb{float r=1,g=1,b=1;};
// Consistent pending -> active -> completed hierarchy (Beta13 brighter
// pending so unsung Latin stays readable, sung stays brightest).
inline Rgb karaokeColor(float wordProgress,float letterFrac){
    const float f=letterFill(wordProgress,letterFrac);
    const Rgb pending{.42f,.47f,.58f},sung{.92f,1.f,1.f};
    return {pending.r+(sung.r-pending.r)*f,
            pending.g+(sung.g-pending.g)*f,
            pending.b+(sung.b-pending.b)*f};
}
// Coverage curve: lift anti-aliased edge pixels slightly so glyphs read
// sharper without extra quads or a backplate box.
inline float coverageCurve(float coverage){
    return std::pow(clamp01(coverage),.85f);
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

// Beta13 motion gate: spring + speed-fade inherit motion strength and
// intensity preset; Classic and motion strength 0 disable them fully.
inline float motionGate(int motionStrength,int /*preset*/,bool classic){
    // Presets already write lyricMotionStrength; multiplying intensity
    // again double-counted them (Beta12 audit). One source of truth.
    if(classic)return 0.f;
    return std::clamp(float(motionStrength)/100.f,0.f,1.f);
}
inline float gatedSpringAlpha(float ageMs,int index,float lineMs,float gate){
    return 1.f+(springAlpha(ageMs,index,lineMs)-1.f)*clamp01(gate);
}
inline float gatedSpringScale(float ageMs,int index,float lineMs,float gate){
    return 1.f+(springScale(ageMs,index,lineMs)-1.f)*clamp01(gate);
}
// Single hopping-note owner: romanization (reading) panels share the
// primary partIndex, so Beta12 drew a second note on them. Only the
// first non-reading selected panel of the current part owns the note.
inline bool hopEligible(bool reading,bool drawSelected,int part,int currentPart,
                        int experienceStage,bool toggle,float hopStrength){
    return toggle&&hopStrength>0.f&&!reading&&drawSelected&&
           part==currentPart&&experienceStage==0;
}
// Exact Sky-extra quad inventory (unchanged counts, Beta13 guard).
inline int skyExtraQuads(int darknessPanels,bool hop,int instrumentalPanels){
    return darknessPanels*12+(hop?10:0)+instrumentalPanels*14;
}
// Note glyph shapes (head + stem + flag + sparkle) replacing Beta12's
// ring of squares; quad counts identical (10 hop / 14 instrumental).
struct NoteQuad{float dx=0,dy=0,w=1,h=1;};
inline std::array<NoteQuad,10> hopNoteShape(){
    return {{{-1.6f,-1.2f,1.7f,1.15f},{-.2f,-1.55f,1.7f,1.15f},
             {-1.6f,-.35f,1.7f,.8f},{-.2f,-.7f,1.7f,.8f},
             {1.15f,-.7f,.55f,4.6f},{1.7f,3.2f,1.5f,.75f},
             {2.45f,2.45f,1.1f,.75f},{2.9f,1.7f,.7f,.75f},
             {-2.9f,1.8f,.55f,.55f},{3.4f,-1.8f,.45f,.45f}}};
}
inline std::array<NoteQuad,14> instrumentalNoteShape(){
    return {{{-2.2f,-1.7f,2.2f,1.45f},{-.35f,-2.15f,2.2f,1.45f},
             {-2.2f,-.6f,2.2f,1.f},{-.35f,-1.05f,2.2f,1.f},
             {1.55f,-1.05f,.7f,6.2f},{2.25f,4.45f,2.f,.95f},
             {3.3f,3.5f,1.45f,.95f},{3.95f,2.55f,.95f,.95f},
             {-3.9f,2.6f,.7f,.7f},{4.6f,-2.6f,.55f,.55f},
             {-4.4f,-.4f,.45f,.45f},{.4f,5.6f,.5f,.5f},
             {-1.4f,4.4f,.4f,.4f},{4.9f,1.2f,.4f,.4f}}};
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
inline float gatedSpeedFade(float speed,bool active,float gate){
    return 1.f+(speedFade(speed,active)-1.f)*clamp01(gate);
}
// Instrumental treatment: floating note bob + title return weight.
inline float instrumentalBob(float ageSec){return std::sin(ageSec*1.9f)*.5f+.5f;}
inline float titleReturn(float gapMs){return smooth((gapMs-2500.f)/2500.f);}
}
