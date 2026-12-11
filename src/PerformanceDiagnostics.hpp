#pragma once
#include <atomic>
#include <array>
#include <chrono>
#include <cstdint>
#include <string>
#include <algorithm>
namespace lyra_perf {
using Clock=std::chrono::steady_clock;
inline std::atomic<bool> enabled{false};
enum Slot { Camera, Terrain, Environment, Lyrics, Hud, Audio, Count };
inline std::array<std::atomic<int64_t>,Count> durationUs{},stampMs{};
inline constexpr std::array<const char*,Count> names{"Camera","Terrain","Environment","3D Lyrics","HUD","Audio poll"};
inline int64_t nowMs(){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
struct Scope {
 Slot slot;bool active=false;Clock::time_point start{};
 explicit Scope(Slot s):slot(s){
  if(!enabled.load(std::memory_order_relaxed))return;
  const auto now=nowMs(),last=stampMs[slot].load(std::memory_order_relaxed);
  if(last&&now-last<250)return;
  start=Clock::now();active=true;
 }
 ~Scope(){if(active){durationUs[slot]=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();stampMs[slot]=nowMs();}}
};
inline std::string summary(){
 if(!enabled.load())return "Performance monitor disabled";
 std::string out;const auto now=nowMs();
 for(int i=0;i<Count;++i){if(i)out+=" | ";out+=names[i];out+=": ";
  const auto stamp=stampMs[i].load();if(!stamp||now-stamp>1500){out+="idle";continue;}
  const auto us=std::max<int64_t>(0,durationUs[i].load());
  out+=std::to_string(us/1000)+"."+std::to_string((us%1000)/100)+" ms";
 }
 return out;
}
inline void set(bool on){enabled=on;if(!on){for(auto& v:stampMs)v=0;}}
}
