#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>
#include <android/log.h>
#include <link.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include <atomic>
#include <array>
#include <inttypes.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>
#include <cstdarg>
#include "WorldLyricsBindings.hpp"
#include "NativeCandidate26703.hpp"
#include "NativeProbeGuard.hpp"

// Assembly probes preserve AAPCS64 arguments and tail-call the original;
// no guessed C++ prototype. Dev5 tests strictly validated camera matrices in opt-in render-scoped tests.
extern "C" {
__attribute__((visibility("hidden"))) void* finder_setup_origin=nullptr;
__attribute__((visibility("hidden"))) void* finder_transform_origin=nullptr;
void finder_setup_probe();
void finder_transform_probe();
}
namespace {
constexpr char Tag[]="AurelisCameraFinder";
constexpr std::string_view Setup66="FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9";
constexpr std::string_view Transform66="28 00 80 52 E0 03 22 1E E1 03 22 1E 02 01 22 1E E3 03 22 1E 49 00 80 52";
constexpr std::string_view Basis66="75 7A 11 BD 72 12 43 FD 10 2A 33 1E 76 7E 11 BD";
constexpr std::string_view Basis70="75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD";
constexpr uintptr_t Setup70Rva=0xad74c0c,Transform70Rva=0x8f5ab20;
constexpr std::string_view Setup70="FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9 FD C3 02 91 59 D0 3B D5 F3 03 00 AA E0 03 01 AA 28 17 40 F9 F7 03 01 AA";
using lm_world3d::Profile;
struct Image {
    uintptr_t base{};
    const ElfW(Phdr)* ph{};
    size_t count{};
    const Profile* profile{};
    bool contains(uintptr_t a,size_t n,unsigned flags) const {
        for(size_t i=0;i<count;++i){
            const auto& h=ph[i];
            if(h.p_type!=PT_LOAD||(h.p_flags&flags)!=flags)continue;
            const auto start=base+h.p_vaddr;
            if(a>=start&&a-start<=h.p_memsz&&n<=h.p_memsz-(a-start))return true;
        }
        return false;
    }
};
Image locate(){
    Image out;
    dl_iterate_phdr([](dl_phdr_info* info,size_t,void* p){
        if(!info->dlpi_name)return 0;
        std::string_view name(info->dlpi_name);
        if(name.substr(name.find_last_of('/')+1)!="libminecraftpe.so")return 0;
        auto& im=*static_cast<Image*>(p);
        im={info->dlpi_addr,info->dlpi_phdr,info->dlpi_phnum,nullptr};
        for(size_t i=0;i<im.count;++i){
            const auto& h=im.ph[i];auto at=im.base+h.p_vaddr;
            if(h.p_type!=PT_NOTE||!im.contains(at,h.p_memsz,PF_R))continue;
            std::span<const uint8_t> bytes(reinterpret_cast<const uint8_t*>(at),size_t(h.p_memsz));
            if(lm_world3d::matchesBuildId(bytes,lyra_26703::buildId))im.profile=&lyra_26703::profile;
            for(const auto& p:lm_world3d::profiles)if(lm_world3d::matchesBuildId(bytes,p.buildId))im.profile=&p;
        }
        return 1;
    },&out);
    return out;
}
bool verify(const Image& im,uintptr_t rva,std::string_view pat){
    const auto n=lm_world3d::patternBytes(pat),a=im.base+rva;
    return n&&im.contains(a,n,PF_R|PF_X)&&lm_world3d::matchesPattern({reinterpret_cast<const uint8_t*>(a),n},pat);
}
std::mutex logMutex;
FILE* report=nullptr;
void log(const char* fmt,...){
    char buf[1024];va_list args;va_start(args,fmt);vsnprintf(buf,sizeof(buf),fmt,args);va_end(args);
    __android_log_print(ANDROID_LOG_INFO,Tag,"%s",buf);
    std::lock_guard lock(logMutex);
    if(report){fprintf(report,"%s\n",buf);fflush(report);}
}
std::atomic<bool> active{false};
std::atomic<bool> armed{false},testFinished{false};
std::atomic<uint64_t> lastSample{0},frames{0};
using Render=void(*)(void*,void*,void*);
Render original=nullptr;
void* target=nullptr;
void* setupTarget=nullptr;
void* transformTarget=nullptr;
std::atomic<uint64_t> setupTotal{0},transformTotal{0};
struct Trace {uint64_t setup=0,transform=0,setupAt=0,transformAt=0; uintptr_t setupOwner=0,transformArg0=0,transformArg1=0,setupCaller=0,transformCaller=0;};
thread_local Trace trace{};
uintptr_t gameBase=0;
const Profile* profile=nullptr;
size_t forwardOffset=0,upOffset=0;
bool basisVerified=false;
bool matrixCodeVerified=false;
std::atomic<uint64_t> setupTransformA{0},setupTransformB{0};

struct Vec {float x,y,z;};
template<class T> bool readAt(uintptr_t at,T& val){
    // Called only from the render thread with the exact audited renderer ABI.
    // Readable maps reject unmapped ranges; they are not a lifetime guarantee.
    static thread_local lyra_probe::ReadableMaps maps;
    const auto now=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    if(at<0x10000||at>0x0000ffffffffffffULL-sizeof(T)||!maps.ensure(now))return false;
    return maps.read(at,val);
}
bool finite(Vec a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
bool sane(Vec a){return finite(a)&&std::abs(a.x)<4.e7f&&std::abs(a.y)<4.e7f&&std::abs(a.z)<4.e7f;}
bool unit(Vec a){float n=a.x*a.x+a.y*a.y+a.z*a.z;return finite(a)&&n>.5f&&n<1.5f;}
uint64_t millis(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
struct Sample{Vec pos{},f{},u{};uintptr_t rp=0;bool ok=false,basis=false;};
Sample sample(void* owner){
    Sample s;uintptr_t rp=0;
    if(!profile||!readAt(reinterpret_cast<uintptr_t>(owner)+profile->rendererPlayer,rp)||!rp)return s;
    s.rp=rp;
    s.ok=readAt(rp+profile->camera,s.pos)&&sane(s.pos);
    s.basis=s.ok&&basisVerified&&readAt(rp+forwardOffset,s.f)&&readAt(rp+upOffset,s.u)&&unit(s.f)&&unit(s.u);
    return s;
}

// Dev4 validated writes/restores but no visible effect. Test matrix consumers now.
using Mat=std::array<float,16>;
struct Poc {
    uintptr_t rp=0;
    uint64_t start=0,validFrames=0,lastSetup=0,lastReject=0;
    int lastStage=-1;
    unsigned applied=0,restored=0;
    unsigned rejected=0;
};
thread_local Poc poc{};
float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec rotateY(Vec a,float rad){float c=std::cos(rad),s=std::sin(rad);return {a.x*c+a.z*s,a.y,-a.x*s+a.z*c};}
bool strictBasis(Vec f,Vec u){return unit(f)&&unit(u)&&std::abs(dot(f,u))<.035f;}
bool finiteMat(const Mat& m){return std::all_of(m.begin(),m.end(),[](float x){return std::isfinite(x)&&std::abs(x)<4.e7f;});}
Vec axis(const Mat& m,size_t col){return {m[col],m[col+4],m[col+8]};}
void setAxis(Mat& m,size_t col,Vec a){m[col]=a.x;m[col+4]=a.y;m[col+8]=a.z;}
bool close(float a,float b,float e=.025f){return std::abs(a-b)<e;}
// Flat memory in the Dev4 log matches columns right/up/-forward, not rows.
// Never touch a matrix unless this relationship holds on the current frame.
bool viewValid(const Mat& m,const Sample& s){
    if(!finiteMat(m)||!strictBasis(s.f,s.u))return false;
    const Vec r=axis(m,0),u=axis(m,1),back=axis(m,2);
    const auto norm=[](Vec v){return std::abs(dot(v,v)-1.f)<.035f;};
    return norm(r)&&norm(u)&&norm(back)&&dot(u,s.u)>.98f&&dot(back,s.f)<-.98f&&
        std::abs(dot(r,u))<.035f&&std::abs(dot(r,back))<.035f&&std::abs(dot(u,back))<.035f&&
        dot(cross(r,u),back)>.95f&&
        close(m[3],0)&&close(m[7],0)&&close(m[11],0)&&close(m[12],0)&&close(m[13],0)&&close(m[14],0)&&close(m[15],1);
}
bool projValid(const Mat& m){
    if(!finiteMat(m)||m[0]<.1f||m[0]>10.f||m[5]<.1f||m[5]>10.f||!close(m[11],-1)||!close(m[15],0)||m[14]>=0||m[14]<-10||m[10]>-.8f||m[10]<-1.5f)return false;
    for(int i:{1,2,3,4,6,7,8,9,12,13})if(!close(m[i],0))return false;
    return true;
}
struct Change {uintptr_t at=0;size_t size=0;std::array<unsigned char,64> saved{},test{};};
struct Scope {
    std::array<Change,4> changes{};
    size_t n=0;
    bool restored=true,verified=true;
    uintptr_t owner=0,rp=0;
    const lyra_probe::ReadableMaps* maps=nullptr;
    template<class T> bool addChange(const lyra_probe::ReadableMaps& m,uintptr_t at,const T& expected,const T& value){
        static_assert(sizeof(T)<=64);
        T live{};
        if(n>=changes.size()||!m.contains(at,sizeof(T),false,true)||!m.read(at,live)||std::memcmp(&live,&expected,sizeof(T))!=0)return false;
        auto& c=changes[n++];c.at=at;c.size=sizeof(T);
        std::memcpy(c.saved.data(),&live,sizeof(T));std::memcpy(c.test.data(),&value,sizeof(T));return true;
    }
    void apply(){
        for(size_t i=0;i<n;++i){auto& c=changes[i];std::memcpy(reinterpret_cast<void*>(c.at),c.test.data(),c.size);}
        for(size_t i=0;i<n;++i){auto& c=changes[i];verified&=std::memcmp(reinterpret_cast<const void*>(c.at),c.test.data(),c.size)==0;}
    }
    bool restore(){
        // Same render call, same owner. Cache mappings for at most 500ms rather
        // than parsing thousands of /proc/self/maps lines every frame.
        // Mapping validity is not an object lifetime guarantee.
        uintptr_t liveRp=0;
        if(!maps||!profile||!maps->read(owner+profile->rendererPlayer,liveRp)||liveRp!=rp){restored=false;return false;}
        for(size_t i=n;i>0;--i){
            auto& c=changes[i-1];std::array<unsigned char,64> live{};
            if(!maps->contains(c.at,c.size,false,true)){restored=false;continue;}
            std::memcpy(live.data(),reinterpret_cast<const void*>(c.at),c.size);
            if(std::memcmp(live.data(),c.test.data(),c.size)==0)std::memcpy(reinterpret_cast<void*>(c.at),c.saved.data(),c.size);
            else if(std::memcmp(live.data(),c.saved.data(),c.size)!=0)restored=false;
        }
        n=0;return restored;
    }
};
void matrixEvidence(uintptr_t rp){
    for(auto off:{uintptr_t(0xeb8),uintptr_t(0xef8)}){
        Mat a{};
        if(!readAt(rp+off,a)||!finiteMat(a))continue;
        for(size_t i=0;i<16;i+=4)log("matrix candidate +0x%llx row=%zu %.5f %.5f %.5f %.5f",(unsigned long long)off,i/4,a[i],a[i+1],a[i+2],a[i+3]);
    }
}
void beginTest(const Sample& s,uintptr_t owner,uint64_t now,Scope& scope){
    if(!armed.load(std::memory_order_relaxed)||testFinished.load()||!setupTarget||!matrixCodeVerified||!profile||profile->name!="1.26.70.3")return;
    const bool valid=s.ok&&s.basis&&strictBasis(s.f,s.u)&&s.rp==trace.setupOwner&&trace.setupAt&&now>=trace.setupAt&&now-trace.setupAt<200&&trace.setupCaller==gameBase+0x9287794&&trace.setup!=poc.lastSetup;
    poc.lastSetup=trace.setup;
    Mat view{},proj{};
    bool viewOk=valid&&readAt(s.rp+0xeb8,view)&&viewValid(view,s);
    bool projOk=valid&&readAt(s.rp+0xef8,proj)&&projValid(proj);
    if(!valid||!viewOk||!projOk||(poc.rp&&poc.rp!=s.rp)){
        ++poc.rejected;
        if(now-poc.lastReject>=1000){poc.lastReject=now;log("matrix guard rejected pose=%d view=%d proj=%d valid_frames=%llu rejected=%u",int(valid),int(viewOk),int(projOk),(unsigned long long)poc.validFrames,poc.rejected);}
        if(poc.start){testFinished=true;log("Matrix PoC aborted: native guard changed");}
        else {poc.validFrames=0;poc.rp=0;}
        return;
    }
    poc.rp=s.rp;
    if(!poc.start){
        if(++poc.validFrames<120)return;
        poc.start=now;log("Matrix PoC armed: 5s baseline, 6s projection zoom, 3s normal, 6s view yaw, 3s normal, 6s combined, then off");
        matrixEvidence(s.rp);
    }
    const uint64_t elapsed=now-poc.start;
    int stage=elapsed<5000?0:elapsed<11000?1:elapsed<14000?2:elapsed<20000?3:elapsed<23000?4:elapsed<29000?5:6;
    if(stage!=poc.lastStage){poc.lastStage=stage;log("Matrix PoC stage=%d elapsed_ms=%llu applied=%u restored=%u",stage,(unsigned long long)elapsed,poc.applied,poc.restored);matrixEvidence(s.rp);}
    if(stage==6){testFinished=true;log("Matrix PoC finished; normal camera restored");return;}
    if(stage==0||stage==2||stage==4)return;
    static thread_local lyra_probe::ReadableMaps maps;
    if(!maps.ensure(now)){testFinished=true;log("Matrix PoC aborted: maps unavailable");return;}
    scope.owner=owner;scope.rp=s.rp;scope.maps=&maps;
    const uint64_t stageStart=stage==1?5000:stage==3?14000:23000;
    const float t=float(elapsed-stageStart)*.001f;
    const float gain=std::clamp(std::min(t,6.f-t),0.f,1.f);
    Mat v=view,p=proj;
    Vec f=s.f,u=s.u;
    bool ok=true;
    if(stage==1||stage==5){
        // 20% focal-length change, no near/far plane change.
        const float factor=1.f+.20f*gain;p[0]*=factor;p[5]*=factor;
        ok=projValid(p)&&scope.addChange(maps,s.rp+0xef8,proj,p);
    }
    if(ok&&(stage==3||stage==5)){
        const float rad=.20943951f*gain;
        for(size_t i=0;i<3;++i)setAxis(v,i,rotateY(axis(view,i),rad));
        f=rotateY(s.f,rad);u=rotateY(s.u,rad);
        Sample changed=s;changed.f=f;changed.u=u;
        ok=viewValid(v,changed)&&scope.addChange(maps,s.rp+0xeb8,view,v)&&
            scope.addChange(maps,s.rp+forwardOffset,s.f,f)&&scope.addChange(maps,s.rp+upOffset,s.u,u);
    }
    if(!ok){scope.n=0;testFinished=true;log("Matrix PoC aborted: matrix validation or writable mapping failed");return;}
    scope.apply();++poc.applied;
    if(!scope.verified){testFinished=true;log("Matrix PoC readback failed");}
}

void render(void* owner,void* ctx,void* arg){
    auto orig=original;
    if(!orig)return;
    auto frame=frames.fetch_add(1,std::memory_order_relaxed)+1;
    auto now=millis(),prev=lastSample.load(std::memory_order_relaxed);
    const bool take=active.load(std::memory_order_acquire)&&now-prev>=1000&&lastSample.compare_exchange_strong(prev,now);
    Sample before;
    const auto beforeTrace=take?trace:Trace{};
    const bool test=active.load()&&armed.load()&&!testFinished.load();
    if(take||test)before=sample(owner);
    Scope scope;
    if(test)beginTest(before,reinterpret_cast<uintptr_t>(owner),now,scope);
    const bool changed=scope.n!=0;
    Mat modifiedView{},modifiedProj{};
    if(take&&changed){readAt(before.rp+0xeb8,modifiedView);readAt(before.rp+0xef8,modifiedProj);}
    orig(owner,ctx,arg);
    if(changed){
        if(scope.restore())++poc.restored;
        else {testFinished=true;log("PoC aborted: native field changed or restore inaccessible; no further writes");}
        if(take)log("Matrix PoC sample stage=%d write_ok=%d restore_ok=%d view00=%.5f view02=%.5f proj00=%.5f proj11=%.5f",poc.lastStage,int(scope.verified),int(scope.restored),modifiedView[0],modifiedView[2],modifiedProj[0],modifiedProj[5]);
    }
    if(take&&active.load(std::memory_order_acquire)){
        auto after=sample(owner);
        log("setup-specific transform counts A=%llu B=%llu",(unsigned long long)setupTransformA.load(),(unsigned long long)setupTransformB.load());
        if(after.ok)log("frame=%llu time_ms=%llu pre=%d pre_xyz=%.3f,%.3f,%.3f post_xyz=%.3f,%.3f,%.3f basis=%d forward=%.4f,%.4f,%.4f up=%.4f,%.4f,%.4f",
            (unsigned long long)frame,(unsigned long long)now,int(before.ok),before.pos.x,before.pos.y,before.pos.z,after.pos.x,after.pos.y,after.pos.z,int(after.basis),after.f.x,after.f.y,after.f.z,after.u.x,after.u.y,after.u.z);
        else log("frame=%llu camera unreadable; skipped",(unsigned long long)frame);
        const auto callerRva=[](uintptr_t p){return p>=gameBase&&p-gameBase<0x40000000?p-gameBase:0;};
        log("trace frame=%llu setup_total=%llu transform_total=%llu setup_thread=%llu transform_thread=%llu setup_during_render=%llu transform_during_render=%llu setup_age_ms=%lld transform_age_ms=%lld setup_matches_renderer_player=%d setup_caller_rva=0x%llx transform_caller_rva=0x%llx",
            (unsigned long long)frame,(unsigned long long)setupTotal.load(),(unsigned long long)transformTotal.load(),(unsigned long long)trace.setup,(unsigned long long)trace.transform,(unsigned long long)(trace.setup-beforeTrace.setup),(unsigned long long)(trace.transform-beforeTrace.transform),trace.setupAt?(long long)(millis()-trace.setupAt):-1LL,trace.transformAt?(long long)(millis()-trace.transformAt):-1LL,int(after.rp!=0&&trace.setupOwner==after.rp),(unsigned long long)callerRva(trace.setupCaller),(unsigned long long)callerRva(trace.transformCaller));
    }
}
// Read-only scan, 4-byte aligned AArch64 instructions; bounded and cancellable.
// Compare all occurrences, not just first match; matches are candidates only.
void scan(const Image& im,const char* name,std::string_view pattern){
    constexpr size_t chunk=1024*1024,budget=384*1024*1024;
    const size_t n=lm_world3d::patternBytes(pattern);
    if(n<4||n>128)return;
    lyra_probe::ReadableMaps maps;
    if(!maps.refresh(0)){log("scan %s skipped: /proc/self/maps unavailable",name);return;}
    std::vector<uint8_t> bytes(chunk+n);size_t scanned=0,hits=0;bool complete=true;
    // All supplied research patterns begin with a fixed hex byte.
    unsigned first=0;auto h=[](char c){return c>='A'?unsigned(c-'A'+10):unsigned(c-'0');};
    first=h(pattern[0])*16+h(pattern[1]);
    size_t expected=0,skipped=0;
    for(size_t i=0;i<im.count&&active.load();++i){
        const auto& p=im.ph[i];
        if(p.p_type!=PT_LOAD||(p.p_flags&(PF_R|PF_X))!=(PF_R|PF_X))continue;
        const uintptr_t lo=im.base+p.p_vaddr,hi=lo+p.p_memsz;
        expected+=p.p_memsz;
        for(const auto& range:maps.ranges){
            if(!range.executable||range.end<=lo||range.begin>=hi)continue;
            const auto begin=std::max(lo,range.begin),end=std::min(hi,range.end);
            for(auto at=begin;at<end&&active.load();){
                if(scanned>=budget){complete=false;break;}
                const size_t main=std::min({chunk,size_t(end-at),budget-scanned});
                const size_t len=std::min(main+n-1,size_t(end-at));
                if(!im.contains(at,len,PF_R|PF_X)||!maps.contains(at,len,true)){complete=false;skipped+=main;at+=main;continue;}
                std::memcpy(bytes.data(),reinterpret_cast<const void*>(at),len);
                scanned+=main;
                for(size_t j=0;j<main&&j+n<=len;){
                    const auto* hit=static_cast<const uint8_t*>(memchr(bytes.data()+j,int(first),main-j));
                    if(!hit)break;
                    j=size_t(hit-bytes.data());
                    if((at+j)%4==0&&j+n<=len&&lm_world3d::matchesPattern({hit,n},pattern)){
                        ++hits;
                        if(hits<=12)log("candidate %s rva=0x%llx",name,(unsigned long long)(at+j-im.base));
                    }
                    ++j;
                }
                at+=main;
            }
        }
    }
    complete=complete&&scanned==expected;
    log("coverage %s expected=%zu scanned=%zu unmapped_or_budget=%zu skipped=%zu",name,expected,scanned,expected>=scanned?expected-scanned:0,skipped);
    log("scan %s hits=%zu bytes=%zu complete=%d; candidate only",name,hits,scanned,int(complete&&active.load()));
}
// Record bounded instructions around the already audited camera basis writer.
// The nearby code is evidence, not a verified function entry.
void cameraEvidence(const Image& im,bool v66){
    const auto rva=v66?uintptr_t(0xb7d02a8):lyra_26703::cameraEvidenceRva;
    const auto pattern=v66?Basis66:Basis70;
    if(!verify(im,rva,pattern)){log("camera evidence signature rejected");return;}
    const auto start=im.base+rva-0x600;
    constexpr size_t length=0x700;
    lyra_probe::ReadableMaps maps;
    if(!im.contains(start,length,PF_R|PF_X)||!maps.refresh(0)||!maps.contains(start,length,true)){
        log("camera evidence window unavailable");return;
    }
    std::array<uint32_t,length/4> words{};
    std::memcpy(words.data(),reinterpret_cast<const void*>(start),length);
    log("camera evidence begin rva=0x%llx length=%zu; instructions only",(unsigned long long)(start-im.base),length);
    for(size_t i=0;i<words.size();i+=8){
        log("code +0x%llx %08x %08x %08x %08x %08x %08x %08x %08x",
            (unsigned long long)(start-im.base+i*4),words[i],words[i+1],words[i+2],words[i+3],words[i+4],words[i+5],words[i+6],words[i+7]);
    }
    log("camera evidence end");
}
void minsa(const Image& im,const std::filesystem::path& path,bool v66){
    if(!std::filesystem::exists(path)){log("Minsa not installed in resources; using built-in scanner");return;}
    if(sysconf(_SC_PAGESIZE)!=4096){log("Minsa skipped: supplied library has 4 KiB alignment");return;}
    // User-supplied SDK only; exact exported C++ ABI for the supplied ARM64 binary.
    void* handle=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
    if(!handle){log("Minsa dlopen failed: %s",dlerror());return;}
    using Resolve=uintptr_t(*)(std::string_view,std::string_view,uint32_t);
    auto resolve=reinterpret_cast<Resolve>(dlsym(handle,"_ZN5minsa6memory16resolveSignatureENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEES5_NS0_4ScanE"));
    if(resolve&&active.load()){
        auto pattern=v66?Basis66:Basis70;
        auto rva=v66?uintptr_t(0xb7d02a8):lyra_26703::cameraEvidenceRva;
        auto a=resolve("libminecraftpe.so",pattern,1u);
        log("Minsa basis found=%d executable=%d audited_match=%d rva=0x%llx",int(a!=0),int(im.contains(a,pattern.size()/3+1,PF_R|PF_X)),int(a==im.base+rva&&verify(im,rva,pattern)),(unsigned long long)(a>=im.base?a-im.base:0));
    }else log("Minsa scanner export unavailable");
    dlclose(handle);
}
// Scan direct AArch64 BL call sites, without asserting the signature/ABI of the caller.
void directCallers(const Image& im){
    lyra_probe::ReadableMaps maps;
    if(!maps.refresh(0))return;
    size_t setupHits=0,transformHits=0,bytes=0;
    constexpr size_t limit=384*1024*1024;
    for(size_t i=0;i<im.count&&active.load()&&bytes<limit;++i){
        const auto& p=im.ph[i];
        if(p.p_type!=PT_LOAD||(p.p_flags&(PF_R|PF_X))!=(PF_R|PF_X))continue;
        const uintptr_t lo=im.base+uintptr_t(p.p_vaddr),hi=lo+uintptr_t(p.p_memsz);
        for(const auto& r:maps.ranges){
            if(!r.executable||r.end<=lo||r.begin>=hi)continue;
            const auto begin=(std::max(lo,r.begin)+3)&~uintptr_t(3),end=std::min(hi,r.end);
            for(auto at=begin;at+4<=end&&bytes<limit&&active.load();at+=4){
                uint32_t insn;std::memcpy(&insn,reinterpret_cast<const void*>(at),4);bytes+=4;
                if((insn&0xfc000000u)!=0x94000000u)continue;
                const int64_t delta=int64_t(int32_t(insn<<6)>>6)*4;
                const auto dst=uintptr_t(int64_t(at)+delta);
                const bool setup=dst==im.base+Setup70Rva,transform=dst==im.base+Transform70Rva;
                if(setup&&++setupHits<=32)log("direct BL setup caller_rva=0x%llx",(unsigned long long)(at-im.base));
                if(transform&&++transformHits<=32)log("direct BL transform caller_rva=0x%llx",(unsigned long long)(at-im.base));
            }
        }
    }
    log("direct BL summary setup=%zu transform=%zu scanned_bytes=%zu; indirect callers not included",setupHits,transformHits,bytes);
}
void dumpWindow(const Image& im,uintptr_t rva,const char* name,size_t before=32,size_t after=128){
    lyra_probe::ReadableMaps maps;
    auto start=im.base+rva-before;
    if(!maps.refresh(0)||!im.contains(start,before+after,PF_R|PF_X)||!maps.contains(start,before+after,true))return;
    log("window %s rva=0x%llx",name,(unsigned long long)rva);
    for(size_t i=0;i+16<=before+after;i+=16){
        uint32_t w[4];std::memcpy(w,reinterpret_cast<const void*>(start+i),sizeof(w));
        log("window code +0x%llx %08x %08x %08x %08x",(unsigned long long)(start+i-im.base),w[0],w[1],w[2],w[3]);
    }
}
bool entryBoundary(const Image& im,uintptr_t rva){
    const auto at=im.base+rva-4;
    if(!im.contains(at,4,PF_R|PF_X))return false;
    uint32_t w;std::memcpy(&w,reinterpret_cast<const void*>(at),4);
    // Previous instruction is RET, an unconditional B, or a padding NOP.
    return w==0xd65f03c0u||(w&0xfc000000u)==0x14000000u||w==0xd503201fu;
}
bool installProbe(const Image& im,uintptr_t rva,std::string_view sig,void* detour,void** originalSlot,void*& targetSlot,const char* name){
    const bool exact=verify(im,rva,sig);
    // Dev3 found 15 direct BL references. Require the exact observed predecessor
    // RET + BL and both known in-Setup call sites, not a broad boundary bypass.
    const bool knownTransform=rva==Transform70Rva&&
        verify(im,rva-8,"C0 03 5F D6 8E CD 29 95")&&
        verify(im,0xad74d48,"76 97 87 97")&&verify(im,0xad74fb4,"DB 96 87 97");
    const bool boundary=entryBoundary(im,rva)||knownTransform;
    log("probe %s rva=0x%llx exact=%d boundary=%d",name,(unsigned long long)rva,int(exact),int(boundary));
    if(!exact||!boundary)return false;
    auto* at=reinterpret_cast<void*>(im.base+rva);
    int rc=pl::memory::hook(at,detour,originalSlot);
    if(rc==0&&*originalSlot){targetSlot=at;log("probe %s installed; entry observation only",name);return true;}
    if(rc==0)pl::memory::unhook(at,detour);
    log("probe %s rejected rc=%d original=%d",name,rc,int(*originalSlot!=nullptr));
    return false;
}
class Finder {
    std::thread worker;
    std::filesystem::path resource,testFile;
public:
    bool load(pl::mod::ModContext& c){
        std::error_code ec;std::filesystem::create_directories(c.dataDir(),ec);
        resource=c.resourceDir()/"libminsa.so";
        std::filesystem::create_directories(c.configDir(),ec);
        testFile=c.configDir()/"CameraTest.txt";
        if(!std::filesystem::exists(testFile)){if(auto* f=fopen(testFile.c_str(),"w")){fputs("OFF\n",f);fclose(f);}}
        std::filesystem::create_directories(c.resourceDir(),ec);
        auto path=c.dataDir()/"CameraDebug.txt";
        {std::lock_guard lock(logMutex);report=fopen(path.c_str(),"w");}
        log("Camera Finder Dev5 | report=%s | optional Minsa=%s",path.c_str(),resource.c_str());
        return true;
    }
    bool enable(){
        if(active.exchange(true))return true;
        armed=false;testFinished=false;
        // Explicit one-shot opt in, consumed before hooks start.
        if(auto* f=fopen(testFile.c_str(),"r")){
            char b[32]{};if(fgets(b,sizeof(b),f)&&std::string_view(b).substr(0,3)=="ON\n")armed=true;fclose(f);
        }
        if(armed.load()){
            if(auto* f=fopen(testFile.c_str(),"w")){const bool ok=fputs("OFF\n",f)>=0;const bool closed=fclose(f)==0;if(!ok||!closed)armed=false;}
            else armed=false;
        }
        log("PoC opt-in=%d config=%s; default OFF, one-shot",(int)armed.load(),testFile.c_str());
        lyra_probe::ReadableMaps maps;
        const bool mapsOk=maps.refresh(0);
        log("readable maps=%d ranges=%zu page_size=%ld; no /proc/self/mem dependency",int(mapsOk),maps.ranges.size(),sysconf(_SC_PAGESIZE));
        auto im=locate();
        if(!im.profile||(im.profile->name!="1.26.66.1"&&im.profile->name!="1.26.70.3")){
            log("unsupported or not loaded: exact 26.66.1 / 26.70.3 only; no hook");return true;
        }
        profile=im.profile;gameBase=im.base;bool v66=profile->name=="1.26.66.1";
        forwardOffset=v66?0x1178:lyra_26703::cameraForward;
        upOffset=v66?0x1184:lyra_26703::cameraUp;
        basisVerified=v66?verify(im,0xb7d02a8,Basis66)&&verify(im,0xb7d02bc,"77 82 11 BD 67 86 11 BD 70 8A 11 BD")&&verify(im,0xb7d02cc,"71 8E 11 BD"):
            verify(im,lyra_26703::cameraEvidenceRva,Basis70)&&verify(im,lyra_26703::cameraEvidenceRva+0x14,"77 8A 11 BD 67 8E 11 BD 70 92 11 BD")&&verify(im,lyra_26703::cameraEvidenceRva+0x24,"71 96 11 BD");
        log("profile=%s basis_verified=%d old_setup_exact=%d old_transform_exact=%d",profile->name.data(),int(basisVerified),int(v66&&verify(im,0xB7CFDC8,Setup66)),int(v66&&verify(im,0x9C75AA8,Transform66)));
        matrixCodeVerified=!v66&&verify(im,0xad750c8,"80 08 20 1E 64 32 46 BD 67 BA 0E BD")&&
            verify(im,0xad75168,"87 02 40 BD 67 FA 0E BD 87 06 40 BD 67 FE 0E BD");
        log("matrix writer signature=%d",int(matrixCodeVerified));
        if(armed.load()&&!matrixCodeVerified){armed=false;log("Matrix PoC unavailable: exact matrix writer not verified");}
        const auto& b=profile->bindings[lm_world3d::Render];
        // Refuse already patched or unverified entries; use standalone without Lyra.
        const bool entryOk=verify(im,b.rva,b.pattern);
        log("RenderLevel rva=0x%llx entry_signature=%d maps=%d",(unsigned long long)b.rva,int(entryOk),int(mapsOk));
        if(mapsOk&&entryOk){
            target=reinterpret_cast<void*>(im.base+b.rva);
            const int rc=pl::memory::hook(target,reinterpret_cast<void*>(&render),reinterpret_cast<void**>(&original));
            if(rc==0&&original)log("RenderLevel observation hook installed; no camera writes");
            else {if(rc==0)pl::memory::unhook(target,reinterpret_cast<void*>(&render));target=nullptr;log("RenderLevel hook failed rc=%d original=%d; scanner only",rc,int(original!=nullptr));}
        }else log("RenderLevel not installed: %s; scanner independent",!mapsOk?"readable maps unavailable":"entry signature mismatch");
        // Capture original instructions before installing a probe.
        if(!v66&&mapsOk&&basisVerified){
            cameraEvidence(im,false);
            dumpWindow(im,Setup70Rva,"setup70");
            dumpWindow(im,Transform70Rva,"transform70",32,512);
            dumpWindow(im,0xad74d48,"setup-transform-A",48,64);
            dumpWindow(im,0xad74fb4,"setup-transform-B",48,64);
            installProbe(im,Setup70Rva,Setup70,reinterpret_cast<void*>(&finder_setup_probe),&finder_setup_origin,setupTarget,"setup70");
            installProbe(im,Transform70Rva,Transform66,reinterpret_cast<void*>(&finder_transform_probe),&finder_transform_origin,transformTarget,"transform70");
        }
        worker=std::thread([im,v66,path=resource]{
            if(v66&&active.load())cameraEvidence(im,v66);
            // Dev3 already completed full executable coverage. Skip repeated large scans on exact 26.70.3.
            if(v66)scan(im,"CameraBasis",Basis66);
            if(active.load())minsa(im,path,v66);
            log("initial scan finished; move view and switch perspectives");
        });
        return true;
    }
    bool disable(){
        active=false;armed=false;testFinished=true;
        if(worker.joinable())worker.join();
        if(transformTarget&&!pl::memory::unhook(transformTarget,reinterpret_cast<void*>(&finder_transform_probe))){log("transform unhook failed; restart");return false;}
        transformTarget=nullptr;
        if(setupTarget&&!pl::memory::unhook(setupTarget,reinterpret_cast<void*>(&finder_setup_probe))){log("setup unhook failed; restart");return false;}
        setupTarget=nullptr;
        if(target&&!pl::memory::unhook(target,reinterpret_cast<void*>(&render))){
            log("unhook failed; keep library loaded and restart game");return false;
        }
        target=nullptr;
        log("capture stopped");return true;
    }
    bool unload(){
        if(!disable())return false;
        std::lock_guard lock(logMutex);
        if(report){fclose(report);report=nullptr;}
        return true;
    }
};
Finder finder;
}
extern "C" __attribute__((visibility("hidden"))) void finder_record_setup(uintptr_t a,uintptr_t,uintptr_t caller) noexcept {
    if(!active.load(std::memory_order_relaxed))return;
    ++trace.setup;trace.setupAt=millis();trace.setupOwner=a;trace.setupCaller=caller;
    setupTotal.fetch_add(1,std::memory_order_relaxed);
}
extern "C" __attribute__((visibility("hidden"))) void finder_record_transform(uintptr_t a,uintptr_t b,uintptr_t caller) noexcept {
    if(!active.load(std::memory_order_relaxed))return;
    ++trace.transform;trace.transformAt=millis();trace.transformArg0=a;trace.transformArg1=b;trace.transformCaller=caller;
    transformTotal.fetch_add(1,std::memory_order_relaxed);
    // Log the two direct in-Setup callers separately from generic model transforms.
    if(caller==gameBase+0xad74d4c||caller==gameBase+0xad74fb8){
        auto& counter=caller==gameBase+0xad74d4c?setupTransformA:setupTransformB;
        auto n=counter.fetch_add(1,std::memory_order_relaxed)+1;
        if(n==1||n%600==0){
            std::array<float,7> input{};
            const bool ok=readAt(b,input)&&std::all_of(input.begin(),input.end(),[](float x){return std::isfinite(x)&&std::abs(x)<4.e7f;});
            log("setup-transform input site=%c calls=%llu valid=%d q_candidate=%.5f,%.5f,%.5f,%.5f xyz_candidate=%.3f,%.3f,%.3f output_aligned=%d",caller==gameBase+0xad74d4c?'A':'B',(unsigned long long)n,int(ok),input[0],input[1],input[2],input[3],input[4],input[5],input[6],int(a%4==0));
        }
    }
}
PL_REGISTER_MOD(Finder,finder)
