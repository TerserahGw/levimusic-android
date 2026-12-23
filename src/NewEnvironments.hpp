#pragma once
// Beta6: six genuinely new environment effects (Sakura Grove, Ocean Depths,
// Ember Volcano, Crystal Cave, Snowfall, Rainstorm). Pure logic + settings
// state; rendering lives in WorldLyrics3D.hpp using existing primitives.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string_view>
namespace lyra_newenv {
inline constexpr int kCount=6;
// Field indices shared by every environment.
inline constexpr int kEnabled=0,kDensity=1,kSize=2,kSpeed=3,kColor=4,kExtra=5,kReactive=6,kFields=7;
inline constexpr std::array<std::string_view,kCount> prefixes{
 "envSakura","envOcean","envEmber","envCrystal","envSnow","envRain"};
inline constexpr std::array<std::string_view,kFields> suffixes{
 "Enabled","Density","Size","Speed","Color","Extra","Reactive"};
inline constexpr std::array<int,kFields> lows{0,0,25,0,0,0,0};
inline constexpr std::array<int,kFields> highs{1,200,250,200,5,1,1};
inline constexpr std::array<int,kFields> defaults{0,100,100,100,0,1,1};
inline constexpr std::array<bool,kFields> toggles{true,false,false,false,false,true,true};

inline std::array<std::array<std::atomic<int>,kFields>,kCount>& values(){
 static std::array<std::array<std::atomic<int>,kFields>,kCount> v;
 static const bool init=[]{
  for(auto& env:v)for(int f=0;f<kFields;++f)env[size_t(f)].store(defaults[size_t(f)]);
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
  {{1.f,.62f,.78f},{1.f,.92f,.95f},{1.f,.55f,.45f},{.78f,.62f,1.f},{1.f,.85f,.45f},{.62f,1.f,.82f}}, // Sakura
  {{.35f,.85f,1.f},{.25f,.65f,1.f},{.45f,1.f,.9f},{.55f,.7f,1.f},{.8f,.95f,1.f},{.3f,1.f,.75f}}, // Ocean
  {{1.f,.48f,.16f},{1.f,.25f,.1f},{1.f,.72f,.25f},{1.f,.4f,.55f},{.95f,.85f,.5f},{.75f,.3f,1.f}}, // Ember
  {{.65f,.9f,1.f},{.85f,.7f,1.f},{.6f,1.f,.9f},{1.f,.8f,.95f},{1.f,.95f,.7f},{.9f,.95f,1.f}}, // Crystal
  {{.95f,.98f,1.f},{.85f,.92f,1.f},{1.f,.95f,.9f},{.9f,.85f,1.f},{.85f,1.f,.95f},{1.f,1.f,1.f}}, // Snow
  {{.65f,.8f,1.f},{.55f,.7f,.95f},{.75f,.9f,1.f},{.6f,.85f,.9f},{.85f,.9f,1.f},{.7f,.75f,1.f}}, // Rain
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
inline float reactiveGain(int env,float energy,float bass,float onset){
 if(!get(env,kReactive))return 1.f;
 // Ember keys off bass, Rain lightning off onset, others off energy.
 const float signal=env==2?unit(bass):env==5?unit(onset):unit(energy);
 return .72f+.55f*signal;
}
} // namespace lyra_newenv
