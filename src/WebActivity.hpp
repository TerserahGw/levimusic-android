#pragma once
#include <jni.h>
#include <link.h>
#include <cstdint>
#include <cstring>
#include <cstddef>
#include <vector>
#include <android/log.h>

// Independent resolver based on the upstream preloader's JavaRuntime SetActivity
// semantics and standard JNI function-table offsets, not a borrowed byte signature.
// The slot is read only on the Android main thread and must be unique and writable.
namespace lm_web_activity {
struct Segment {uintptr_t begin,end;unsigned flags;};
inline uint32_t instruction(uintptr_t p){uint32_t v;std::memcpy(&v,reinterpret_cast<const void*>(p),4);return v;}
inline bool load64(uint32_t v){return (v&0xffc00000U)==0xf9400000U;}
inline unsigned base(uint32_t v){return (v>>5)&31;}
inline unsigned dest(uint32_t v){return v&31;}
inline unsigned offset(uint32_t v){return ((v>>10)&4095)*8;}
inline bool indirectCall(uint32_t v,unsigned reg){return (v&0xfffffc1fU)==0xd63f0000U&&base(v)==reg;}
inline bool referenceCall(uintptr_t p,uintptr_t end,unsigned offsetBytes){
    if(p+8>end)return false;
    const auto load=instruction(p);
    return load64(load)&&offset(load)==offsetBytes&&indirectCall(instruction(p+4),dest(load));
}
inline uintptr_t locate(){
    std::vector<Segment> segments;
    dl_iterate_phdr([](dl_phdr_info* info,size_t,void* arg){
        const auto slash=std::strrchr(info->dlpi_name,'/');
        if(std::strcmp(slash?slash+1:info->dlpi_name,"libpreloader.so"))return 0;
        auto& list=*static_cast<std::vector<Segment>*>(arg);
        for(unsigned i=0;i<info->dlpi_phnum;++i){const auto& ph=info->dlpi_phdr[i];
            if(ph.p_type==PT_LOAD&&(ph.p_flags&PF_R))list.push_back({info->dlpi_addr+ph.p_vaddr,info->dlpi_addr+ph.p_vaddr+ph.p_memsz,ph.p_flags});}
        return 1;
    },&segments);
    uintptr_t unique=0;
    for(auto seg:segments)if(seg.flags&PF_X){
        for(uintptr_t p=(seg.begin+3)&~uintptr_t(3);p+64<=seg.end;p+=4){
            const auto page=instruction(p);
            if((page&0x9f000000U)!=0x90000000U)continue;
            const unsigned reg=dest(page);
            for(unsigned delta=4;delta<=24;delta+=4){
                auto load=instruction(p+delta);
                if(!load64(load)||base(load)!=reg||dest(load)!=1)continue;
                // SetActivity replaces a global JNI ref: DeleteGlobalRef followed by NewGlobalRef.
                bool deleted=false,created=false;
                for(uintptr_t q=p+delta+4;q+8<=p+64;q+=4){
                    if(referenceCall(q,p+64,offsetof(JNINativeInterface,DeleteGlobalRef)))deleted=true;
                    if(deleted&&referenceCall(q,p+64,offsetof(JNINativeInterface,NewGlobalRef))){created=true;break;}
                }
                if(!created)continue;
                int64_t pages=((page>>29)&3)|(((page>>5)&0x7ffff)<<2);
                if(pages&0x100000)pages-=0x200000;
                const uintptr_t addr=static_cast<uintptr_t>(static_cast<int64_t>(p&~uintptr_t(4095))+pages*4096+offset(load));
                for(auto data:segments)if((data.flags&PF_W)&&addr>=data.begin&&addr<=data.end&&data.end-addr>=sizeof(jobject)&&addr%alignof(jobject)==0){
                    if(unique&&unique!=addr)return 0;unique=addr;
                }
            }
        }
    }
    return unique;
}
inline jobject resolve(JNIEnv* env){
    static const uintptr_t slot=locate();
    if(!slot)return nullptr;
    jobject ref=nullptr;std::memcpy(&ref,reinterpret_cast<const void*>(slot),sizeof(ref));
    if(!ref)return nullptr;
    jobject obj=env->NewLocalRef(ref);
    if(env->ExceptionCheck()){env->ExceptionClear();return nullptr;}
    jclass type=env->FindClass("android/app/Activity");
    if(env->ExceptionCheck()){env->ExceptionClear();if(obj)env->DeleteLocalRef(obj);return nullptr;}
    bool valid=obj&&type&&env->IsInstanceOf(obj,type);
    if(type)env->DeleteLocalRef(type);
    if(!valid&&obj)env->DeleteLocalRef(obj);
    return valid?obj:nullptr;
}
}
