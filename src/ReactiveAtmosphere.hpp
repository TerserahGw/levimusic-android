#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>
#include "CinematicSmart.hpp"
#include "SharedMusicSignal.hpp"
namespace lyra_atmosphere {
inline float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
struct Look {
 float aurora=1.f,nebula=1.f,celestial=1.f,particles=1.f,ground=1.f,flow=1.f,palette=0.f;
};
inline float effectGain(float gain,int strength){return 1.f+(gain-1.f)*std::clamp(strength,0,100)*.01f;}
inline float effectAmount(float amount,int strength){return amount*std::clamp(strength,0,100)*.01f;}
inline float motionDetail(float speed,bool glide){
 const float travel=unit((std::max(0.f,std::isfinite(speed)?speed:0.f)-12.f)/30.f);
 return 1.f-(glide?.55f:.28f)*travel;
}
// Secondary silhouette layers are optional; fade them separately from the
// primary particle so fast flight never reduces the base field's density.
inline float secondaryDetail(float travelDetail,float qualityBlend){return unit((unit(travelDetail)-.45f)/.55f)*unit(qualityBlend);}
// Reduce optional glow/trail detail rapidly during travel and restore it
// gradually after landing. Avoid visible jumps when the glide latch changes.
struct TravelDetail {
 float value=1.f;
 float update(float speed,bool glide,bool enabled,float dt,bool reset){
  const float wanted=enabled?motionDetail(speed,glide):1.f;
  if(reset||!enabled){value=wanted;return value;}
  const float step=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
  value+=(wanted-value)*(1.f-std::exp(-step/(wanted<value?.16f:.65f)));
  return value;
 }
};
inline Look phaseLook(lyra_cine_smart::Phase phase,int strength,bool enabled){
 if(!enabled)return {};
 using P=lyra_cine_smart::Phase;
 Look l;
 switch(phase){
 case P::Intro:case P::Quiet:l={.83f,.95f,.85f,.72f,.78f,.74f,.16f};break;
 case P::Dense:case P::Vocal:l={.90f,.88f,.82f,.75f,.92f,.88f,.10f};break;
 case P::Build:l={1.12f,1.08f,1.15f,1.12f,1.16f,1.25f,.38f};break;
 case P::Climax:l={1.28f,1.18f,1.24f,1.24f,1.28f,1.38f,.55f};break;
 case P::Instrumental:l={1.15f,1.18f,1.15f,1.08f,1.12f,1.10f,.32f};break;
 case P::Outro:l={.78f,.88f,.78f,.75f,.72f,.72f,.12f};break;
 default:break;
 }
 const float gain=std::clamp(strength,0,100)*.01f;
 return {1+(l.aurora-1)*gain,1+(l.nebula-1)*gain,1+(l.celestial-1)*gain,1+(l.particles-1)*gain,1+(l.ground-1)*gain,1+(l.flow-1)*gain,l.palette*gain};
}
inline Look target(const lyra_cine_smart::Cue& c,int strength,bool enabled){return phaseLook(lyra_cine_smart::phase(c),strength,enabled);}
// Hold phase changes long enough to ignore brief peaks. The PCM beat
// envelope still reacts immediately, independently of the slower atmosphere.
struct PhaseHold {
 using P=lyra_cine_smart::Phase;
 P current=P::Neutral,pending=P::Neutral;float dwell=0;bool ready=false;
 P update(P next,float dt,bool reset){
  if(reset||!ready){current=pending=next;dwell=0;ready=true;return current;}
  if(next!=pending){pending=next;dwell=0;}
  if(next==current){dwell=0;return current;}
  dwell+=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
  const float hold=next==P::Climax?.35f:next==P::Dense||next==P::Vocal?.28f:.75f;
  if(dwell>=hold){current=next;dwell=0;}
  return current;
 }
};
// Forward prediction is accepted only from measured audio analysis.
inline float anticipation(const lyra_cine_smart::Cue& c){
 if(!c.audioValid||!std::isfinite(c.futureEnergy)||c.futureEnergy<0)return 0.f;
 return unit((c.futureEnergy-unit(c.energy))/.35f);
}
inline float clockGain(unsigned effect,const Look& l,float band,float build){
 constexpr std::array<float,5> weights{.30f,1.0f,.25f,.65f,.85f};
 constexpr std::array<float,5> anticipations{.10f,.04f,.02f,.14f,.15f};
 const unsigned i=std::min(effect,4U);
 return std::clamp(1.f+(l.flow-1.f)*weights[i]+unit(band)*weights[i]*.30f+unit(build)*anticipations[i],.65f,1.65f);
}
// Blend toward the new choreography, not away from the existing manual
// reactivity settings. Zero choreography keeps the previous animation.
inline float effectClock(unsigned effect,const Look& l,float band,float build,float strength){
 const float legacy=1.f+.55f*unit(band);
 return legacy+(clockGain(effect,l,band,build)-legacy)*unit(strength);
}
struct CelestialPose {float size=1.f,arc=1.f,glow=1.f;};
inline CelestialPose celestialPose(unsigned effect,float band,float build,float strength){
 const float b=unit(band),a=unit(build),s=unit(strength);
 switch(effect){
 case 1:return {1.f+s*.15f*b,1.f+s*.10f*a,1.f+s*.16f*b};
 case 2:return {1.f+s*.09f*b,1.f+s*.07f*a,1.f+s*.12f*b};
 case 3:return {1.f+s*.12f*b,1.f+s*.16f*b,1.f+s*.14f*a};
 case 4:return {1.f+s*.10f*b,1.f+s*(.08f*b+.05f*a),1.f+s*.12f*b};
 default:return {};
 }
}
inline float auroraFold(float angle,float clock,int layer,int segments,float bass,float build){
 const float harmonics=segments>=48?5.f:segments>=24?3.f:2.f;
 return (.012f+.025f*unit(bass)+.012f*unit(build))*std::sin(angle*harmonics-clock*.37f+layer*1.7f);
}
inline float nebulaPulse(float clock,float seed,float bass,float build){
 return 1.f+(.025f+.045f*unit(bass))*std::sin(clock*.31f+seed)+.045f*unit(build);
}
inline float particleLift(float phase,float clock,float treble,float beat){
 return (.025f+.08f*unit(treble))*std::sin(phase+clock*.85f)+.06f*unit(beat);
}
struct GroundLook {float radius=1.f,height=1.f,width=1.f,rotation=1.f;};
inline GroundLook groundLook(const Look& look,float bass,float mid,float beat,float strength){
 const float g=unit(strength);
 return {1.f+g*(.07f*unit(bass)+.045f*unit(beat)),1.f+g*(.17f*unit(mid)+.08f*unit(beat)),1.f+g*.18f*unit(bass),1.f+g*(look.flow-1.f)*.65f};
}
inline float clockStep(float clock,float dt,float speed){
 return clock+std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f)*std::clamp(std::isfinite(speed)?speed:0.f,0.f,5.f);
}
inline uint64_t trackKey(std::string_view track){
 if(track.empty())return 0;
 uint64_t hash=14695981039346656037ULL;
 for(unsigned char c:track){hash^=c;hash*=1099511628211ULL;}
 return hash?hash:1;
}
struct TrackTransition {
 uint64_t track=0;float gain=1.f,hold=0.f;
 bool changed(uint64_t next){
  if(!next)return false;
  const bool different=track&&track!=next;
  track=next;
  if(different)hold=.36f;
  return different;
 }
 float update(float dt){
  dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
  const float target=hold>0.f?.72f:1.f;
  gain+=(target-gain)*(1.f-std::exp(-dt/(hold>0.f?.16f:.85f)));
  hold=std::max(0.f,hold-dt);
  return gain;
 }
};
inline bool timelineJump(int prior,int current){return prior>=0&&current>=0&&(int64_t(current)-prior>2200||int64_t(prior)-current>300);}
inline float shotFocus(int shot,float visible,float density){
 if(shot<0)return 1.f;
 const int family=shot<24?shot/6:(shot-24)%4;
 return std::clamp((family==2?1.12f:family==1?.86f:1.f)*(1.f-.22f*unit(visible)-.10f*unit(density)),.68f,1.12f);
}
struct ShotLook {
 float sky=1.f,particles=1.f,ground=1.f;
};
inline ShotLook shotLook(int shot,float lyricVisibility,float density,float strength){
 if(shot<0)return {};
 const int family=shot<24?shot/6:(shot-24)%4;
 const float g=unit(strength),v=unit(lyricVisibility),d=unit(density)*v;
 const float sky=family==2?1.12f:family==1?.82f:1.f;
 const float particles=family==1?.75f:family==3?1.08f:.95f;
 const float ground=family==2?.92f:family==3?1.08f:1.f;
 return {1.f+g*(sky-1.f-.10f*v),1.f+g*(particles-1.f-.17f*v-.07f*d),1.f+g*(ground-1.f-.08f*v)};
}
struct ShotBlend {
 ShotLook value{};
 ShotLook update(ShotLook t,float dt,bool reset){
  if(reset){value=t;return value;}
  const float k=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f)/.48f);
  value.sky+=(t.sky-value.sky)*k;value.particles+=(t.particles-value.particles)*k;value.ground+=(t.ground-value.ground)*k;
  return value;
 }
};
struct Director {
 Look value{};PhaseHold phase;int position=-1;bool ready=false;
 Look update(const lyra_cine_smart::Cue& c,int strength,bool enabled,float dt,bool reset,bool trackChanged=false){
  const bool discontinuity=reset||!ready||int64_t(c.elapsed)-position>2200||int64_t(position)-c.elapsed>300;
  const auto selected=phase.update(enabled?lyra_cine_smart::phase(c):lyra_cine_smart::Phase::Neutral,dt,discontinuity||trackChanged||!enabled);
  const auto t=phaseLook(selected,strength,enabled);
  if(discontinuity&&(!trackChanged||!ready)){value=t;ready=true;}
  else {
   const float a=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f)/.75f);
   auto f=[&](float& x,float y){x+=(y-x)*a;};
   f(value.aurora,t.aurora);f(value.nebula,t.nebula);f(value.celestial,t.celestial);f(value.particles,t.particles);f(value.ground,t.ground);f(value.flow,t.flow);f(value.palette,t.palette);
  }
  position=c.elapsed;return value;
 }
};
struct Wave {float x=0,y=0,z=0,age=2.f,energy=0;};
struct Waves {
 std::array<Wave,3> waves{};uint64_t serial=0;float cooldown=0;bool ready=false;unsigned cursor=0;
 void update(uint64_t nextSerial,bool fresh,float onset,float x,float y,float z,float dt,bool reset){
  if(reset||!fresh){*this={};return;}
  dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
  cooldown=std::max(0.f,cooldown-dt);
  for(auto& w:waves)w.age=std::min(2.f,w.age+dt);
  if(!ready||nextSerial<serial){if(ready){waves={};cooldown=0;cursor=0;}serial=nextSerial;ready=true;return;}
  if(nextSerial==serial)return;
  serial=nextSerial;
  if(!cooldown&&unit(onset)>.18f&&std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z)){
   waves[cursor]={x,y,z,0.f,unit(onset)};cursor=(cursor+1)%waves.size();cooldown=.25f;
  }
 }
 static float opacity(const Wave& w){const float p=unit(w.age/1.3f);return w.age>=1.3f?0.f:unit(w.age/.12f)*(1.f-p)*(1.f-p)*w.energy;}
 static float radius(const Wave& w,float maxRadius){return std::max(.1f,maxRadius)*(.08f+.92f*unit(w.age/1.3f));}
};
inline size_t activeWaves(const Waves& waves){size_t n=0;for(const auto& w:waves.waves)if(w.energy>0&&w.age<1.3f)++n;return n;}
inline int waveSegments(int tier){return std::array<int,4>{12,20,32,48}[std::clamp(tier,0,3)];}
inline size_t waveReserve(int tier,bool enabled){return enabled?size_t(3*waveSegments(tier)):0;}
inline size_t activeWaveReserve(int tier,const Waves& waves){return activeWaves(waves)*size_t(waveSegments(tier));}
inline float waveGroundY(float feetY,float groundY,bool known){return known&&std::isfinite(groundY)&&std::abs(feetY-groundY)<=1.5f?groundY+.07f:feetY+.07f;}
}
