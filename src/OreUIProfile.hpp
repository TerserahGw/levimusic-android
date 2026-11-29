#pragma once
// Read-only runtime profile. No guessed calls, hooks, or UI takeover.
#include "WorldLyrics3D.hpp"
#include <dlfcn.h>
#include <android/log.h>
#include <array>
#include <atomic>
#include <chrono>
namespace lm_oreui {
inline constexpr std::string_view buildId="e96ddd68541814923c35460f8b99f27a66c51232";
struct Export {const char* name; uintptr_t elf;};
inline constexpr std::array<Export,7> exports{{
    {"_ZN6cohtml10SystemImpl10CreateViewERKNS_12ViewSettingsE",0x6fc8180},
    {"_ZN6cohtml8ViewImpl13ExecuteScriptEPKc",0x70ec888},
    {"_ZN6cohtml8ViewImpl8BindCallEPKcPNS_13IEventHandlerE",0x70f0db0},
    {"_ZN6cohtml8ViewImpl16RegisterForEventEPKcPNS_13IEventHandlerE",0x70f03f8},
    {"_ZN6cohtml8ViewImpl7LoadURLEPKc",0x70de1fc},
    {"_ZN6cohtml8ViewImpl7AdvanceEd",0x70e3dfc},
    {"_ZN6cohtml8ViewImpl7DestroyEv",0x70e69c4}
}};
enum class Renderer { Legacy, Candidate, Native };
inline std::atomic<bool> profileSupported{false};
// A verified profile is only a candidate. The owning Gameface adapter must
// acknowledge a live view AND input/route ownership before claiming native UI.
inline std::atomic<bool> nativeVisible{false};
inline std::atomic<int64_t> heartbeatMs{0};
inline int64_t clockMs(){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline void resetSession(){nativeVisible=false;heartbeatMs=0;}
inline bool confirmVisible(bool routeOwned,bool bindingsReady,bool inputOwned){
    if(!profileSupported||!routeOwned||!bindingsReady||!inputOwned){resetSession();return false;}
    heartbeatMs=clockMs();nativeVisible=true;return true;
}
inline Renderer selectedRenderer(){
    if(!profileSupported)return Renderer::Legacy;
    if(nativeVisible&&clockMs()-heartbeatMs.load()<=2200)return Renderer::Native;
    return Renderer::Candidate;
}
inline void report(){
    profileSupported=false;resetSession();
    constexpr const char* tag="LeviMusicOreUI";
    auto image=lm_world3d::findImage();
    if(!image.selected||image.selected->name!="1.26.66.1"||
       image.selected->buildId!=buildId){
        __android_log_print(ANDROID_LOG_INFO,tag,"Unsupported build or unavailable image; legacy UI retained");
        return;
    }
    void* handle=dlopen("libminecraftpe.so",RTLD_NOW|RTLD_NOLOAD);
    unsigned resolved=0;
    for(const auto& exp:exports){
        auto expected=image.base+exp.elf;
        void* symbol=dlsym(handle?handle:RTLD_DEFAULT,exp.name);
        bool ok=image.contains(expected,4,PF_R|PF_X)&&
            reinterpret_cast<uintptr_t>(symbol)==expected;
        resolved+=ok?1:0;
        __android_log_print(ok?ANDROID_LOG_INFO:ANDROID_LOG_WARN,tag,
            "%s ELF 0x%llx: %s",exp.name,static_cast<unsigned long long>(exp.elf),
            ok?"matched":"unresolved/mismatch");
    }
    if(handle)dlclose(handle);
    profileSupported=resolved==exports.size();
    __android_log_print(ANDROID_LOG_INFO,tag,
        "%u/%zu symbols matched; native UI remains disabled pending route/binding lifecycle validation",
        resolved,exports.size());
}
}
