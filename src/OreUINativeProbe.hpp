#pragma once
// Exact-build Gameface host for Minecraft 1.26.66.1. The host attaches to the
// persistent Ore UI document (index.html) and falls back to gameplay documents
// only when needed. It never replaces or patches Minecraft assets on disk.
#include "OreUIProfile.hpp"
#include "OreUIBundle.hpp"
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <cstring>
#include <new>

namespace lm_oreui::probe {
using Load=void(*)(void*,const char*,bool);
using Advance=void(*)(void*,double);
using Destroy=void(*)(void*);
using Execute=void(*)(void*,const char*);
using Ready=bool(*)(const void*);
using Bind=void*(*)(void*,const char*,void*);
using Snapshot=std::string(*)();
using IsOpen=bool(*)();
using Command=bool(*)(std::string_view,std::string,std::string_view);

inline Load originalLoad=nullptr;
inline Advance originalAdvance=nullptr;
inline Destroy originalDestroy=nullptr;
inline Execute execute=nullptr;
inline Ready ready=nullptr;
inline Bind bindCall=nullptr;
inline Snapshot snapshot=nullptr;
inline IsOpen isOpen=nullptr;
inline Command command=nullptr;
inline std::atomic<bool> active{false};
inline std::mutex mu;
inline std::mutex lifecycle;
inline void* loadTarget=nullptr;
inline void* advanceTarget=nullptr;
inline void* destroyTarget=nullptr;
inline void* gamefaceAllocator=nullptr;
inline std::atomic<bool> installed{false};
inline std::atomic<bool> openPending{false};
inline void* primary=nullptr;
inline uint64_t generation=0;

// Minimal ABI declarations from Gameface 3.2.1.2. BindCall owns the handler.
// The Binder call below uses its verified interface slot for ReadAsString.
struct ArgumentsBinder {
    virtual ~ArgumentsBinder()=default;
    virtual void* ResultBegin()=0;
    virtual void ResultEnd()=0;
    virtual void ResultVoid()=0;
    virtual void* GetArgument(int)=0;
    virtual int GetArgumentsCount() const=0;
    virtual bool HasError() const=0;
};
struct EventHandler {
    virtual ~EventHandler()=default;
    virtual void Invoke(ArgumentsBinder*)=0;
    virtual const void* GetTarget()=0;
    virtual void SetTarget(void*)=0;
};
inline void acknowledgeHost(void* view);
inline bool readString(void* binder,std::string& out){
    if(!binder)return false;
    auto vtable=*reinterpret_cast<void***>(binder);
    if(!vtable)return false;
    // Binder: two destructor slots followed by the documented virtual methods.
    // ReadAsString is method 73, therefore Itanium ABI slot 74.
    using Fn=void(*)(void*,const char*&,size_t&);
    auto fn=reinterpret_cast<Fn>(vtable[74]);
    const char* bytes=nullptr;size_t size=0;
    fn(binder,bytes,size);
    if(!bytes||size>4096)return false;
    out.assign(bytes,size);return true;
}
struct CommandHandler final:EventHandler {
    explicit CommandHandler(void* owner):owner(owner){}
    void* owner=nullptr;
    void* target=nullptr;
    void Invoke(ArgumentsBinder* args) override {
        // Reaching this exact named handler is itself the authoritative
        // JavaScript -> C++ acknowledgement; do not depend on argument
        // conversion before transferring menu ownership.
        acknowledgeHost(owner);
        std::string action,value,setting;
        bool okay=args&&args->GetArgumentsCount()>=1&&readString(args->GetArgument(0),action);
        if(okay&&args->GetArgumentsCount()>1)okay=readString(args->GetArgument(1),setting);
        if(okay&&args->GetArgumentsCount()>2)okay=readString(args->GetArgument(2),value);
        bool accepted=okay&&action.size()<=32&&setting.size()<=48&&value.size()<=2048&&
            action.find_first_of("\r\n\0")==std::string::npos&&
            setting.find_first_of("\r\n\0")==std::string::npos&&
            value.find('\0')==std::string::npos&&command&&command(action,std::move(value),setting);
        if(!accepted)__android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Rejected UI command");
        if(args)args->ResultVoid();
    }
    const void* GetTarget() override{return target;}
    void SetTarget(void* value) override{target=value;}
};

// BindCall stores handlers in a TaggedDeleter<..., MemTagsType::Scripting>
// and later releases them through Gameface's IAllocator. Allocating the handler
// with the process-wide C++ allocator corrupts that ownership boundary when a
// view is destroyed/reloaded (Scudo reports a misaligned pointer). Construct it
// directly in memory supplied by the exact allocator that BindCall uses.
inline CommandHandler* makeCommandHandler(void* owner){
    if(!gamefaceAllocator)return nullptr;
    auto vtable=*reinterpret_cast<void***>(gamefaceAllocator);
    if(!vtable||!vtable[0])return nullptr;
    using Allocate=void*(*)(void*,unsigned,int);
    void* memory=reinterpret_cast<Allocate>(vtable[0])(
        gamefaceAllocator,static_cast<unsigned>(sizeof(CommandHandler)),17);
    return memory?new(memory) CommandHandler(owner):nullptr;
}

struct View {
    std::thread::id thread;
    int64_t observed=0,lastAdvance=0,lastPublish=0;
    int priority=0;
    bool bundle=false,bound=false,mounted=false,acknowledged=false;
    uint64_t generation=0;
};
inline std::map<void*,View> views;
inline void acknowledgeHost(void* view){
    bool accepted=false;
    {
        std::lock_guard lock(mu);
        auto it=views.find(view);
        if(it!=views.end()&&it->second.priority==3&&it->second.bound&&it->second.mounted){
            it->second.acknowledged=true;accepted=true;
        }
    }
    if(accepted){
        lm_oreui::confirmVisible(true,true,true);
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Visible gameplay host acknowledged JavaScript input");
    }
}
inline bool shouldOwnMenu(){
    if(!active||!installed.load()||!profileSupported)return false;
    const int64_t now=clockMs();
    std::lock_guard lock(mu);
    for(const auto& [_,view]:views){
        if(now-view.lastAdvance>2200)continue;
        if(view.acknowledged)return true;
        // Once the gameplay document has both the command binding and the
        // LeviMusic bundle, it is the intended menu owner even if the first
        // JavaScript handshake raced Gameface's binding registration. The
        // bundle retries that handshake; falling back here would reopen the
        // legacy panel underneath a healthy native host.
        if(view.priority==3&&view.bound&&view.bundle&&view.mounted)return true;
        // Do not flash the legacy menu while a newly observed gameplay route
        // is still mounting/binding. If JavaScript never acknowledges within
        // five seconds, normal legacy fallback becomes available again.
        if(view.priority==3&&now-view.observed<=5000)return true;
    }
    return false;
}
inline void requestOpen(){openPending=true;}
inline int documentPriority(std::string_view url){
    if(auto i=url.find_first_of("?#");i!=std::string_view::npos)url=url.substr(0,i);
    // The gameplay document owns the visible in-world surface and input. The
    // persistent index document is only a shell/fallback and may keep ticking
    // while remaining invisible, so it must never outrank gameplay.
    if(url.ends_with("/hbui/gameplay.html")||url.ends_with("/hbui/gameplay-react.html")||
       url.ends_with("/hbui/gameplay-solid.html"))return 3;
    if(url.ends_with("/hbui/index.html"))return 1;
    return 0;
}
inline constexpr const char* removeScript=
    "(function(){if(window.LeviMusicOreUI)window.LeviMusicOreUI.destroy();"
    "var e=document.querySelector('.lm-root');if(e)e.remove();})()";
inline std::string publishScript(const std::string& state,bool opened){
    return "(function(){if(window.LeviMusicOreUI){window.LeviMusicOreUI.publish("+state+
        ");window.LeviMusicOreUI.sync("+(opened?"true":"false")+");}})()";
}
inline void loadHook(void* view,const char* url,bool force){
    {
        std::lock_guard lock(mu);
        if(primary==view)primary=nullptr;
        views.erase(view);
        const int priority=url?documentPriority(url):0;
        if(active&&priority){
            const auto now=clockMs();
            views.emplace(view,View{std::this_thread::get_id(),now,now,0,priority,false,false,false,false,++generation});
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Observed Ore UI host document (priority %d)",priority);
        }
    }
    originalLoad(view,url,force);
}
inline void advanceHook(void* view,double delta){
    bool use=false,remove=false,inject=false,bind=false,publish=false,opened=false,openNow=false;
    uint64_t gen=0;
    const int64_t now=clockMs();
    {
        std::lock_guard lock(mu);
        auto it=views.find(view);
        if(it!=views.end()&&it->second.thread==std::this_thread::get_id()){
            auto& item=it->second;item.lastAdvance=now;gen=item.generation;
            if(!active){remove=item.mounted;views.erase(it);if(primary==view)primary=nullptr;}
            else {
                auto p=views.find(primary);
                const bool stale=p==views.end()||now-p->second.lastAdvance>900;
                if(stale||primary==view||item.priority>p->second.priority)primary=view;
                use=primary==view;
                if(use&&ready&&ready(view)){
                    bind=!item.bound;inject=!item.bundle;
                    publish=now-item.lastPublish>=250;
                    if(publish)item.lastPublish=now;
                }
            }
        }
    }
    if(remove&&execute&&ready&&ready(view))execute(view,removeScript);
    if(use&&ready&&ready(view)){
        if(bind&&bindCall){
            if(auto* handler=makeCommandHandler(view)){
                bindCall(view,"LeviMusicCommand",handler);
                std::lock_guard lock(mu);auto it=views.find(view);
                if(it!=views.end()&&it->second.generation==gen)it->second.bound=true;
                __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","JavaScript-C++ command binding installed");
            }else{
                __android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Gameface allocator unavailable; binding skipped");
            }
        }
        if(inject&&execute){
            // Mark the route before ExecuteScript: engine.whenReady may resolve
            // the JavaScript acknowledgement synchronously inside this call.
            {std::lock_guard lock(mu);auto it=views.find(view);
                if(it!=views.end()&&it->second.generation==gen){it->second.bundle=true;it->second.mounted=true;}}
            execute(view,lmOreUIBundle);
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Mounted independent LeviMusic Ore UI host");
        }
        openNow=openPending.exchange(false);
        if(openNow&&execute){
            execute(view,"(function(){if(window.LeviMusicOreUI)window.LeviMusicOreUI.open();})()");
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Delivered HUD open request to gameplay host");
        }
        if(publish&&execute&&snapshot&&isOpen){
            try{
                auto data=snapshot();opened=isOpen();
                if(data.size()>2&&data.size()<1048576){
                    auto js=publishScript(data,opened);execute(view,js.c_str());
                    bool healthy=false;
                    {std::lock_guard lock(mu);auto it=views.find(view);healthy=it!=views.end()&&it->second.bound&&it->second.bundle&&it->second.acknowledged;}
                    if(healthy)lm_oreui::confirmVisible(true,true,true);
                }
            }catch(...){lm_oreui::resetSession();}
        }
    }
    originalAdvance(view,delta);
}
inline void destroyHook(void* view){
    {std::lock_guard lock(mu);views.erase(view);if(primary==view)primary=nullptr;}
    originalDestroy(view);
}

inline bool fingerprint(const lm_world3d::Image& image,uintptr_t elf,const std::array<uint32_t,4>& words){
    uintptr_t p=image.base+elf;
    return image.contains(p,sizeof(words),PF_R|PF_X)&&std::memcmp(reinterpret_cast<const void*>(p),words.data(),sizeof(words))==0;
}
inline bool start(Snapshot state,IsOpen opened,Command commands){
    std::lock_guard lock(lifecycle);
    if(!profileSupported||!state||!opened||!commands)return false;
    snapshot=state;isOpen=opened;command=commands;
    if(installed){active=true;return true;}
    auto image=lm_world3d::findImage();
    if(!image.selected||image.selected->buildId!=buildId)return false;
    if(!fingerprint(image,0x70de204,{0xa9ba7bfd,0xa9016ffc,0xa90267fa,0xa9035ff8})||
       !fingerprint(image,0x70e3dfc,{0xd10403ff,0xa90a7bfd,0xa90b6ffc,0xa90c67fa})||
       !fingerprint(image,0x70e69c4,{0xa9bb6ffe,0xa90167fa,0xa9025ff8,0xa90357f6})||
       !fingerprint(image,0x70ec888,{0xd10383ff,0xa9087bfd,0xa9096ffc,0xa90a67fa})||
       !fingerprint(image,0x70f0db0,{0xd10203ff,0xa9027bfd,0xa9036ffc,0xa90467fa})){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Native instruction mismatch; legacy retained");return false;
    }
    void* handle=dlopen("libminecraftpe.so",RTLD_NOW|RTLD_NOLOAD);
    void* symbol=dlsym(handle?handle:RTLD_DEFAULT,"_ZNK6cohtml8ViewImpl18IsReadyForBindingsEv");
    if(handle)dlclose(handle);
    if(reinterpret_cast<uintptr_t>(symbol)!=image.base+0x70f4598||
       !image.contains(image.base+0x70f4598,32,PF_R|PF_X)){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Ready check unresolved; legacy retained");return false;
    }
    ready=reinterpret_cast<Ready>(symbol);
    // Global used by TaggedAllocator/TaggedDeleter in ViewImpl::BindCall for
    // Minecraft 1.26.66.1. The first IAllocator virtual is Allocate and the
    // third is Deallocate, matching the BindCall teardown sequence.
    if(!image.contains(image.base+0x13f9bd28,sizeof(void*),PF_R)){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Gameface allocator unresolved; legacy retained");return false;
    }
    auto allocatorHandle=*reinterpret_cast<void***>(image.base+0x13f9bd28);
    gamefaceAllocator=allocatorHandle?*allocatorHandle:nullptr;
    if(!gamefaceAllocator){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicOreUI","Gameface allocator unavailable; legacy retained");return false;
    }
    execute=reinterpret_cast<Execute>(image.base+0x70ec888);
    bindCall=reinterpret_cast<Bind>(image.base+0x70f0db0);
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
    __android_log_print(ANDROID_LOG_INFO,"LeviMusicOreUI","Independent Gameface host installed; persistent Ore UI preferred");
    return true;
}
inline void stop(){active=false;lm_oreui::resetSession();}
inline void unload(){
    stop();std::lock_guard lock(lifecycle);
    if(!installed)return;
    pl::memory::unhook(loadTarget,reinterpret_cast<void*>(&loadHook));
    pl::memory::unhook(advanceTarget,reinterpret_cast<void*>(&advanceHook));
    pl::memory::unhook(destroyTarget,reinterpret_cast<void*>(&destroyHook));
    {std::lock_guard state(mu);views.clear();primary=nullptr;}
    installed=false;openPending=false;snapshot=nullptr;isOpen=nullptr;command=nullptr;gamefaceAllocator=nullptr;
}
}
