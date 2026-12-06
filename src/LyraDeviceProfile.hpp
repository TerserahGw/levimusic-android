#pragma once
#include <cstdint>
namespace lyra_device {
enum class Tier:int{Low=0,Mid=1,High=2};
// Conservative heuristic: physical memory and reported CPU count, not a benchmark.
inline Tier classify(uint64_t ramMiB,unsigned cores){
    if((ramMiB>0&&ramMiB<3500)||(cores>0&&cores<=4))return Tier::Low;
    if(ramMiB>=7000&&cores>=8)return Tier::High;
    return Tier::Mid;
}
inline bool modernDefault(Tier tier,bool supported){return supported&&tier!=Tier::Low;}
inline int qualityFloor(Tier tier){return tier==Tier::Low?2:tier==Tier::Mid?1:0;}
inline int engineDefault(Tier tier){return static_cast<int>(tier);}
}
