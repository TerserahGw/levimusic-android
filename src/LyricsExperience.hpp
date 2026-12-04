#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>
namespace lm_lyrics_experience {
enum class Stage:int { Vocal=0,Intro=1,Instrumental=2,Ending=3,Preview=4 };
// Never infer an instrumental gap from character count. A line-only cue
// remains visible until the next line; only a trusted timestamp can end it.
inline int vocalEnd(int start,int next,int explicitEnd,int lastStart,int lastEnd){
    next=std::max(start+1,next);
    if(lastStart>=start-500&&lastEnd>lastStart){
        const int safeEnd=std::max(lastEnd,lastStart+420);
        return std::clamp(safeEnd+180,start+1,next);
    }
    if(explicitEnd>start)return std::clamp(explicitEnd+180,start+1,next);
    return next;
}
inline int introEnd(int firstVocal,int durationSeconds){return firstVocal>=800?std::min(firstVocal,std::clamp(durationSeconds,1,5)*1000):0;}
inline int instrumentStyle(int configured,int preset){return configured?std::clamp(configured,1,8):preset==0?6:preset==2?3:preset==3?5:preset==4?6:1;}
inline std::string_view instrumentText(int style){
 switch(style){case 1:return "♪ ♫ ♬ ♪ ♫ ♬";case 2:return "♪ ♫ ♪ ♬";case 3:return "I I I I I I I";case 4:return "♫";case 5:return "✦ ♪ ✦ ♪ ✦";case 6:return "· · ·";case 7:case 8:return "♫";default:return "♪ ♫ ♪";}
}
struct Motion {float lift=0,scale=1,side=0;};
inline Motion instrumental(int style,float seconds,int part,float strength){
 const float t=std::max(0.f,seconds),phase=t*2.f+float(part)*.8f,s=std::clamp(strength,0.f,1.f);
 Motion m;
 switch(style){
 case 1:m.side=.29f*s*std::cos(phase);m.lift=.23f*s*std::sin(phase)+.035f*s*std::sin(phase*.5f);m.scale=1.f+.05f*s*std::sin(phase);break;
 case 2:m.lift=.23f*s*std::sin(phase);m.side=.055f*s*std::sin(phase*.6f);break;
 case 3:m.scale=.65f+.65f*std::abs(std::sin(t*3.5f+float(part)*.65f));break;
 case 4:m.scale=1.f+.42f*s*std::sin(t*3.f);break;
 case 5:m.lift=.20f*s*std::sin(phase*.7f);m.side=.10f*s*std::cos(phase);m.scale=1.f+.08f*s*std::sin(phase*1.3f);break;
 case 6:m.scale=.8f+.18f*std::sin(phase);break;
 }
 return m;
}
// Shape handoffs without restarting the timed vocal or moving its anchor.
struct Handoff {float scale=1.f,lift=0.f;};
inline Handoff handoff(float progress,bool incoming){
 const float p=std::clamp(progress,0.f,1.f),s=p*p*(3.f-2.f*p);
 return incoming?Handoff{.88f+.12f*s,-.055f*(1.f-s)}:Handoff{1.f-.24f*s,.07f*s};
}
inline float transition(float age,int duration){float x=std::clamp(age/float(std::clamp(duration,250,1200)),0.f,1.f);return 1.f-x*x*(3.f-2.f*x);}
}
