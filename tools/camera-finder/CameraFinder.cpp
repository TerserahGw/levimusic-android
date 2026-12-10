#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>
#include <android/log.h>
#include <link.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include <atomic>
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

namespace {
constexpr char Tag[]="AurelisCameraFinder";
constexpr std::string_view Setup66="FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9";
constexpr std::string_view Transform66="28 00 80 52 E0 03 22 1E E1 03 22 1E 02 01 22 1E E3 03 22 1E 49 00 80 52";
constexpr std::string_view Basis66="75 7A 11 BD 72 12 43 FD 10 2A 33 1E 76 7E 11 BD";
constexpr std::string_view Basis70="75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD";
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
std::atomic<uint64_t> lastSample{0},frames{0};
using Render=void(*)(void*,void*,void*);
Render original=nullptr;
void* target=nullptr;
const Profile* profile=nullptr;
size_t forwardOffset=0,upOffset=0;
bool basisVerified=false;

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
struct Sample{Vec pos{},f{},u{};bool ok=false,basis=false;};
Sample sample(void* owner){
    Sample s;uintptr_t rp=0;
    if(!profile||!readAt(reinterpret_cast<uintptr_t>(owner)+profile->rendererPlayer,rp)||!rp)return s;
    s.ok=readAt(rp+profile->camera,s.pos)&&sane(s.pos);
    s.basis=s.ok&&basisVerified&&readAt(rp+forwardOffset,s.f)&&readAt(rp+upOffset,s.u)&&unit(s.f)&&unit(s.u);
    return s;
}
void render(void* owner,void* ctx,void* arg){
    auto orig=original;
    if(!orig)return;
    auto frame=frames.fetch_add(1,std::memory_order_relaxed)+1;
    auto now=millis(),prev=lastSample.load(std::memory_order_relaxed);
    const bool take=active.load(std::memory_order_acquire)&&now-prev>=500&&lastSample.compare_exchange_strong(prev,now);
    Sample before;
    if(take)before=sample(owner);
    orig(owner,ctx,arg);
    if(take&&active.load(std::memory_order_acquire)){
        auto after=sample(owner);
        if(after.ok)log("frame=%llu time_ms=%llu pre=%d pre_xyz=%.3f,%.3f,%.3f post_xyz=%.3f,%.3f,%.3f basis=%d forward=%.4f,%.4f,%.4f up=%.4f,%.4f,%.4f",
            (unsigned long long)frame,(unsigned long long)now,int(before.ok),before.pos.x,before.pos.y,before.pos.z,after.pos.x,after.pos.y,after.pos.z,int(after.basis),after.f.x,after.f.y,after.f.z,after.u.x,after.u.y,after.u.z);
        else log("frame=%llu camera unreadable; skipped",(unsigned long long)frame);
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
    for(size_t i=0;i<im.count&&active.load();++i){
        const auto& p=im.ph[i];
        if(p.p_type!=PT_LOAD||(p.p_flags&(PF_R|PF_X))!=(PF_R|PF_X))continue;
        for(size_t off=0;off<p.p_memsz&&active.load();off+=chunk){
            if(scanned>=budget){complete=false;break;}
            const size_t main=std::min({chunk,size_t(p.p_memsz-off),budget-scanned});
            const size_t len=std::min(main+n-1,size_t(p.p_memsz-off));
            const uintptr_t at=im.base+p.p_vaddr+off;
            if(!im.contains(at,len,PF_R|PF_X)||!maps.contains(at,len,true)){complete=false;continue;}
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
        }
    }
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
class Finder {
    std::thread worker;
    std::filesystem::path resource;
public:
    bool load(pl::mod::ModContext& c){
        std::error_code ec;std::filesystem::create_directories(c.dataDir(),ec);
        resource=c.resourceDir()/"libminsa.so";
        std::filesystem::create_directories(c.resourceDir(),ec);
        auto path=c.dataDir()/"CameraDebug.txt";
        {std::lock_guard lock(logMutex);report=fopen(path.c_str(),"w");}
        log("Camera Finder Dev2 | report=%s | optional Minsa=%s",path.c_str(),resource.c_str());
        return true;
    }
    bool enable(){
        if(active.exchange(true))return true;
        lyra_probe::ReadableMaps maps;
        const bool mapsOk=maps.refresh(0);
        log("readable maps=%d ranges=%zu page_size=%ld; no /proc/self/mem dependency",int(mapsOk),maps.ranges.size(),sysconf(_SC_PAGESIZE));
        auto im=locate();
        if(!im.profile||(im.profile->name!="1.26.66.1"&&im.profile->name!="1.26.70.3")){
            log("unsupported or not loaded: exact 26.66.1 / 26.70.3 only; no hook");return true;
        }
        profile=im.profile;bool v66=profile->name=="1.26.66.1";
        forwardOffset=v66?0x1178:lyra_26703::cameraForward;
        upOffset=v66?0x1184:lyra_26703::cameraUp;
        basisVerified=v66?verify(im,0xb7d02a8,Basis66)&&verify(im,0xb7d02bc,"77 82 11 BD 67 86 11 BD 70 8A 11 BD")&&verify(im,0xb7d02cc,"71 8E 11 BD"):
            verify(im,lyra_26703::cameraEvidenceRva,Basis70)&&verify(im,lyra_26703::cameraEvidenceRva+0x14,"77 8A 11 BD 67 8E 11 BD 70 92 11 BD")&&verify(im,lyra_26703::cameraEvidenceRva+0x24,"71 96 11 BD");
        log("profile=%s basis_verified=%d old_setup_exact=%d old_transform_exact=%d",profile->name.data(),int(basisVerified),int(v66&&verify(im,0xB7CFDC8,Setup66)),int(v66&&verify(im,0x9C75AA8,Transform66)));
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
        worker=std::thread([im,v66,path=resource]{
            if(active.load())cameraEvidence(im,v66);
            scan(im,"SetupCamera-old",Setup66);scan(im,"CameraTransform-old",Transform66);
            scan(im,"CameraBasis",v66?Basis66:Basis70);
            if(active.load())minsa(im,path,v66);
            log("initial scan finished; move view and switch perspectives");
        });
        return true;
    }
    bool disable(){
        active=false;
        if(worker.joinable())worker.join();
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
PL_REGISTER_MOD(Finder,finder)
