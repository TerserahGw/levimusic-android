#pragma once
// Beta12-Beta14 Sky Lyrics pure helpers: Sky Horizon topology, per-letter karaoke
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
// Beta14 finished-word hierarchy. Beta13 compared karaokeWeight>=.99,
// but that weight is .68 after the word ends, so finished words fell
// back to the dark pending tint. State is explicit and testable:
// pending readable-dim, active brightest sweep, finished mid-bright
// and never darker than pending.
enum class WordState{Pending,Active,Finished};
inline WordState wordState(float positionMs,int startMs,int endMs){
    if(positionMs<float(startMs))return WordState::Pending;
    // Beta15: zero-duration cues (endMs<=startMs, double markers in
    // enhanced LRC) are Finished once reached, matching wordProgress.
    // Beta14 required endMs>startMs, so they stayed Active forever.
    if(positionMs>=float(std::max(startMs,endMs)))return WordState::Finished;
    return WordState::Active;
}
inline Rgb karaokeHierarchyColor(WordState state,float progress,float letterFrac){
    if(state==WordState::Finished)return {.66f,.80f,.92f};
    if(state==WordState::Pending)return {.42f,.47f,.58f};
    return karaokeColor(progress,letterFrac);
}
// Beta15 Karaoke Continuity: deterministic from position (seek/pause
// safe, no new state). A finished word settles from sung-bright to
// mid-bright over ~220ms instead of popping when the next word starts
// (Beta14 kept it brightest through the inter-word gap). The next
// pending word anticipates: pending rises toward, but never reaches,
// finished level in the ~250ms before it starts. Gate 0 (motion 0 /
// Classic) returns the exact Beta14 static colours.
inline Rgb continuityColor(float positionMs,int startMs,int endMs,
                           bool isNext,float gate,float letterFrac){
    const float g=clamp01(gate);
    const Rgb pending{.42f,.47f,.58f},finished{.66f,.80f,.92f},sung{.92f,1.f,1.f};
    const WordState state=wordState(positionMs,startMs,endMs);
    if(state==WordState::Active)
        return karaokeColor(wordProgress(positionMs,startMs,endMs),letterFrac);
    if(state==WordState::Finished){
        if(g<=0.f)return finished;
        const float t=smooth((positionMs-float(std::max(startMs,endMs)))/220.f);
        const float k=t*g+(1.f-g); // gate scales settle travel, endpoint fixed
        return {sung.r+(finished.r-sung.r)*k,
                sung.g+(finished.g-sung.g)*k,
                sung.b+(finished.b-sung.b)*k};
    }
    if(!isNext||g<=0.f)return pending;
    const float t=smooth((250.f-(float(startMs)-positionMs))/250.f)*g;
    const Rgb cap{.58f,.70f,.84f}; // below finished on every channel
    return {pending.r+(cap.r-pending.r)*t,
            pending.g+(cap.g-pending.g)*t,
            pending.b+(cap.b-pending.b)*t};
}
// Typography contour gate: 0 Original and 3 Clean draw no contour;
// only 1 Soft Shadow and 2 Neon Outline do. Beta13 counted/drew the
// Minecraft-font contour in Original too (~2.7x quads, blobby glyphs).
inline bool contourEnabled(int typography,bool blocky=true){
    // Minecraft (blocky) contour only Soft Shadow/Neon; Smooth raster
    // Original keeps its pre-Beta13 contour. Clean never.
    return typography==1||typography==2||(typography==0&&!blocky);
}
// Beta14 idle breathing + exit ease: tiny, gated, readability-first.
// gate 0 (motion 0 / Classic) returns identity exactly.
struct Breath{float scale=1,lift=0;};
inline Breath idleBreath(float ageSec,int part,float gate,float beat){
    const float g=clamp01(gate);if(g<=0.f)return {};
    const float wave=std::sin(ageSec*1.35f+float(part)*.61f);
    const float pulse=clamp01(beat);
    return {1.f+(.006f*wave+.010f*pulse)*g,(.004f*wave+.006f*pulse)*g};
}
inline float exitEase(float progress,float gate){
    const float p=clamp01(progress);
    const float eased=p*p*(3.f-2.f*p);
    return p+(eased-p)*clamp01(gate);
}
// Beta15: exit dip amplitude scales with the motion gate. Beta14 kept
// a fixed .12 dip for any gate>0, so gate 0.1 still dipped ~12%.
inline float exitDip(float progress,float gate){
    return .12f*clamp01(gate)*exitEase(progress,gate);
}
// Coverage curve: lift anti-aliased edge pixels slightly so glyphs read
// sharper without extra quads or a backplate box.
inline float coverageCurve(float coverage){
    const float c=clamp01(coverage);if(c<=0.f||c>=1.f)return c;
    // Beta15: 256-entry LUT built with the same pow(); caller coverage
    // is byte/255, so values are identical without pow() per pixel.
    static const std::array<float,256> lut=[]{std::array<float,256> t{};
        for(int i=0;i<256;++i)t[size_t(i)]=std::pow(float(i)/255.f,.85f);
        return t;}();
    return lut[size_t(std::clamp(int(c*255.f+.5f),0,255))];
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
    Hop h;h.x=fromX+(toX-fromX)*smooth(p); // eased travel, parabolic lift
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
