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
    // Explicit absolute dimensions: the vanilla gameplay document can have
    // a collapsed body. Percent max-width previously squeezed the panel.
    return R"JS((function(s){
      if(!document.body||!s||s.version!==1)return;
      var e=document.getElementById('lm-native-probe'),fresh=!e;
      function el(tag,id,css,parent){
        var n=document.createElement(tag);n.id=id;n.style.cssText=css;parent.appendChild(n);return n;
      }
      function get(id){return document.getElementById('lm-ambient-'+id);}
      function place(n,x,y,w,h){
        n.style.left=x+'px';n.style.top=y+'px';n.style.width=w+'px';n.style.height=h+'px';
      }
      function text(n,t){if(n.textContent!==t)n.textContent=t;}
      function time(ms){var n=Math.max(0,Math.floor((ms||0)/1000)),m=Math.floor(n/60),sec=n%60;return m+':'+(sec<10?'0':'')+sec;}
      if(fresh){
        e=el('div','lm-native-probe','position:absolute;right:16px;top:16px;width:340px;height:144px;min-width:340px;max-width:none;box-sizing:border-box;border-radius:22px;overflow:hidden;z-index:9999;pointer-events:none;color:#ffffff;font-family:sans-serif;background-color:#28354a;border:1px solid #8390ad;opacity:0;transform:translateY(-8px) scale(.94);transition:width 420ms cubic-bezier(.2,.8,.25,1.08),height 420ms cubic-bezier(.2,.8,.25,1.08),min-width 420ms cubic-bezier(.2,.8,.25,1.08),background-color 850ms ease,border-radius 350ms ease,opacity 260ms ease,transform 420ms cubic-bezier(.2,.8,.25,1.08);',document.body);
        el('div','lm-ambient-tint','position:absolute;left:0;top:0;right:0;bottom:0;background-color:#34445b;opacity:.36;transition:background-color 850ms ease;',e);
        el('div','lm-ambient-cover','position:absolute;overflow:hidden;border-radius:13px;background-color:#445778;transition:left 420ms,top 420ms,width 420ms,height 420ms,background-color 850ms;',e);
        // Cover fallback is a drawn music note, not an ASCII glyph.
        var note=el('div','lm-ambient-note','position:absolute;left:44%;top:24%;width:11%;height:50%;border-radius:2px;background-color:#ffffff;opacity:.8;',get('cover'));
        el('div','lm-ambient-notehead','position:absolute;left:24%;top:63%;width:32%;height:23%;border-radius:50%;background-color:#ffffff;opacity:.8;',get('cover'));
        el('div','lm-ambient-noteflag','position:absolute;left:49%;top:24%;width:27%;height:13%;border-radius:2px;background-color:#ffffff;opacity:.8;',get('cover'));
        el('img','lm-ambient-art0','position:absolute;left:0;top:0;width:100%;height:100%;opacity:0;transition:opacity 480ms ease;',get('cover'));
        el('img','lm-ambient-art1','position:absolute;left:0;top:0;width:100%;height:100%;opacity:0;transition:opacity 480ms ease;',get('cover'));
        el('div','lm-ambient-label','position:absolute;font-size:10px;font-weight:bold;letter-spacing:1px;color:#e2e9fa;white-space:nowrap;overflow:hidden;',e);
        el('div','lm-ambient-title','position:absolute;font-size:17px;font-weight:bold;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;transition:opacity 200ms ease;',e);
        el('div','lm-ambient-artist','position:absolute;font-size:12px;color:#e1e6ee;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;',e);
        el('div','lm-ambient-status','position:absolute;border-radius:18px;background-color:#d0dfff;transition:background-color 850ms,width 420ms,height 420ms;',e);
        el('div','lm-ambient-play','position:absolute;width:0;height:0;left:39%;top:27%;border-top:7px solid transparent;border-bottom:7px solid transparent;border-left:11px solid #162033;',get('status'));
        el('div','lm-ambient-pause0','position:absolute;left:34%;top:29%;width:4px;height:42%;border-radius:2px;background-color:#162033;',get('status'));
        el('div','lm-ambient-pause1','position:absolute;left:55%;top:29%;width:4px;height:42%;border-radius:2px;background-color:#162033;',get('status'));
        el('div','lm-ambient-rail','position:absolute;height:4px;border-radius:3px;background-color:#192335;overflow:hidden;',e);
        el('div','lm-ambient-fill','position:absolute;left:0;top:0;height:100%;width:0%;border-radius:3px;background-color:#d0dfff;transition:width 350ms linear,background-color 850ms ease;',get('rail'));
        el('div','lm-ambient-elapsed','position:absolute;font-size:10px;color:#e5ebf5;white-space:nowrap;',e);
        el('div','lm-ambient-duration','position:absolute;font-size:10px;color:#e5ebf5;text-align:right;white-space:nowrap;',e);
        e.lmArt='';e.lmSlot=0;
      }
      var small=!!s.compact;
      // Window bounds, never body percentage. Keep room for game buttons.
      var vw=Number(window.innerWidth)||0;
      var w=small?244:340;
      if(vw>=180&&vw<w+32)w=Math.max(148,vw-32);
      var h=small?70:144,cover=small?42:88,pad=small?10:14;
      var x=pad+cover+(small?10:14),status=small?28:38;
      var label=get('label'),title=get('title'),artist=get('artist');
      e.style.width=w+'px';e.style.minWidth=w+'px';e.style.height=h+'px';e.style.borderRadius=(small?18:23)+'px';
      e.style.opacity='1';e.style.transform='translateY(0px) scale(1)';
      if(s.palette&&s.palette.length>=3){
        e.style.backgroundColor=s.palette[0];
        get('tint').style.backgroundColor=s.palette[1];
        get('cover').style.backgroundColor=s.palette[1];
        get('status').style.backgroundColor=s.palette[2];
        get('fill').style.backgroundColor=s.palette[2];
      }
      place(get('cover'),pad,small?9:14,cover,cover);
      place(label,x,14,Math.max(30,w-x-54),14);
      label.style.display=small?'none':'block';text(label,'AURELIS  /  NOW PLAYING');
      var tw=Math.max(30,w-x-status-pad-8);
      place(title,x,small?10:35,tw,small?19:24);title.style.fontSize=small?'13px':'17px';
      place(artist,x,small?31:62,tw,17);artist.style.fontSize=small?'10px':'12px';
      text(title,s.title||'No track');text(artist,s.artist||'LeviMusic');
      place(get('status'),w-pad-status,small?15:39,status,status);
      get('play').style.display=s.playing?'none':'block';
      get('pause0').style.display=s.playing?'block':'none';get('pause1').style.display=s.playing?'block':'none';
      place(get('rail'),pad,small?59:113,w-pad*2,small?3:5);
      place(get('elapsed'),pad,125,70,13);place(get('duration'),w-pad-70,125,70,13);
      get('elapsed').style.display=small?'none':'block';get('duration').style.display=small?'none':'block';
      text(get('elapsed'),time(s.elapsed));text(get('duration'),time(s.duration));
      get('fill').style.width=Math.max(0,Math.min(100,s.duration>0?s.elapsed/s.duration*100:0))+'%';
      var art=typeof s.art==='string'&&s.art.indexOf('data:image/png;base64,')===0?s.art:'';
      if(e.lmArt!==art){
        e.lmArt=art;var old=get('art'+e.lmSlot);e.lmSlot=1-e.lmSlot;var next=get('art'+e.lmSlot);
        old.style.opacity='0';next.style.opacity='0';
        if(art){next.onload=function(){if(e.lmArt===art&&get('art'+e.lmSlot)===next)next.style.opacity='1';};
          next.onerror=function(){next.style.opacity='0';};next.src=art;}
      }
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
            else if(clockMs()-v.last>=400){v.last=clockMs();draw=true;}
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
