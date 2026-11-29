#pragma once
#include <jni.h>
#include <link.h>
#include <cstdint>
#include <cstring>
#include <android/log.h>
#include <vector>
#include <sstream>
#include <string>

// Exact instruction pattern from the supplied MultiplayerServerListing 1.4.1
// reference. Resolve only a unique match and a writable preloader data slot.
// No guessed offsets, no writes to the host, no Minecraft code hooks.
namespace lm_web_activity {
struct Range {uintptr_t start,end;unsigned flags;};
inline jobject resolve(JNIEnv* env) {
    static constexpr char sig[]=
        "FD 7B BD A9 F5 0B 00 F9 F4 4F 02 A9 FD 03 00 91 ?? ?? ?? ?? F3 03 01 AA F4 03 00 AA ?? ?? ?? F9 ?? ?? 00 B4 88 02 40 F9 E0 03 14 AA 08 59 40 F9 00 01 3F D6 ?? ?? ?? F9 ?? ?? 00 B4 88 02 40 F9 E0 03 14 AA E1 03 13 AA 08 55 40 F9 00 01 3F D6";
    static uintptr_t slot=0;
    if(!slot) {
        std::vector<Range> ranges;
        dl_iterate_phdr([](dl_phdr_info* i,size_t,void* arg){
            const char* n=std::strrchr(i->dlpi_name,'/');
            if(std::strcmp(n?n+1:i->dlpi_name,"libpreloader.so")!=0)return 0;
            auto& out=*static_cast<std::vector<Range>*>(arg);
            for(unsigned k=0;k<i->dlpi_phnum;++k){
                const auto& p=i->dlpi_phdr[k];
                if(p.p_type==PT_LOAD&&(p.p_flags&PF_R))
                    out.push_back({i->dlpi_addr+p.p_vaddr,i->dlpi_addr+p.p_vaddr+p.p_memsz,p.p_flags});
            }
            return 1;
        },&ranges);
        std::vector<int> pattern;std::istringstream in(sig);
        for(std::string token;in>>token;)pattern.push_back(token=="??"?-1:std::stoi(token,nullptr,16));
        uintptr_t hit=0;
        for(auto range:ranges)if(range.flags&PF_X){
            for(uintptr_t p=(range.start+3)&~uintptr_t(3);p<=range.end&&range.end-p>=pattern.size();p+=4){
                auto* bytes=reinterpret_cast<const unsigned char*>(p);
                bool equal=true;
                for(size_t k=0;k<pattern.size();++k)if(pattern[k]>=0&&bytes[k]!=pattern[k]){equal=false;break;}
                if(equal){if(hit)return nullptr;hit=p;}
            }
        }
        if(!hit)return nullptr;
        uint32_t a,b;std::memcpy(&a,reinterpret_cast<const void*>(hit+16),4);
        std::memcpy(&b,reinterpret_cast<const void*>(hit+28),4);
        if((a&0x9f00001f)!=0x90000015||(b&0xffc003ff)!=0xf94002a1)return nullptr;
        int64_t off=((a>>29)&3)|(((a>>5)&0x7ffff)<<2);
        if(off&0x100000)off-=0x200000;
        const auto candidate=static_cast<uintptr_t>(static_cast<int64_t>((hit+16)&~uintptr_t(4095))+off*4096+((b>>10)&0xfff)*8);
        for(auto range:ranges)if((range.flags&PF_W)&&candidate>=range.start&&candidate<=range.end&&range.end-candidate>=sizeof(jobject)&&candidate%alignof(jobject)==0){slot=candidate;break;}
        if(!slot)return nullptr;
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicWebUI","Preloader Activity slot signature verified");
    }
    // Invoked on Android's UI thread, the same thread that owns Activity changes.
    jobject ref=nullptr;std::memcpy(&ref,reinterpret_cast<const void*>(slot),sizeof(ref));
    if(!ref)return nullptr;
    auto activity=env->NewLocalRef(ref);
    if(env->ExceptionCheck()){env->ExceptionClear();return nullptr;}
    auto type=env->FindClass("android/app/Activity");
    if(env->ExceptionCheck()){env->ExceptionClear();return nullptr;}
    bool valid=activity&&type&&env->IsInstanceOf(activity,type);
    if(type)env->DeleteLocalRef(type);
    if(!valid&&activity)env->DeleteLocalRef(activity);
    return valid?activity:nullptr;
}
}
