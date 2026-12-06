#pragma once
#include <cstdint>
#include <string_view>
namespace lyra_device {
enum class Tier:int{Low=0,Mid=1,High=2};
// Conservative exact SoC hints, never a synthetic benchmark. Unknown hardware
// stays at balanced quality until the user opts in; RAM/core limits win.
inline Tier socHint(std::string_view soc){
    if(soc=="SM6225"||soc=="MT6769"||soc=="MT6768")return Tier::Low;
    if(soc=="SM8550"||soc=="SM8650"||soc=="SM8750"||soc=="MT6897"||soc=="MT6985"||soc=="MT6989"||soc=="MT6991")return Tier::High;
    return Tier::Mid;
}
inline Tier classify(uint64_t ramMiB,unsigned cores,std::string_view soc={}){
    if((ramMiB>0&&ramMiB<3500)||(cores>0&&cores<=4)||socHint(soc)==Tier::Low)return Tier::Low;
    if(ramMiB>=7000&&cores>=8&&socHint(soc)==Tier::High)return Tier::High;
    return Tier::Mid;
}
inline bool modernDefault(Tier tier,bool supported){return supported&&tier!=Tier::Low;}
inline int qualityFloor(Tier tier){return tier==Tier::Low?2:tier==Tier::Mid?1:0;}
inline int engineDefault(Tier tier){return static_cast<int>(tier);}
}
