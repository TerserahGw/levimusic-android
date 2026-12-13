#pragma once
#include "CinematicSmart.hpp"
#include "SharedMusicSignal.hpp"
namespace lyra_cine_adaptive {
// Pure bounded choreography. No additional hooks, allocations or audio reads.
inline float unit(float x){return lyra_music_signal::unit(x);}
// Independent style profiles; do not replace manual shot family or user settings.
struct Style {float motion=1.f,pace=1.f,typography=1.f,environment=1.f;};
inline Style style(int id){
 switch(id){
 case 1:return {.65f,1.18f,.80f,.80f}; // Emotional
 case 2:return {1.25f,.88f,1.15f,1.10f}; // Energetic
 case 3:return {.80f,1.12f,.90f,1.25f}; // Dreamscape
 case 4:return {1.10f,.95f,1.05f,1.20f}; // Epic
 case 5:return {.35f,1.22f,.45f,.35f}; // Minimal
 default:return {};
 }
}
inline int scaleStrength(int base,float factor){return std::clamp(int(std::lround(std::clamp(base,0,100)*factor)),0,100);}
// Mood influences authored path variation only in automatic director mode.
inline int pathStrength(int base,int mood){return scaleStrength(base,style(mood).motion);}
// Single atomic publication carries a coherent quantized visibility and time.
inline uint64_t visibilityStamp(float opacity,uint64_t now){return (now<<8)|uint64_t(std::lround(unit(opacity)*255.f));}
inline float freshVisibility(uint64_t packed,uint64_t now){const auto stamp=packed>>8;return stamp&&now>=stamp&&now-stamp<=250?float(packed&255u)/255.f:0.f;}
inline int paceSpeed(int speed,int id){return std::clamp(int(std::lround(std::clamp(speed,50,200)/style(id).pace)),50,200);}
inline float lyricMotion(float density,bool reading,float flight){
 return (reading?.65f:1.f)*(1.f-.45f*unit(density))*(1.f-.50f*unit(flight));
}
inline float prebeatEnvelope(float current,float target,float dtMs){
 const float dt=std::clamp(std::isfinite(dtMs)?dtMs:0.f,0.f,100.f);
 current=unit(current);target=unit(target);
 return current+(target-current)*(1.f-std::exp(-dt/(target>current?45.f:150.f)));
}
// Cover metadata may arrive after the card is visible. Interpolate RGB in
// bounded storage; no new images, render hooks or per-frame allocations.
inline uint32_t blendRgb(uint32_t from,uint32_t to,float t){
 t=unit(t);uint32_t out=0xff000000u;
 for(unsigned shift: {0u,8u,16u}){
  const float a=float((from>>shift)&255u),b=float((to>>shift)&255u);
  out|=uint32_t(std::lround(a+(b-a)*t))<<shift;
 }
 return out;
}
// Only actually visible lyric surfaces may attenuate the cinematic look.
inline float visibleLyricFocus(bool letterbox,float world,bool worldFresh){
 return std::max(letterbox?1.f:0.f,worldFresh?unit(world):0.f);
}
inline float lyricHandoff(int cardAlpha){
 const float t=1.f-unit(float(cardAlpha)/96.f);
 return t*t*(3.f-2.f*t);
}
// A hidden world anchor may be replaced once per shot, but never while
// any appreciable world attachment is still visible. No extra ray queries.
struct AnchorRecovery {
 int shot=-1;float hiddenMs=0.f;bool used=false;
 bool update(int nextShot,bool wanted,float visibility,float weight,float dtMs){
  if(nextShot!=shot){shot=nextShot;hiddenMs=0.f;used=false;}
  if(nextShot<0||!wanted||used||unit(visibility)>.15f||unit(weight)>.02f){
   hiddenMs=0.f;return false;
  }
  hiddenMs=std::min(600.f,hiddenMs+std::clamp(std::isfinite(dtMs)?dtMs:0.f,0.f,100.f));
  if(hiddenMs<600.f)return false;
  used=true;hiddenMs=0.f;return true;
 }
};
struct Focus {float lyrics=0.f, spectacle=0.f, anticipation=0.f;};
inline Focus focus(const lyra_cine_smart::Cue& c,float visibility=1.f){
 const float density=c.timed&&c.vocal?unit(lyra_cine_smart::density(c)/5.f):0.f;
 const float lyrics=c.timed&&c.vocal?(.55f+.45f*density)*unit(visibility):0.f;
 const float e=c.audioValid?unit(c.energy):0.f;
 const float future=c.audioValid&&std::isfinite(c.futureEnergy)&&c.futureEnergy>=0.f?unit((c.futureEnergy-e)/.35f):0.f;
 const int64_t gap=int64_t(c.next)-c.elapsed;
 const float approaching=c.timed&&!c.vocal&&gap>0&&gap<=1800?1.f-float(gap)/1800.f:0.f;
 return {std::max(lyrics,.5f*approaching*unit(visibility)),e*(1.f-.75f*lyrics),future};
}
inline float beatPreparation(const lyra_cine_smart::Cue& c,const lyra_music_signal::Sample& s,uint64_t now){
 if(!c.audioValid||!s.tempoReady(now))return 0.f;
 const int beat=lyra_music_signal::nextBeatMs(s,now,c.elapsed);
 if(beat<=c.elapsed||(c.trackDuration>0&&beat>=c.trackDuration))return 0.f;
 const int64_t gap=int64_t(beat)-c.elapsed;
 if(gap>=180)return 0.f;
 const float p=1.f-float(gap)/180.f;
 return p*p*unit((s.confidence-.55f)/.45f);
}
struct Look {float dolly=1.f,roll=1.f,sky=1.f,particles=1.f,ground=1.f;};
inline Look target(const Focus& f,float beat,int strength,int pressure){
 const float g=unit(float(strength)*.01f)*(pressure>=2?0.f:pressure==1?.5f:1.f);
 return {1.f+g*(.035f*f.spectacle-.025f*f.anticipation-.018f*unit(beat)),
         1.f-g*.45f*f.lyrics,1.f+g*(.13f*f.spectacle-.10f*f.lyrics),
         1.f+g*(.12f*f.spectacle-.28f*f.lyrics),1.f+g*(.08f*f.spectacle-.12f*f.lyrics)};
}
struct Blend {
 Look value{};int position=-1;bool ready=false;
 Look update(Look t,int elapsed,float dtMs,bool reset){
  if(reset||!ready||int64_t(elapsed)-position>2500||int64_t(position)-elapsed>250){value={};ready=true;}
  else{
   const float k=1.f-std::exp(-std::clamp(std::isfinite(dtMs)?dtMs:0.f,0.f,100.f)/280.f);
   auto blend=[&](float& x,float y){x+=(y-x)*k;};
   blend(value.dolly,t.dolly);blend(value.roll,t.roll);blend(value.sky,t.sky);blend(value.particles,t.particles);blend(value.ground,t.ground);
  }
  position=elapsed;return value;
 }
};
}
