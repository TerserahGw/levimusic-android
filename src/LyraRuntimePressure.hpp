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
