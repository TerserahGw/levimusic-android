#pragma once
// Beta6: six genuinely new environment effects (Sakura Grove, Ocean Depths,
// Ember Volcano, Crystal Cave, Snowfall, Rainstorm). Beta10 adds three more
// (Deep Dark Sculk, End Void, Mangrove Fireflies; indices 6-8). Beta11 adds
// viewport-covering layered fog, soft radial discs, enveloped reaction with
// per-band colour shift (ColorReact field). Pure logic + settings state;
// rendering lives in WorldLyrics3D.hpp using primitives.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>
namespace lyra_newenv {
inline constexpr int kCount=9;
inline constexpr int kSculk=6,kVoid=7,kFirefly=8; // Beta10
// Field indices shared by every environment.
inline constexpr int kEnabled=0,kDensity=1,kSize=2,kSpeed=3,kColor=4,kExtra=5,kReactive=6,kColorReact=7,kFields=8;
inline constexpr std::array<std::string_view,kCount> prefixes{
 "envSakura","envOcean","envEmber","envCrystal","envSnow","envRain",
 "envSculk","envVoid","envFirefly"};
inline constexpr std::array<std::string_view,kFields> suffixes{
 "Enabled","Density","Size","Speed","Color","Extra","Reactive","ColorReact"};
inline constexpr std::array<int,kFields> lows{0,0,25,0,0,0,0,0};
inline constexpr std::array<int,kFields> highs{1,200,250,200,5,1,1,200};
inline constexpr std::array<int,kFields> defaults{0,100,100,100,0,1,1,100};
// Beta7 per-environment seed defaults (Enabled,Density,Size,Speed,Color,Extra,Reactive,ColorReact).
// Seeds only fill missing keys (try_emplace), so existing Beta6 users keep their
// stored values; these affect fresh installs / pre-Beta6 upgraders only.
// Sakura/Ocean/Ember/Crystal read better sparser+slower; Snow needs density for
// coverage; Rain streaks are thin so density up, size=100 keeps fall vertical.
inline constexpr std::array<std::array<int,kFields>,kCount> envDefaults{{
 {0,90,110,80,0,1,1,100}, // Sakura: fewer, larger, slower petals
 {0,80,90,70,0,1,1,100},  // Ocean: sparse small bubbles, slow rise
 {0,85,85,90,0,1,1,100},  // Ember: smaller sparks, near-full speed
 {0,70,120,60,0,1,1,100}, // Crystal: few large slow shards
 {0,110,80,75,0,1,1,100}, // Snow: denser, smaller, gentle fall
 {0,130,100,100,0,1,1,100}, // Rain: dense streaks, neutral slant
 {0,80,110,90,0,1,1,100}, // Sculk: sparse souls, strong sensor glow
 {0,70,100,60,0,1,1,100}, // Void: few chorus motes, slow drift
 {0,90,110,80,0,1,1,100}, // Fireflies: gentle wander, soft glow
}};
inline int defaultFor(int env,int field){
 if(env<0||env>=kCount||field<0||field>=kFields)return 0;
 return envDefaults[size_t(env)][size_t(field)];
}
inline constexpr std::array<bool,kFields> toggles{true,false,false,false,false,true,true,false};

inline std::array<std::array<std::atomic<int>,kFields>,kCount>& values(){
 static std::array<std::array<std::atomic<int>,kFields>,kCount> v;
 static const bool init=[]{
  for(int e=0;e<kCount;++e)for(int f=0;f<kFields;++f)v[size_t(e)][size_t(f)].store(envDefaults[size_t(e)][size_t(f)]);
  return true;
 }();
 (void)init;
 return v;
}
inline int get(int env,int field){
 if(env<0||env>=kCount||field<0||field>=kFields)return 0;
 return values()[size_t(env)][size_t(field)].load();
}
inline std::array<std::atomic<bool>,kCount>& autoActive(){
 static std::array<std::atomic<bool>,kCount> v{};
 return v;
}
inline bool enabled(int env){
 return get(env,kEnabled)!=0||(env>=0&&env<kCount&&autoActive()[size_t(env)].load());
}
inline bool anyEnabled(){
 for(int e=0;e<kCount;++e)if(enabled(e))return true;
 return false;
}
// Parse a settings key like "envSakuraDensity". Returns env index or -1.
inline int parseKey(std::string_view key,int& field){
 for(int e=0;e<kCount;++e){
  const auto p=prefixes[size_t(e)];
  if(key.size()>p.size()&&key.substr(0,p.size())==p){
   const auto rest=key.substr(p.size());
   for(int f=0;f<kFields;++f)if(rest==suffixes[size_t(f)]){field=f;return e;}
   return -1;
  }
 }
 return -1;
}
inline bool setValue(int env,int field,int value){
 if(env<0||env>=kCount||field<0||field>=kFields)return false;
 values()[size_t(env)][size_t(field)].store(
  std::clamp(value,lows[size_t(field)],highs[size_t(field)]));
 return true;
}
// Bounded particle count per environment by quality tier (0 low .. 3 high).
inline int particleCount(int env,int tier){
 const int base=tier<=0?22:tier==1?44:tier==2?72:96;
 const int density=get(env,kDensity);
 return std::clamp(base*density/100,0,160);
}
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
inline float rand01(uint32_t x){
 x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;
 return float(x&0xffffffU)/16777216.f;
}
struct Rgb{float r,g,b;};
// Six palettes per environment; index 0 is the signature look.
inline Rgb color(int env,int index){
 static constexpr float table[kCount][6][3]={
  {{1.f,.68f,.80f},{1.f,.92f,.95f},{1.f,.55f,.45f},{.78f,.62f,1.f},{1.f,.85f,.45f},{.62f,1.f,.82f}}, // Sakura
  {{.30f,.78f,.98f},{.25f,.65f,1.f},{.45f,1.f,.9f},{.55f,.7f,1.f},{.8f,.95f,1.f},{.3f,1.f,.75f}}, // Ocean
  {{1.f,.52f,.20f},{1.f,.25f,.1f},{1.f,.72f,.25f},{1.f,.4f,.55f},{.95f,.85f,.5f},{.75f,.3f,1.f}}, // Ember
  {{.70f,.92f,1.f},{.85f,.7f,1.f},{.6f,1.f,.9f},{1.f,.8f,.95f},{1.f,.95f,.7f},{.9f,.95f,1.f}}, // Crystal
  {{.95f,.98f,1.f},{.85f,.92f,1.f},{1.f,.95f,.9f},{.9f,.85f,1.f},{.85f,1.f,.95f},{1.f,1.f,1.f}}, // Snow
  {{.65f,.8f,1.f},{.55f,.7f,.95f},{.75f,.9f,1.f},{.6f,.85f,.9f},{.85f,.9f,1.f},{.7f,.75f,1.f}}, // Rain
  {{.18f,.95f,.85f},{.25f,.85f,1.f},{.55f,1.f,.8f},{.35f,.6f,1.f},{.7f,.6f,1.f},{.85f,1.f,.95f}}, // Sculk soul teal
  {{.78f,.55f,1.f},{1.f,.45f,.9f},{.9f,.8f,1.f},{.55f,.4f,.95f},{1.f,.65f,.8f},{.95f,.95f,1.f}}, // Void chorus violet
  {{1.f,.85f,.35f},{1.f,.7f,.3f},{.75f,1.f,.4f},{.6f,1.f,.75f},{1.f,.8f,.6f},{1.f,.95f,.7f}}, // Firefly gold
 };
 if(env<0||env>=kCount)env=0;
 index=std::clamp(index,0,5);
 const auto& c=table[env][index];
 return {c[0],c[1],c[2]};
}
// Periodic wind gust envelope for Sakura/Snow: calm, swell, calm.
inline float gust(float t,float seed){
 const float s=.5f+.5f*std::sin(t*.23f+seed);
 return .35f+.65f*s*s*s;
}
// Lightning flash envelope: sharp attack, double-pulse decay.
inline float lightning(float age){
 if(age<0.f||age>1.2f)return 0.f;
 return std::exp(-age*9.f)+.55f*std::exp(-std::abs(age-.16f)*14.f);
}
// Beta11 enveloped reaction. Raw band values used to multiply alpha
// directly, so gain stepped with every spectrum sample. Each environment now
// owns attack/release envelopes (fast attack, slow release) for its key
// signal and for bass/mid/treble (the treble band is available in the render
// pass as f.treble, smoothed by lyra_music::Response like the others).
inline constexpr float kAttackTau=.075f;  // ~63% of a step in 75ms
inline constexpr float kReleaseTau=.42f;  // ~63% decay in 420ms
// Beta14: exact-value caches. Every cache below stores the float result of
// the Beta13 formula evaluated once and returns it verbatim for identical
// inputs, so cached and uncached output are bit-identical; a miss/eviction
// only costs the original computation. Render-thread caches (thread_local),
// with hit/miss totals for the diagnostics mirrors at the end of this file.
inline uint32_t floatBits(float v){uint32_t u=0;std::memcpy(&u,&v,sizeof(u));return u;}
struct CacheStats{uint64_t hits=0,misses=0;};
// Envelope coefficient: within a frame every environment steps with the same
// dt, so at most two distinct coefficients (attack/release) exist. Keyed by
// the clamped dt bit pattern; the stored k is the Beta13 expression itself.
struct EnvelopeKCache{
 uint32_t dtBits=0;bool hasAttack=false,hasRelease=false;
 float kAttack=0.f,kRelease=0.f;CacheStats stats;
};
inline EnvelopeKCache& envelopeKCache(){static thread_local EnvelopeKCache c;return c;}
inline float envelopeK(float dtClamped,bool attack){
 auto& c=envelopeKCache();
 const uint32_t bits=floatBits(dtClamped);
 if(bits!=c.dtBits){c.dtBits=bits;c.hasAttack=c.hasRelease=false;}
 bool& has=attack?c.hasAttack:c.hasRelease;
 float& slot=attack?c.kAttack:c.kRelease;
 if(has){++c.stats.hits;return slot;}
 ++c.stats.misses;
 slot=1.f-std::exp(-dtClamped/(attack?kAttackTau:kReleaseTau));
 has=true;
 return slot;
}
struct Envelope{
 float value=0.f;
 float step(float target,float dt){
  target=unit(target);
  // Exact no-ops in Beta13 arithmetic: (target-value)==0 adds 0*k, and a
  // clamped dt of 0 gives k==0. NaN dt/value fall through to the formula.
  if(target==value)return value;
  const float dtClamped=std::clamp(dt,0.f,.2f);
  if(dtClamped==0.f)return value;
  const float k=envelopeK(dtClamped,target>value);
  value+=(target-value)*k;
  return value;
 }
};
// Key signal per environment character (0..1, raw).
inline float reactiveSignal(int env,float energy,float bass,float onset,float mid=0.f){
 // Ember/Sculk key off bass, Rain off onset, Fireflies follow the melody
 // (mid band, a little onset), Void swells only gently with energy.
 if(env==kVoid)return unit(energy);
 return (env==2||env==kSculk)?unit(bass):env==5?unit(onset)
  :env==kFirefly?.8f*unit(mid)+.2f*unit(onset):unit(energy);
}
inline float reactiveGainFrom(int env,float enveloped){
 if(!get(env,kReactive))return 1.f;
 if(env==kVoid)return .85f+.30f*unit(enveloped);
 return .72f+.55f*unit(enveloped);
}
// Raw (unenveloped) gain; kept for tests/callers that want the target value.
inline float reactiveGain(int env,float energy,float bass,float onset,float mid=0.f){
 return reactiveGainFrom(env,reactiveSignal(env,energy,bass,onset,mid));
}
struct ReactionState{
 Envelope signal,bass,mid,treble;
 float ringAge=9.f,ringCooldown=0.f,prevBass=0.f;
};
// Render-thread only, like fadeState().
inline std::array<ReactionState,kCount>& reactionState(){
 static std::array<ReactionState,kCount> v{};
 return v;
}
inline void resetReaction(int env){
 if(env>=0&&env<kCount)reactionState()[size_t(env)]={};
}
inline float reactionValue(int env){
 return env>=0&&env<kCount?reactionState()[size_t(env)].signal.value:0.f;
}
// Beat ring (Sculk/Ember only): tied to Reactive + ColorReact>0 rather than
// Extra, which already owns ash (Ember) / dark fog (Sculk). Fires on an
// upward bass-envelope crossing with a cooldown; render draws one bounded
// ground ring while ringAge<kRingLife.
inline constexpr float kRingThreshold=.72f,kRingLife=.9f,kRingCooldown=.5f;
inline bool beatRingEnv(int env){return env==2||env==kSculk;}
// Advance envelopes one frame; returns the enveloped reactive gain.
inline float reactionStep(int env,float dt,float energy,float bass,float onset,float mid,float treble){
 if(env<0||env>=kCount)return 1.f;
 auto& st=reactionState()[size_t(env)];
 const bool on=get(env,kReactive)!=0;
 st.signal.step(on?reactiveSignal(env,energy,bass,onset,mid):0.f,dt);
 // Bands always track: ColorReact works even with Reactive (gain) off.
 st.bass.step(bass,dt);st.mid.step(mid,dt);st.treble.step(treble,dt);
 st.ringAge+=std::clamp(dt,0.f,.2f);
 st.ringCooldown=std::max(0.f,st.ringCooldown-std::clamp(dt,0.f,.2f));
 if(beatRingEnv(env)&&on&&get(env,kColorReact)>0&&st.ringCooldown<=0.f
    &&st.prevBass<kRingThreshold&&st.bass.value>=kRingThreshold){
  st.ringAge=0.f;st.ringCooldown=kRingCooldown;
 }
 st.prevBass=st.bass.value;
 return reactiveGainFrom(env,st.signal.value);
}
inline void reactionDecay(int env,float dt){(void)reactionStep(env,dt,0.f,0.f,0.f,0.f,0.f);}
// Diagnostics mirrors (written by the render pass, read by LeviMusic state).
inline std::atomic<float> diagReaction{0.f},diagFogCoverage{0.f};
// Per-band colour shift. strength is ColorReact/100 (0..2, default 1);
// 0 returns the base colour exactly. Bass pulls toward the deep/warm tint,
// mid toward the melodic tint, treble toward the bright tint, each weighted
// per environment character. Bands are the enveloped values.
inline Rgb reactColor(int env,Rgb base,float bass,float mid,float treble,float strength){
 struct Character{Rgb bassTint,midTint,trebleTint;float bassW,midW,trebleW;};
 static constexpr Character table[kCount]={
  {{1.f,.45f,.60f},{1.f,.55f,.85f},{1.f,.95f,.97f},.5f,.8f,.9f},   // Sakura: mid magenta, treble white-pink
  {{.10f,.35f,1.f},{.20f,.70f,1.f},{.65f,1.f,.95f},.9f,.6f,.8f},  // Ocean: bass deep blue, treble cyan
  {{1.f,.18f,.05f},{1.f,.45f,.12f},{1.f,.85f,.40f},1.f,.7f,.8f},    // Ember: bass red-hot, treble yellow
  {{.55f,.45f,1.f},{.80f,.65f,1.f},{1.f,1.f,1.f},.5f,.7f,1.f},     // Crystal: treble white glint
  {{.75f,.85f,1.f},{.90f,.95f,1.f},{1.f,1.f,1.f},.35f,.4f,.6f},    // Snow: subtle icy treble
  {{.30f,.40f,.75f},{.55f,.70f,1.f},{.85f,.95f,1.f},.7f,.5f,.9f},  // Rain: bass slate, treble electric
  {{.10f,1.f,.85f},{.25f,.95f,.90f},{.85f,1.f,.95f},1.f,.6f,.7f},  // Sculk: bass bright teal
  {{.40f,.20f,.85f},{.95f,.45f,.95f},{.95f,.85f,1.f},.7f,.9f,.6f}, // Void: mid magenta-violet
  {{1.f,.60f,.15f},{1.f,.85f,.30f},{.75f,1.f,.45f},.6f,1.f,.7f},   // Firefly: mid warm gold
 };
 if(env<0||env>=kCount)env=0;
 const float s=std::clamp(std::isfinite(strength)?strength:0.f,0.f,2.f);
 if(s<=0.f)return base;
 const auto& c=table[env];
 Rgb out=base;
 auto blend=[&](Rgb tint,float w){
  const float k=std::clamp(.45f*s*w,0.f,.9f);
  out.r+=(tint.r-out.r)*k;out.g+=(tint.g-out.g)*k;out.b+=(tint.b-out.b)*k;
 };
 blend(c.bassTint,unit(bass)*c.bassW);
 blend(c.midTint,unit(mid)*c.midW);
 blend(c.trebleTint,unit(treble)*c.trebleW);
 out.r=unit(out.r);out.g=unit(out.g);out.b=unit(out.b);
 return out;
}
inline float colorReactStrength(int env){return get(env,kColorReact)*.01f;}
// Beta10 effect envelopes (pure, deterministic for tests).
// Sculk sensors alternate: neighbours (odd/even i) glow in opposite phase;
// a bass hit lifts every sensor together.
inline float sensorGlow(float t,int i,float speedMul,float bass){
 const float alt=.5f+.5f*std::sin(t*2.2f*std::clamp(speedMul,0.f,2.f)+(i&1?3.14159265f:0.f));
 return unit(.25f+.55f*alt+.45f*unit(bass));
}
// Firefly blink: mostly dark, soft swell; melody (mid) brightens the swell.
inline float fireflyBlink(float t,float phase,float melody){
 const float s=.5f+.5f*std::sin(t*1.7f+phase);
 return unit(.12f+.88f*s*s*s*(.55f+.45f*unit(melody)));
}
// Distant End star twinkle, slow and shallow.
inline float voidTwinkle(float t,float phase){
 return .7f+.3f*std::sin(t*.6f+phase);
}
// Beta10 auto-theme: opt-in choices mirrored from LeviMusic settings by the
// parent integration (ambientAutoTheme + ambientCaveEnv==3 / ambientNightEnv
// ==1). All default off, so nothing auto-enables before that wiring lands.
// The render pass supplies live signals; this stays pure/testable.
inline std::atomic<bool> autoThemeOn{false};
inline std::atomic<int> autoCaveChoice{0},autoNightChoice{0};
inline bool isNightHour(int hour){return hour>=19||hour<5;} // local clock
inline bool deepCave(bool cave,float y){return cave&&y<0.f;} // deep-dark depths
struct AutoSignals{bool cave=false,surface=false,water=false;float y=64.f;int hour=12;};
inline bool autoSculkWanted(bool on,int caveChoice,const AutoSignals& s){
 return on&&caveChoice==3&&deepCave(s.cave,s.y);
}
inline bool autoFireflyWanted(bool on,int nightChoice,const AutoSignals& s){
 return on&&nightChoice==1&&s.surface&&!s.water&&isNightHour(s.hour);
}
// Owns only indices 6 and 8; LeviMusic still owns 1-3 (Ocean/Ember/Crystal).
inline void updateAutoTheme(const AutoSignals& s){
 autoActive()[kSculk]=autoSculkWanted(autoThemeOn.load(),autoCaveChoice.load(),s);
 autoActive()[kFirefly]=autoFireflyWanted(autoThemeOn.load(),autoNightChoice.load(),s);
}
// Beta7: eased per-environment fade so auto-theme/manual toggles crossfade
// composition over ~1.4s instead of popping. Render-thread only (updated in
// the ambient pass); autoActive/enabled are the cross-thread inputs.
inline std::array<float,kCount>& fadeState(){
 static std::array<float,kCount> v{};
 return v;
}
inline float fadeStep(int env,bool on,float dt){
 if(env<0||env>=kCount)return 0.f;
 float& f=fadeState()[size_t(env)];
 const float step=std::clamp(dt,0.f,.2f)/1.4f;
 f=std::clamp(f+(on?step:-step),0.f,1.f);
 const float u=f*f*(3.f-2.f*f); // smoothstep easing
 return u;
}
inline bool fading(int env){return env>=0&&env<kCount&&fadeState()[size_t(env)]>.004f;}
inline bool anyVisible(){
 for(int e=0;e<kCount;++e)if(enabled(e)||fading(e))return true;
 return false;
}
// Particles actually emitted (quad written) in the last ambient frame.
inline std::atomic<int> activeParticles{0};
// Equal-power fade gains: cos/sin keep perceived loudness constant across a
// crossfade (linear gains dip ~3dB mid-fade). t in [0,1].
inline float equalPowerOut(float t){return std::cos(unit(t)*1.5707963f);}
inline float equalPowerIn(float t){return std::sin(unit(t)*1.5707963f);}

// Beta11 fog coverage. The ambient render pass knows only the camera basis:
// no FOV, aspect or screen dimensions are exposed to it (checked in
// WorldLyrics3D; softView culling is a generous heuristic, not a projection).
// So fog is sized for a conservative worst case: vertical FOV 115 degrees
// (above the Bedrock slider maximum), aspect up to 3.0 (ultrawide/portrait
// both covered since half-height is aspect-independent), plus an 18% margin.
// The layered gradient reaches alpha 0 at the rim, which sits beyond the
// viewport on every side, so no fog edge can be visible. Oversizing only
// softens the gradient; centre alpha is unchanged.
inline constexpr float kFogDesignVfovDeg=115.f,kFogDesignAspect=3.f,kFogMargin=1.18f;
struct FogExtent{float halfW,halfH;};
// Beta14: fog distances repeat every frame (2.6/3.5/4/6.5) and fogCoverage
// re-derived both extents per fog disc; cache the exact Beta13 result keyed
// by the raw input bit patterns (kind separates margin/no-margin).
struct ExtentCache{
 struct Entry{uint32_t d=0,a=0,v=0;bool kind=false,valid=false;FogExtent extent{0.f,0.f};};
 std::array<Entry,32> entries{};CacheStats stats;
};
inline ExtentCache& extentCache(){static thread_local ExtentCache c;return c;}
inline FogExtent cachedExtent(bool kind,float distance,float aspect,float vfovDeg){
 auto& c=extentCache();
 const uint32_t d=floatBits(distance),a=floatBits(aspect),v=floatBits(vfovDeg);
 auto& e=c.entries[(d*2654435761U^a*97U^v*40503U^(kind?0x9e3779b9U:0U))>>27];
 if(e.valid&&e.kind==kind&&e.d==d&&e.a==a&&e.v==v){++c.stats.hits;return e.extent;}
 ++c.stats.misses;
 FogExtent out;
 if(!kind){
  const float dc=std::clamp(std::isfinite(distance)?distance:1.f,.5f,64.f);
  const float halfH=dc*std::tan(std::clamp(vfovDeg,20.f,170.f)*.008726646f)*kFogMargin;
  out={halfH*std::clamp(std::isfinite(aspect)?aspect:kFogDesignAspect,.5f,3.f),halfH};
 }else{
  const float dc=std::clamp(distance,.5f,64.f);
  const float halfH=dc*std::tan(std::clamp(vfovDeg,20.f,170.f)*.008726646f);
  out={halfH*std::clamp(aspect,.5f,3.f),halfH};
 }
 e={d,a,v,kind,true,out};
 return out;
}
inline FogExtent fogExtent(float distance,float aspect=kFogDesignAspect,
                           float vfovDeg=kFogDesignVfovDeg){
 return cachedExtent(false,distance,aspect,vfovDeg);
}
// Viewport half-extents at a distance for a given aspect/vfov (no margin):
// fogExtent must cover these for aspect 0.5..3.0 at the design vfov.
inline FogExtent viewportExtent(float distance,float aspect,float vfovDeg=kFogDesignVfovDeg){
 return cachedExtent(true,distance,aspect,vfovDeg);
}
inline float fogCoverage(float distance,float aspect){
 const auto fog=fogExtent(distance),view=viewportExtent(distance,aspect);
 return std::min(fog.halfW/view.halfW,fog.halfH/view.halfH);
}
// Radial alpha profiles over normalised radius r in [0,1]: fog is 1 at the
// centre and exactly 0 at the rim with a flat (invisible) edge; vignette is
// 0 at the centre, peaks mid-radius and returns to 0 at the rim.
inline float fogProfile(float r){
 const float u=.5f+.5f*std::cos(unit(r)*3.14159265f);
 return u*u*(3.f-2.f*u);
}
inline float vignetteProfile(float r){
 return std::sin(3.14159265f*std::pow(unit(r),.8f));
}
// Bounded tessellation by quality tier (quads per fog disc / particle disc).
inline int fogSegments(int tier){return tier<=0?12:tier==1?16:tier==2?20:24;}
inline int fogRings(int tier){return tier<=1?3:4;}
inline int discSegments(int tier){return tier<=0?5:tier==1?6:tier==2?7:8;}
// Soft radial disc geometry (replaces the axis-aligned diamond whose bright
// top/bottom vertices read as a plus sign). Vertices sit on a rotated,
// irregular-radius ring; the fan centre carries full alpha, rim alpha 0.
struct DiscPoint{float x,y;};
inline DiscPoint discPoint(int k,int segments,float rotation,float radius=1.f){
 const float a=rotation+6.2831853f*float(k)/float(std::max(3,segments));
 return {std::cos(a)*radius,std::sin(a)*radius};
}
inline float discVertexRadius(uint32_t seed,int k){
 return .82f+.36f*rand01(seed+uint32_t(k)*2654435761U);
}
// Ground/sensor patches: deterministic random rotation (ellipse period pi)
// and independent irregular axis scales, so patches are never axis-aligned
// rectangles in rows.
inline float patchRotation(uint32_t seed){return rand01(seed)*3.14159265f;}
inline float patchScale(uint32_t seed,uint32_t salt){
 return .6f+.8f*rand01(seed^salt*2246822519U);
}
// ---- Beta14 render caches + early-cull predicates (output-identical) ----
// Disc local points: a particle/patch seed is constant across frames, so its
// rotated irregular rim (rand01 + cos/sin per vertex) is recomputed identically
// every frame in Beta13. Direct-mapped, bounded; eviction only recomputes.
struct DiscCache{
 struct Entry{uint32_t seed=0;int seg=0;bool valid=false;std::array<DiscPoint,8> pts{};};
 std::array<Entry,2048> entries{};CacheStats stats;
};
inline DiscCache& discCache(){static thread_local DiscCache c;return c;}
inline const std::array<DiscPoint,8>& discLocalPoints(uint32_t seed,int seg){
 auto& c=discCache();
 seg=std::max(3,seg);
 if(seg>8){ // not a discSegments() tier; compute uncached into scratch
  static thread_local std::array<DiscPoint,8> scratch{};
  ++c.stats.misses;
  const float rot=rand01(seed)*6.2831853f;
  for(int k=0;k<8;++k)scratch[size_t(k)]=discPoint(k,seg,rot,discVertexRadius(seed,k));
  return scratch;
 }
 auto& e=c.entries[(seed*2654435761U^uint32_t(seg)*97U)>>21];
 if(e.valid&&e.seed==seed&&e.seg==seg){++c.stats.hits;return e.pts;}
 ++c.stats.misses;
 const float rot=rand01(seed)*6.2831853f;
 for(int k=0;k<seg;++k)e.pts[size_t(k)]=discPoint(k,seg,rot,discVertexRadius(seed,k));
 e.seed=seed;e.seg=seg;e.valid=true;
 return e.pts;
}
// Ground-patch geometry: rotation trig + axis scales are seed-constant
// (Beta13 also evaluated each patchScale twice per patch per frame).
struct PatchGeometry{float cosRot,sinRot,scale1,scale2;};
struct PatchCache{
 struct Entry{uint32_t seed=0;bool valid=false;PatchGeometry geom{0.f,0.f,0.f,0.f};};
 std::array<Entry,256> entries{};CacheStats stats;
};
inline PatchCache& patchCache(){static thread_local PatchCache c;return c;}
inline PatchGeometry patchGeometry(uint32_t seed){
 auto& c=patchCache();
 auto& e=c.entries[(seed*2654435761U)>>24];
 if(e.valid&&e.seed==seed){++c.stats.hits;return e.geom;}
 ++c.stats.misses;
 const float rot=patchRotation(seed);
 e.geom={std::cos(rot),std::sin(rot),patchScale(seed,1),patchScale(seed,2)};
 e.seed=seed;e.valid=true;
 return e.geom;
}
// Deterministic-angle trig: dressing placement angles and per-particle phase
// angles repeat verbatim across frames. Keyed by the angle bit pattern, so a
// hit returns cos/sin of exactly that float.
struct SinCos{float c,s;};
struct AngleCache{
 struct Entry{uint32_t bits=0;bool valid=false;SinCos value{0.f,0.f};};
 std::array<Entry,1024> entries{};CacheStats stats;
};
inline AngleCache& angleCache(){static thread_local AngleCache c;return c;}
inline SinCos angleSinCos(float angle){
 auto& c=angleCache();
 const uint32_t bits=floatBits(angle);
 auto& e=c.entries[(bits*2654435761U)>>22];
 if(e.valid&&e.bits==bits){++c.stats.hits;return e.value;}
 ++c.stats.misses;
 e.value={std::cos(angle),std::sin(angle)};
 e.bits=bits;e.valid=true;
 return e.value;
}
// Unit circle for fog discs / beat rings: Beta13 evaluated cos/sin per quad
// corner (each interior corner up to 4x, ring angles again for the echo ring).
// Entry k is cos/sin of 6.2831853f*k/seg exactly as Beta13 computed it,
// including k==seg (not folded to k==0).
struct UnitCircleCache{
 std::array<std::array<DiscPoint,25>,25> tables{};
 std::array<bool,25> ready{};CacheStats stats;
};
inline UnitCircleCache& unitCircleCache(){static thread_local UnitCircleCache c;return c;}
inline const std::array<DiscPoint,25>& unitCircle(int seg){
 auto& c=unitCircleCache();
 if(seg<1||seg>24){
  static thread_local std::array<DiscPoint,25> scratch{};
  ++c.stats.misses;
  const int n=std::max(1,seg);
  for(int k=0;k<=std::min(n,24);++k){
   const float a=6.2831853f*float(k)/float(n);
   scratch[size_t(k)]={std::cos(a),std::sin(a)};
  }
  return scratch;
 }
 if(c.ready[size_t(seg)]){++c.stats.hits;return c.tables[size_t(seg)];}
 ++c.stats.misses;
 for(int k=0;k<=seg;++k){
  const float a=6.2831853f*float(k)/float(seg);
  c.tables[size_t(seg)][size_t(k)]={std::cos(a),std::sin(a)};
 }
 c.ready[size_t(seg)]=true;
 return c.tables[size_t(seg)];
}
// Fog ring alpha profile: Beta13 evaluated fogProfile (cos) / vignetteProfile
// (pow+sin) for every quad; the profile depends only on tier + vignette flag.
// Callers still multiply by peak exactly as Beta13's alphaAt did.
struct FogProfileCache{
 std::array<std::array<std::array<float,5>,2>,4> tables{};
 std::array<std::array<bool,2>,4> ready{};CacheStats stats;
};
inline FogProfileCache& fogProfileCache(){static thread_local FogProfileCache c;return c;}
inline const std::array<float,5>& fogRingProfile(int tier,bool vignette){
 auto& c=fogProfileCache();
 const int t=std::clamp(tier,0,3),v=vignette?1:0;
 if(c.ready[size_t(t)][size_t(v)]){++c.stats.hits;return c.tables[size_t(t)][size_t(v)];}
 ++c.stats.misses;
 const int rings=fogRings(tier);
 for(int j=0;j<=rings;++j){
  const float r=float(j)/float(rings);
  c.tables[size_t(t)][size_t(v)][size_t(j)]=vignette?vignetteProfile(r):fogProfile(r);
 }
 c.ready[size_t(t)][size_t(v)]=true;
 return c.tables[size_t(t)][size_t(v)];
}
inline CacheStats renderCacheStats(){
 CacheStats out;
 const CacheStats all[]={envelopeKCache().stats,extentCache().stats,
  discCache().stats,patchCache().stats,angleCache().stats,
  unitCircleCache().stats,fogProfileCache().stats};
 for(const auto& s:all){out.hits+=s.hits;out.misses+=s.misses;}
 return out;
}
// Diagnostics mirrors (written once per ambient frame by the render pass,
// following diagReaction/diagFogCoverage/activeParticles). Quad count is the
// whole ambient pass; cache/culled counts cover the Beta14 caches/culls.
inline std::atomic<int> diagQuadsPerFrame{0},diagCacheHitsPerFrame{0},
 diagCacheMissesPerFrame{0},diagCulledPerFrame{0};
// Early-cull predicates. Each is a sufficient condition for the Beta13 path
// to emit nothing for that item, so skipping it is visible-output identical
// (quad count and quota consumption unchanged). None of them skip particle
// motion: a particle culled for geometry still advances exactly as Beta13,
// so its future trajectory is unchanged. (The pre-existing Beta7 behind-
// camera motion skip at depth<-3 is retained verbatim, not extended.)
// lyra_ambient::softView(z,x,y) is a product of fade() factors, each exactly
// 0 when its argument is <=0; this is that condition, checked before the
// protect()/opacity/emit work. NaN inputs return false (Beta13 path taken).
inline bool softViewExactlyZero(float z,float x,float y){
 const float m=std::max(z,1.f);
 return z<=-.8f||std::abs(x)>=m*2.8f||std::abs(y)>=m*2.1f;
}
// emitGradient rejects a quad whose vertices are all at depth < -.25. If a
// shape's centre depth plus a bound on its vertices' depth offset is below
// that (with a .002 margin for the different float summation order), every
// quad of the shape would be rejected.
inline bool behindPlane(float centerDepth,float extent){
 return centerDepth+extent<-.252f;
}
// Largest alpha multiplier any emission of this environment applies to the
// particle alpha `a` (pulse/blink/glint factors bounded by 1; Crystal shard
// alpha additionally scales by the clamped size). If an upper bound on `a`
// times this stays under emitGradient's .008 rejection threshold, every quad
// would be rejected. The .999 factor covers float reordering in the bound.
inline float maxAlphaMultiplier(int env,float sizeClamp){
 switch(env){
  case 0:return 1.25f;  // petal a*1.25
  case 1:return .95f;   // bubble a*.95, highlight a*.8
  case 2:return 1.2f;   // a*pulse*1.2, pulse<=1
  case 3:return std::max(.9f,sizeClamp); // drip a*.9, shard a*glint*sizeClamp
  case 4:return 1.05f;  // flake a*1.05, halo a*.26
  case 5:return .55f;   // rain streak a*.55
  case 6:return 1.2f;   // soul a*1.2, core a*.75
  case 7:return 1.1f;   // mote a*1.1
  default:return 1.2f;  // firefly core a*(.30+.90*blink), blink<=1
 }
}
inline bool alphaBelowEmitThreshold(float boundAlpha,float maxMultiplier){
 return boundAlpha>=0.f&&boundAlpha*maxMultiplier<=.008f*.999f;
}
} // namespace lyra_newenv
