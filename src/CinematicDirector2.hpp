#pragma once
#include "CinematicScenes.hpp"
#include "CinematicSmart.hpp"
#include "SharedMusicSignal.hpp"
namespace lyra_cine_v2 {
using Phase=lyra_cine_smart::Phase;
inline float unit(float x){return lyra_music_signal::unit(x);}
enum class Hologram : int {None=0,Intro=1,Outro=2};
// Outro anticipation permits a path to prepare before the short actual card.
inline Hologram hologramIntent(bool enabled,bool intro,bool playing,bool vocal,int elapsed,int total,int openingSeconds,int mode=0){
    if(!enabled||!intro||!playing||elapsed<0||mode==2)return Hologram::None;
    if(mode!=1&&total>=15000&&elapsed<total&&total-elapsed<=9000)return Hologram::Outro;
    if(!vocal&&elapsed<1000*std::clamp(openingSeconds,1,20))return Hologram::Intro;
    return Hologram::None;
}
struct Context {
    bool active=false,fresh=false,vocal=false;
    float energy=0,bass=0,tempo=0,density=0;
    unsigned sky=0;int pressure=0;
    int remainingMs=-1,nextLyricMs=-1;
    Hologram holo=Hologram::None;
};
inline Context context(const lyra_cine_smart::Cue& cue,const lyra_music_signal::Sample& signal,uint64_t now,unsigned sky,int pressure){
    Context c;c.active=true;c.fresh=cue.audioValid&&signal.fresh(now);c.vocal=cue.timed&&cue.vocal;
    c.energy=c.fresh?unit(cue.energy):0.f;c.bass=c.fresh?unit(signal.bass):0.f;
    c.tempo=c.fresh&&signal.tempoReady(now)?unit((signal.bpm-65.f)/110.f):0.f;
    c.density=c.vocal?unit(lyra_cine_smart::density(cue)/5.f):0.f;
    c.sky=sky&31u;c.pressure=std::clamp(pressure,0,2);
    c.remainingMs=cue.trackDuration>0?int(std::clamp<int64_t>(int64_t(cue.trackDuration)-cue.elapsed,0,2147483647)):-1;
    c.nextLyricMs=cue.timed&&cue.next>=cue.elapsed?int(std::clamp<int64_t>(int64_t(cue.next)-cue.elapsed,0,2147483647)):-1;
    c.holo=static_cast<Hologram>(std::clamp(cue.hologramStage,0,2));
    return c;
}
inline int family(const Context& c,int fallback){
    if(!c.active)return fallback;
    if(c.holo==Hologram::Intro&&!c.vocal)return 1;
    if(c.holo==Hologram::Outro&&c.density<.7f)return 2;
    if(c.density>.68f)return 1;
    if(!c.vocal&&c.sky&&c.pressure<2)return (c.sky&2u)&&c.energy>.50f?3:2;
    if(c.fresh&&!c.vocal&&c.energy>.72f&&c.tempo>.45f)return 3;
    return fallback;
}
inline float shotBias(const Context& c,int shot,int mood,Phase phase){
    if(!c.active)return 0.f;
    const bool sky=shot==28||shot==34||shot==38||shot==15||shot==24;
    const bool intimate=shot==32||shot==33||shot==19||shot==26||shot==7;
    const bool tracking=shot==35||shot==39||shot==17||shot==29;
    const bool wide=shot==38||shot==34||shot==27||shot==15||shot==31;
    const bool card=shot==36||shot==37;
    float score=0.f;
    if(card)score+=(c.holo==Hologram::Intro&&!c.vocal)?3.6f:c.holo==Hologram::Outro?1.65f:-1.4f;
    if(c.holo==Hologram::Outro&&wide)score+=2.0f;
    if(c.sky&&!c.vocal&&sky)score+=1.1f;
    if(c.vocal){score+=intimate?1.3f*c.density:0.f;score-=tracking?1.2f*c.density:0.f;}
    if(c.fresh&&tracking&&!c.vocal)score+=1.10f*(.5f*c.energy+.3f*c.bass+.2f*c.tempo);
    if(c.fresh&&c.energy>.76f&&c.tempo>.7f&&tracking)score-=.45f;
    if(c.nextLyricMs>=0&&c.nextLyricMs<1800&&tracking)score-=.9f;
    if(mood==1||mood==5)score+=intimate?.55f:tracking?-.6f:0.f;
    if(mood==3)score+=sky?.65f:tracking?-.45f:0.f;
    if(mood==2&&!c.vocal&&tracking)score+=.65f;
    if(phase==Phase::Quiet&&intimate)score+=.45f;
    if(c.pressure>=2&&tracking)score-=.75f;
    return std::clamp(score,-3.f,4.5f);
}
inline bool specialCut(const Context& c,int used,uint64_t age,uint64_t duration){
    return c.active&&c.holo!=Hologram::None&&int(c.holo)!=used&&!c.vocal&&
           (c.nextLyricMs<0||c.nextLyricMs>=1200)&&
           (c.holo!=Hologram::Outro||c.remainingMs>=3500)&&
           age>=6500&&duration>age&&duration-age>=3000;
}
struct Look {float dolly=1.f,roll=1.f,framing=1.f,aim=0.f;};
inline Look target(const Context& c,int mood,int dynamics){
    if(!c.active||c.pressure>=2)return {};
    const float g=unit(float(dynamics)/100.f)*(c.pressure==1?.5f:1.f);
    const float moodGain=mood==1?.60f:mood==2?1.20f:mood==3?.75f:mood==5?.35f:1.f;
    const float energy=c.fresh?(.5f*c.energy+.3f*c.bass+.2f*c.tempo):0.f;
    const float focus=c.vocal?(.35f+.65f*c.density):0.f;
    const float spectacle=(1.f-focus)*std::min(energy,.82f);
    return {1.f+g*moodGain*(.04f*spectacle-.025f*focus),
            1.f- g*(.42f*focus+(mood==1?.15f:0.f)),
            1.f-g*.25f*focus,
            g*(c.holo==Hologram::Intro?.035f:c.holo==Hologram::Outro?.07f:0.f)};
}
inline Look approach(Look old,Look next,float dt){
    const float w=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,100.f)/280.f);
    auto b=[&](float a,float v){return a+(v-a)*w;};
    return {b(old.dolly,next.dolly),b(old.roll,next.roll),b(old.framing,next.framing),b(old.aim,next.aim)};
}
// Hologram stays out of the upper lyric rows during vocals, with a stable
// lower lane; no forced world anchor or camera teleport is introduced.
inline float lyricLane(int shot,const lyra_cine_smart::Cue& cue){
    const int f=lyra_cine::family(std::max(0,shot));
    const float dense=cue.vocal?unit(lyra_cine_smart::density(cue)/5.f):0.f;
    const float base=f==2?.30f:f==1?.34f:.32f;
    return std::clamp(base+.035f*dense+((shot==36||shot==37)?.035f:0.f),.28f,.39f);
}
inline float lyricMotionGain(int shot,const lyra_cine_smart::Cue& cue,int pressure){
    const float dense=cue.vocal?unit(lyra_cine_smart::density(cue)/5.f):0.f;
    const float rapid=(shot==35||shot==39||shot==17)?.12f:0.f;
    return std::clamp(1.f-.32f*dense-rapid-.12f*std::clamp(pressure,0,2),.35f,1.f);
}
// Brief inter-word gaps should not make a persistent card bob or pulse.
struct VocalEnvelope {
    float value=0.f,hold=0.f;
    float update(bool vocal,float dt){
        dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
        hold=vocal?.35f:std::max(0.f,hold-dt);
        const bool focus=vocal||hold>0.f;
        value+=(float(focus)-value)*(1.f-std::exp(-dt*(focus?8.f:3.f)));
        return value;
    }
};
enum class CinematicCardMode:int {Adaptive=0,IntroOnly=1,Hidden=2};
inline bool cardVisible(int mode,int shot,float progress,bool vocal,bool opening,bool ending){
    if(mode==2||shot<0||shot>=lyra_cine::shotCount||!std::isfinite(progress))return false;
    if(vocal||progress<=.10f||progress>=.90f)return false;
    if(mode==1)return opening;
    const bool wide=shot==27||shot==31||shot==34||shot==38||shot==15;
    return (opening||ending||wide)&&progress>.12f&&progress<.88f;
}
// Entering cinematic must never show a full-size centered card first.
struct CardPresence{
    bool cinematic=false;float alpha=1.f;
    bool updateMode(bool next){if(next==cinematic)return false;cinematic=next;alpha=0.f;return true;}
    float update(bool show,float dt){
        const float w=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f)*(show?5.f:15.f));
        alpha+=(float(show)-alpha)*w;return alpha;
    }
};
inline float cardScale(float requested,float distance,float layout){
    return std::clamp(requested*layout,0.f,std::max(0.f,distance)*.145f);
}
struct CardLayout{float x=0,y=0,size=1.f;};
struct CardLayoutBlend{
    CardLayout current{};bool active=false;
    CardLayout update(CardLayout target,float dt,bool adaptive){
        if(!adaptive){current={};active=false;return current;}
        if(!active){active=true;current=target;return current;}
        const float w=1.f-std::exp(-std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f)*5.f);
        current.x+=(target.x-current.x)*w;
        current.y+=(target.y-current.y)*w;
        current.size+=(target.size-current.size)*w;
        return current;
    }
};
inline CardLayout cardLayout(float vocal,int shot,float progress,bool adaptive){
    if(!adaptive)return {};
    vocal=unit(vocal);progress=unit(progress);
    const bool card=shot==36||shot==37;
    const float drift=card?.045f*std::sin(progress*lyra_cine::pi):0.f;
    return {.30f+drift*.20f,-.19f-.025f*vocal,.56f-.08f*vocal};
}
}
