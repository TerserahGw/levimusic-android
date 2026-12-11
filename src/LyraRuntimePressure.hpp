#pragma once
#include <algorithm>
#include <cstdint>
namespace lyra_pressure {
// Android thermal status: 0 none, 1 light, 2 moderate, 3 severe, 4+ critical.
// Unknown values and unavailable memory must never invent a pressure signal.
inline int requested(int thermal,uint64_t availableMiB,uint64_t totalMiB){
    int level=thermal>=4&&thermal<=6?2:thermal>=3&&thermal<=6?1:0;
    if(totalMiB&&availableMiB<=totalMiB){
        const auto critical=std::min<uint64_t>(384,totalMiB/12);
        const auto moderate=std::min<uint64_t>(768,totalMiB/6);
        if(availableMiB<=critical)level=2;
        else if(availableMiB<=moderate)level=std::max(level,1);
    }
    return level;
}
// Conservative render-callback pressure: a stable 30 FPS is not overload.
// Ignore duplicate callbacks and world loading gaps. Escalate on sustained
// slow frames and restore one tier only after stable recovery.
struct RenderFilter {
 int level=0;float slow=0,healthy=0;
 int update(float ms,bool enabled){
  if(!enabled||ms>250.f){*this={};return level;}
  if(ms<5.f)return level;
  const int wanted=ms>=75.f?2:ms>=44.f?1:0;
  if(wanted>level){healthy=0;slow+=ms;if(slow>=350.f){++level;slow=0;}}
  else if(ms<=36.f&&level){slow=0;healthy+=ms;if(healthy>=2500.f){--level;healthy=0;}}
  else{slow=0;healthy=0;}
  return level;
 }
};
// Poll every five seconds. Escalate immediately; recover one tier only after
// three consecutive lower-pressure samples. Disabled mode is always neutral.
struct Filter {
    int level=0,healthy=0;
    int update(int wanted,bool enabled){
        if(!enabled){level=healthy=0;return level;}
        wanted=std::clamp(wanted,0,2);
        if(wanted>=level){level=wanted;healthy=0;}
        else if(++healthy>=3){--level;healthy=0;}
        return level;
    }
};
}
