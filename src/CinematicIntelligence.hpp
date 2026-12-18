#pragma once
#include "CinematicScenes.hpp"
#include "CinematicSmart.hpp"
#include "SharedMusicSignal.hpp"
#include "CinematicDirector2.hpp"
#include <limits>
namespace lyra_cine_intel {
using Phase=lyra_cine_smart::Phase;
struct Story {
 float energy=0,trend=0,baseline=0;
 uint64_t last=0;
 int position=-1;
 Phase phase=Phase::Neutral,pending=Phase::Neutral;
 uint64_t pendingSince=0;
 void reset(){*this={};}
 Phase update(const lyra_cine_smart::Cue& c,uint64_t now){
  if(last&&(now<last||int64_t(c.elapsed)+250<position||int64_t(c.elapsed)-position>2500))reset();
  const bool initial=!last;
  const float dt=initial?.1f:std::clamp(float(now-last)*.001f,0.f,.25f);
  last=now;position=c.elapsed;
  if(c.audioValid){
   const float e=lyra_music_signal::unit(c.energy);
   if(initial){energy=baseline=e;}
   const float old=energy;
   energy+=(e-energy)*(1.f-std::exp(-dt/.4f));
   baseline+=(e-baseline)*(1.f-std::exp(-dt/4.f));
   trend+=( (dt>0?(energy-old)/dt:0)-trend)*(1.f-std::exp(-dt/.7f));
  }else{energy=baseline=trend=0;}
  auto cue=c;cue.energy=energy;
  Phase candidate=lyra_cine_smart::phase(cue);
  if(c.audioValid&&candidate!=Phase::Outro&&candidate!=Phase::Intro&&candidate!=Phase::Dense){
   if(energy>.65f&&energy-baseline>.10f)candidate=Phase::Climax;
   else if(energy>.36f&&trend>.10f&&energy-baseline>.06f)candidate=Phase::Build;
   else if(c.futureEnergy>=.65f&&c.futureEnergy-energy>.22f&&energy>.25f)candidate=Phase::Build;
  }
  if(initial||(!c.audioValid&&(phase==Phase::Build||phase==Phase::Climax||phase==Phase::Quiet))){phase=pending=candidate;pendingSince=now;}
  if(candidate!=pending){pending=candidate;pendingSince=now;}
  if(now>=pendingSince&&now-pendingSince>=900)phase=pending;
  return phase;
 }
 int family(const lyra_cine_smart::Cue& c)const{
  switch(phase){
   case Phase::Intro:case Phase::Outro:case Phase::Instrumental:return 2;
   case Phase::Quiet:case Phase::Dense:return 1;
   case Phase::Build:case Phase::Climax:return 3;
   case Phase::Vocal:return 0;
   default:return lyra_cine_smart::preferredFamily(c);
  }
 }
};
struct Timeline {
 int beat=-1,phrase=-1,lyric=-1,plannedFamily=-1;
};
inline Timeline plan(const lyra_cine_smart::Cue& c,const lyra_music_signal::Sample& s,uint64_t now,int family){
 Timeline p{};p.plannedFamily=family;
 const int64_t horizon=int64_t(c.elapsed)+5000;
 const auto inside=[&](int t){return t>c.elapsed&&t<=horizon&&(c.trackDuration<=0||t<=c.trackDuration);};
 const int beat=c.audioValid?lyra_music_signal::nextBeatMs(s,now,c.elapsed):-1;
 if(inside(beat))p.beat=beat;
 if(c.timed&&inside(c.phraseEnd))p.phrase=c.phraseEnd;
 if(c.timed&&inside(c.next))p.lyric=c.next;
 return p;
}
inline uint64_t alignDuration(uint64_t duration,const Timeline& p,const lyra_music_signal::Sample& s,int position){
 if(p.beat<=position||!std::isfinite(s.bpm)||s.bpm<45.f||s.bpm>220.f)return duration;
 const double period=60000.0/s.bpm,first=p.beat-position;
 // Never shorten an audited motion path. At most 250 ms of extension.
 const double grid=first+std::max(0.0,std::ceil((double(duration)-first)/period))*period;
 const auto extension=uint64_t(std::max(0.0,std::round(grid-double(duration))));
 return duration+(extension<=250?extension:0);
}
// Movement signatures are distinct from the original UI shot families.
inline int motionSignature(int shot){
 switch(shot){
 case 5:case 12:case 16:case 24:case 28:case 34:return 1; // rising / crane
 case 6:case 7:case 10:case 33:case 37:return 2; // push
 case 8:case 15:case 27:case 31:case 38:return 3; // retreat
 case 11:case 17:case 21:case 22:case 25:case 29:case 35:case 39:return 4; // sweep
 case 18:case 20:case 23:case 30:return 5; // oscillating
 case 19:case 26:case 32:case 36:return 6; // intimate drift
 default:return 0; // orbit
 }
}
// Mood bias is deliberately smaller than safety and repetition penalties.
inline float moodShotBias(int mood,int shot,Phase phase){
 const int signature=motionSignature(shot),family=lyra_cine::family(shot);
 const bool dense=phase==Phase::Dense;
 switch(mood){
 case 1:return signature==6||signature==3?.75f:signature==5?-.70f:0.f;
 case 2:return dense?0.f:signature==2||signature==4?.70f:0.f;
 case 3:return family==2||signature==1?.70f:signature==5?-.55f:0.f;
 case 4:return dense?0.f:signature==1||signature==4?.80f:0.f;
 case 5:return signature==6||signature==0?.65f:signature==5?-1.f:0.f;
 default:return 0.f;
 }
}
struct ShotMemory {
 std::array<int,8> recent{{-1,-1,-1,-1,-1,-1,-1,-1}};
 int cursor=0;
 int select(uint32_t& seed,int preferred,Phase phase,bool terrainRestricted,int previous,int mood=0,const lyra_cine_v2::Context& context={}){
  int best=-1;float bestScore=-std::numeric_limits<float>::infinity();
  for(int i=0;i<lyra_cine::shotCount;++i){
   if(i==previous)continue;
   bool tooRecent=false;
   for(int age=0;age<3;++age)if(recent[(cursor-1-age+int(recent.size()))%int(recent.size())]==i){tooRecent=true;break;}
   if(tooRecent)continue;
   const int family=lyra_cine::family(i);
   float score=(family==preferred?2.4f:0.f)+moodShotBias(mood,i,phase)+lyra_cine_v2::shotBias(context,i,mood,phase);
   for(int j=0;j<int(recent.size());++j)if(recent[j]==i){
    const int age=(cursor-1-j+int(recent.size()))%int(recent.size());
    score-=4.5f-.30f*age;
   }
   if(previous>=0&&family==lyra_cine::family(previous))score-=.65f;
   if(previous>=0&&motionSignature(i)==motionSignature(previous))score-=1.15f;
   // A strong repeated motion pattern can feel repetitive even when the
   // shot IDs differ. Encourage a complementary movement after two alike.
   const int prior=recent[(cursor-2+int(recent.size()))%int(recent.size())];
   if(previous>=0&&prior>=0&&motionSignature(previous)==motionSignature(prior)&&motionSignature(i)==motionSignature(previous))score-=2.5f;
   // Protect lyric-heavy sections from oscillating movement; keep an
   // instrumental/climax choice expressive without forcing a fixed path.
   const int signature=motionSignature(i);
   if(phase==Phase::Dense&&signature==5)score-=1.2f;
   // Favor legible motion during vocal passages; avoid abrupt direction reversals.
   if(phase==Phase::Vocal&&signature==5)score-=.65f;
   if((phase==Phase::Dense||phase==Phase::Quiet)&&signature==6)score+=.45f;
   if(phase==Phase::Climax&&signature==4)score+=.40f;
   if(phase==Phase::Instrumental&&(signature==1||signature==4))score+=.45f;
   for(int age=0;age<3;++age){const int last=recent[(cursor-1-age+int(recent.size()))%int(recent.size())];if(last>=0&&motionSignature(i)==motionSignature(last))score-=.30f*float(3-age);}
   if((phase==Phase::Quiet||phase==Phase::Dense)&&(i==7||i==19||i==25||i==26||i==30))score+=1.3f;
   if((phase==Phase::Intro||phase==Phase::Outro)&&(i==8||i==15||i==27||i==31))score+=1.2f;
   if((phase==Phase::Build||phase==Phase::Climax)&&(i==5||i==6||i==12||i==17||i==22))score+=1.2f;
   if(terrainRestricted&&(family==2||i==3||i==5))score-=4.f;
   score+=float(lyra_cine::randomNext(seed)%1000)*.0012f;
   if(score>bestScore){bestScore=score;best=i;}
  }
  if(best<0)best=0;
  recent[cursor]=best;cursor=(cursor+1)%int(recent.size());return best;
 }
};
}
