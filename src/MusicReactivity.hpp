#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace lyra_music {
inline float unit(float x){return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
inline float approach(float old,float target,float dt,float seconds){
 return old+(target-old)*(1.f-std::exp(-dt/std::max(.01f,seconds)));
}
struct Input{float bass=0,mid=0,treble=0,onset=0,energy=0;uint64_t serial=0;bool fresh=false;};
enum class EnergyScene { Unknown, Quiet, Steady, Peak };
// Estimated dynamics only, not a claim to detect vocals or musical structure.
struct SceneDirector {
 EnergyScene current=EnergyScene::Unknown,pending=EnergyScene::Unknown;
 float dwell=0.f,gain=1.f;
 void update(bool fresh,float energy,float dt,int mode){
  dt=std::isfinite(dt)?std::clamp(dt,0.f,.2f):0.f;
  const float e=unit(energy);
  auto next=(!fresh||mode==0)?EnergyScene::Unknown:
   e>(current==EnergyScene::Peak?.55f:.70f)?EnergyScene::Peak:
   e<(current==EnergyScene::Quiet?.24f:.13f)?EnergyScene::Quiet:EnergyScene::Steady;
  if(next==EnergyScene::Unknown){current=pending=next;dwell=0;}
  else if(next==current){pending=next;dwell=0;}
  else {if(next!=pending){pending=next;dwell=0;}dwell+=dt;
   if(dwell>=(next==EnergyScene::Peak?.65f:1.f)){current=pending;dwell=0;}}
  const float strength=mode==1?1.f:mode==2?.55f:0.f;
  const float delta=current==EnergyScene::Quiet?-.22f:current==EnergyScene::Peak?.18f:0.f;
  gain=approach(gain,1.f+strength*delta,dt,.65f);
 }
};
enum class SongPhase { Unknown, Intro, VocalCue, InstrumentalGap, Outro };
// Timing/lyric evidence only; a gap does not prove absence of vocals.
inline SongPhase songPhase(int position,int duration,int cue,bool playing){
 if(!playing||position<0)return SongPhase::Unknown;
 if(cue==1)return SongPhase::VocalCue;
 if(cue<0)return SongPhase::Unknown;
 const int edge=duration>0?std::clamp(duration/20,1500,8000):3000;
 if(position<edge)return SongPhase::Intro;
 if(duration>0&&position>=duration-edge)return SongPhase::Outro;
 return SongPhase::InstrumentalGap;
}
inline float phaseGain(SongPhase phase,int mode,int strength){
 const float delta=phase==SongPhase::Intro?-.18f:phase==SongPhase::Outro?-.24f:phase==SongPhase::InstrumentalGap?.10f:0.f;
 return 1.f+delta*(mode==1?1.f:mode==2?.55f:0.f)*std::clamp(strength,0,100)*.01f;
}
// Auto style classification is independent of the user's effect intensity.
inline int autoStyle(int current,int cover,float analysis,bool active){
 if(!active||!std::isfinite(analysis))return cover;
 if(current==3)return analysis>.34f?cover:3;
 if(current==5)return analysis<.52f?cover:5;
 return analysis>.68f?5:analysis<.20f?3:cover;
}
inline float vocalProtection(float phase,bool protect,float visible){
 return phase*(1.f-(protect?.24f*unit(visible):0.f));
}
struct Response{
 float bass=0,mid=0,treble=0,onset=0,energy=0,beat=0,slowEnergy=0,analysisEnergy=0;
 uint64_t serial=0;bool active=false;
 void update(Input in,float dt,int mode,int strength,int sensitivity,int smoothing){
  dt=std::isfinite(dt)?std::clamp(dt,0.f,.2f):0.f;
  const bool live=in.fresh&&mode!=0;
  const float scale=std::clamp(strength,0,100)*.01f;
  const float smooth=.035f+.32f*std::clamp(smoothing,0,100)*.01f;
  const float sense=.5f+std::clamp(sensitivity,0,100)*.01f;
  const auto level=[&](float x){return live?unit(unit(x)*scale):0.f;};
  bass=approach(bass,level(in.bass),dt,smooth);
  mid=approach(mid,level(in.mid),dt,smooth);
  treble=approach(treble,level(in.treble),dt,smooth);
  onset=approach(onset,level(in.onset),dt,smooth);
  energy=approach(energy,level(in.energy),dt,.22f);
  slowEnergy=approach(slowEnergy,energy,dt,.9f);
  analysisEnergy=approach(analysisEnergy,live?unit(in.energy):0.f,dt,.9f);
  // Serial rollback identifies a new analysis stream. Do not carry its predecessor's pulse.
  if(in.serial<serial||mode==0||scale==0.f)beat=0.f;
  else beat*=std::exp(-dt/(live?.23f:.10f));
  // One pulse per measured beat; do not retrigger every rendered frame.
  if(live&&active&&in.serial>serial)beat=std::max(beat,unit(unit(in.onset)*sense)*scale);
  serial=in.serial;active=live;
 }
 float effect(unsigned i,int strength,int mode)const{
  if(mode==0)return 0.f;
  const std::array<float,7> signal{
   .55f*bass+.30f*energy+.15f*beat, // Aurora
   .65f*slowEnergy+.35f*bass, // Nebula
   .6f*beat+.4f*treble, // Meteors
   .75f*treble+.25f*mid, // Constellation
   .75f*beat+.25f*bass, // Halo
   .55f*mid+.45f*energy, // Stream
   .6f*beat+.4f*bass // Ground
  };
  return i<signal.size()?unit(signal[i])*std::clamp(strength,0,100)*.01f*(mode==1?1.f:.7f):0.f;
 }
};
}
