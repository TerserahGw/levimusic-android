#pragma once
// Exact-build, passive native Gameface rendering probe. No route replacement,
// native input ownership, custom handler vtable or game asset modification.
#include "OreUIProfile.hpp"
#include <map>
#include <thread>
#include <mutex>
#include <functional>
#include <cstring>

namespace lm_oreui::probe {
using Load=void(*)(void*,const char*,bool);
using Advance=void(*)(void*,double);
using Destroy=void(*)(void*);
using Execute=void(*)(void*,const char*);
using Ready=bool(*)(const void*);
inline Load originalLoad=nullptr;
inline Advance originalAdvance=nullptr;
inline Destroy originalDestroy=nullptr;
inline Execute execute=nullptr;
inline Ready ready=nullptr;
inline std::atomic<bool> active{false};
inline std::mutex mu;
inline std::mutex lifecycle;
inline void* loadTarget=nullptr;
inline void* advanceTarget=nullptr;
inline void* destroyTarget=nullptr;
inline bool installed=false;
using Snapshot=std::string(*)();
inline Snapshot snapshot=nullptr;
struct View {std::thread::id thread;int64_t last=0;bool mounted=false;uint64_t generation=0;};
inline std::map<void*,View> views;
inline uint64_t generation=0;

inline bool gameplayURL(std::string_view url){
    if(auto i=url.find_first_of("?#");i!=std::string_view::npos)url=url.substr(0,i);
    for(auto path:{"/hbui/gameplay.html","/hbui/gameplay-react.html","/hbui/gameplay-solid.html"}){
        if(url.ends_with(path))return true;
    }
    return false;
}
inline constexpr const char* removeScript=
    "(function(){var e=document.getElementById('lm-native-probe');if(e&&e.parentNode)e.parentNode.removeChild(e);})()";
inline std::string renderScript(const std::string& state){
    // Only serialized native data is appended. No arbitrary user-supplied JS.
    return R"JS((function(s){
        if(!document.body||!s||s.version!==1)return;
        var e=document.getElementById('lm-native-probe');
        if(!e){
          e=document.createElement('div');e.id='lm-native-probe';
          e.style.cssText='position:absolute;right:12px;top:12px;width:260px;max-width:42%;padding:12px;border-radius:16px;color:#fff;z-index:9999;pointer-events:none;font-family:sans-serif;overflow:hidden;transition:background-color 400ms ease,width 360ms cubic-bezier(.2,.8,.3,1.1);background-color:#34445b;';
          var label=document.createElement('div');label.textContent='LEVI MUSIC · NATIVE ORE UI TEST';label.style.cssText='font-size:11px;opacity:.8;margin-bottom:6px;';
          var title=document.createElement('div');title.id='lm-native-title';title.style.cssText='font-size:16px;font-weight:bold;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;';
          var artist=document.createElement('div');artist.id='lm-native-artist';artist.style.cssText='font-size:12px;opacity:.85;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;';
          var rail=document.createElement('div');rail.style.cssText='height:4px;background-color:#27303e;border-radius:4px;margin-top:9px;overflow:hidden;';
          var fill=document.createElement('div');fill.id='lm-native-fill';fill.style.cssText='height:4px;width:0%;background-color:#d0dfff;transition:width 350ms linear;';rail.appendChild(fill);
          e.appendChild(label);e.appendChild(title);e.appendChild(artist);e.appendChild(rail);document.body.appendChild(e);
        }
        e.style.width=s.compact?'190px':'260px';
        if(s.palette&&s.palette[0])e.style.backgroundColor=s.palette[0];
        var title=document.getElementById('lm-native-title'),artist=document.getElementById('lm-native-artist'),fill=document.getElementById('lm-native-fill');
        title.textContent=(s.playing?'▶ ':'')+(s.title||'No track');
        artist.textContent=s.artist||'Legacy controls active';
        fill.style.width=Math.max(0,Math.min(100,s.duration>0?s.elapsed/s.duration*100:0))+'%';
        if(s.palette&&s.palette[2])fill.style.backgroundColor=s.palette[2];
    })()JS"+state+");";
}
inline void loadHook(void* view,const char* url,bool force){
    // Record the game-owned page only; never alter its URL.
    {
        std::lock_guard lock(mu);
        views.erase(view);
        if(active&&url&&gameplayURL(url)&&views.size()<32){
            views.emplace(view,View{std::this_thread::get_id(),0,false,++generation});
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Observed game-owned gameplay view");
        }
    }
    originalLoad(view,url,force);
}
inline void advanceHook(void* view,double delta){
    // Before the original tick, so a destruction during Advance cannot leave
    // us dereferencing a stale receiver afterwards. No game calls from worker.
    bool draw=false,remove=false;
    uint64_t gen=0;
    {
        std::lock_guard lock(mu);
        auto it=views.find(view);
        if(it!=views.end()&&it->second.thread==std::this_thread::get_id()){
            auto& v=it->second;gen=v.generation;
            if(!active){remove=v.mounted;views.erase(it);}
            else if(clockMs()-v.last>=750){v.last=clockMs();draw=true;}
        }
    }
    if(remove&&execute&&ready&&ready(view))execute(view,removeScript);
    if(draw&&active&&execute&&ready&&snapshot&&ready(view)){
        try{
            auto data=snapshot();
            if(data.size()>2&&data.size()<65536){
                auto js=renderScript(data);
                execute(view,js.c_str());
                std::lock_guard lock(mu);
                auto it=views.find(view);
                if(it!=views.end()&&it->second.generation==gen){
                    if(!it->second.mounted)
                        __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Submitted native Gameface visual probe; inspect screen");
                    it->second.mounted=true;
                }
            }
        }catch(...){active=false;}
    }
    originalAdvance(view,delta);
}
inline void destroyHook(void* view){
    {std::lock_guard lock(mu);views.erase(view);}
    originalDestroy(view);
}

