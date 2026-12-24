#pragma once
// Beta6: six genuinely new environment effects (Sakura Grove, Ocean Depths,
// Ember Volcano, Crystal Cave, Snowfall, Rainstorm). Beta10 adds three more
// (Deep Dark Sculk, End Void, Mangrove Fireflies; indices 6-8). Pure logic +
// settings state; rendering lives in WorldLyrics3D.hpp using primitives.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string_view>
namespace lyra_newenv {
inline constexpr int kCount=9;
inline constexpr int kSculk=6,kVoid=7,kFirefly=8; // Beta10
// Field indices shared by every environment.
inline constexpr int kEnabled=0,kDensity=1,kSize=2,kSpeed=3,kColor=4,kExtra=5,kReactive=6,kFields=7;
inline constexpr std::array<std::string_view,kCount> prefixes{
 "envSakura","envOcean","envEmber","envCrystal","envSnow","envRain",
 "envSculk","envVoid","envFirefly"};
inline constexpr std::array<std::string_view,kFields> suffixes{
 "Enabled","Density","Size","Speed","Color","Extra","Reactive"};
inline constexpr std::array<int,kFields> lows{0,0,25,0,0,0,0};
inline constexpr std::array<int,kFields> highs{1,200,250,200,5,1,1};
inline constexpr std::array<int,kFields> defaults{0,100,100,100,0,1,1};
// Beta7 per-environment seed defaults (Enabled,Density,Size,Speed,Color,Extra,Reactive).
// Seeds only fill missing keys (try_emplace), so existing Beta6 users keep their
// stored values; these affect fresh installs / pre-Beta6 upgraders only.
// Sakura/Ocean/Ember/Crystal read better sparser+slower; Snow needs density for
// coverage; Rain streaks are thin so density up, size=100 keeps fall vertical.
inline constexpr std::array<std::array<int,kFields>,kCount> envDefaults{{
 {0,90,110,80,0,1,1},   // Sakura: fewer, larger, slower petals
 {0,80,90,70,0,1,1},    // Ocean: sparse small bubbles, slow rise
 {0,85,85,90,0,1,1},    // Ember: smaller sparks, near-full speed
 {0,70,120,60,0,1,1},   // Crystal: few large slow shards
 {0,110,80,75,0,1,1},   // Snow: denser, smaller, gentle fall
 {0,130,100,100,0,1,1}, // Rain: dense streaks, neutral slant
 {0,80,110,90,0,1,1},   // Sculk: sparse souls, strong sensor glow
 {0,70,100,60,0,1,1},   // Void: few chorus motes, slow drift
 {0,90,110,80,0,1,1},   // Fireflies: gentle wander, soft glow
}};
inline int defaultFor(int env,int field){
 if(env<0||env>=kCount||field<0||field>=kFields)return 0;
 return envDefaults[size_t(env)][size_t(field)];
}
inline constexpr std::array<bool,kFields> toggles{true,false,false,false,false,true,true};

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
// Reactive gain from music signal; 1 when reactive off.
inline float reactiveGain(int env,float energy,float bass,float onset,float mid=0.f){
 if(!get(env,kReactive))return 1.f;
 // Ember/Sculk key off bass, Rain off onset, Fireflies follow the melody
 // (mid band, a little onset), Void swells only gently with energy.
 if(env==kVoid)return .85f+.30f*unit(energy);
 const float signal=(env==2||env==kSculk)?unit(bass):env==5?unit(onset)
  :env==kFirefly?.8f*unit(mid)+.2f*unit(onset):unit(energy);
 return .72f+.55f*signal;
}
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
} // namespace lyra_newenv