inline bool fingerprint(const lm_world3d::Image& image,uintptr_t elf,const std::array<uint32_t,4>& words){
    uintptr_t p=image.base+elf;
    return image.contains(p,sizeof(words),PF_R|PF_X)&&std::memcmp(reinterpret_cast<const void*>(p),words.data(),sizeof(words))==0;
}
inline bool start(Snapshot cb){
    std::lock_guard lock(lifecycle);
    if(!profileSupported||!cb)return false;
    if(installed){active=true;return true;}
    auto image=lm_world3d::findImage();
    if(!image.selected||image.selected->buildId!=buildId)return false;
    // Exact original instruction words from oreui_abi.txt.
    if(!fingerprint(image,0x70de204,{0xa9ba7bfd,0xa9016ffc,0xa90267fa,0xa9035ff8})||
       !fingerprint(image,0x70e3dfc,{0xd10403ff,0xa90a7bfd,0xa90b6ffc,0xa90c67fa})||
       !fingerprint(image,0x70e69c4,{0xa9bb6ffe,0xa90167fa,0xa9025ff8,0xa90357f6})||
       !fingerprint(image,0x70ec888,{0xd10383ff,0xa9087bfd,0xa9096ffc,0xa90a67fa})){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Probe instruction mismatch; legacy retained");return false;
    }
    void* handle=dlopen("libminecraftpe.so",RTLD_NOW|RTLD_NOLOAD);
    void* symbol=dlsym(handle?handle:RTLD_DEFAULT,"_ZNK6cohtml8ViewImpl18IsReadyForBindingsEv");
    if(handle)dlclose(handle);
    if(reinterpret_cast<uintptr_t>(symbol)!=image.base+0x70f4598||
       !image.contains(image.base+0x70f4598,32,PF_R|PF_X)){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Ready check unresolved; legacy retained");return false;
    }
    ready=reinterpret_cast<Ready>(symbol);
    execute=reinterpret_cast<Execute>(image.base+0x70ec888);
    snapshot=cb;
    loadTarget=reinterpret_cast<void*>(image.base+0x70de204);
    advanceTarget=reinterpret_cast<void*>(image.base+0x70e3dfc);
    destroyTarget=reinterpret_cast<void*>(image.base+0x70e69c4);
    if(pl::memory::hook(destroyTarget,reinterpret_cast<void*>(&destroyHook),reinterpret_cast<void**>(&originalDestroy))!=0)return false;
    if(pl::memory::hook(advanceTarget,reinterpret_cast<void*>(&advanceHook),reinterpret_cast<void**>(&originalAdvance))!=0){
        pl::memory::unhook(destroyTarget,reinterpret_cast<void*>(&destroyHook));return false;
    }
    if(pl::memory::hook(loadTarget,reinterpret_cast<void*>(&loadHook),reinterpret_cast<void**>(&originalLoad))!=0){
        pl::memory::unhook(advanceTarget,reinterpret_cast<void*>(&advanceHook));
        pl::memory::unhook(destroyTarget,reinterpret_cast<void*>(&destroyHook));return false;
    }
    installed=true;active=true;
    __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Native passive probe installed; open an actual gameplay Ore UI screen");
    return true;
}
inline void stop(){active=false;}
inline void unload(){
    stop();std::lock_guard lock(lifecycle);
    if(!installed)return;
    pl::memory::unhook(loadTarget,reinterpret_cast<void*>(&loadHook));
    pl::memory::unhook(advanceTarget,reinterpret_cast<void*>(&advanceHook));
    pl::memory::unhook(destroyTarget,reinterpret_cast<void*>(&destroyHook));
    {std::lock_guard state(mu);views.clear();}
    installed=false;
}
}
