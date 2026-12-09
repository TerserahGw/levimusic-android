#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include "NativeProbeGuard.hpp"
namespace lyra_material26703 {
// Verified against 1362735c (constructor), 13626ddc (comparison),
// 136277ec (hash accessor), and the variant dispatch at 1363207c.
struct alignas(8) Key {
    uint64_t hash=0;
    std::array<uint8_t,24> storage{};
    uint32_t discriminator=0,padding=0;
    uintptr_t cache=0;
};
static_assert(sizeof(uintptr_t)==8);
static_assert(sizeof(Key)==0x30 && offsetof(Key,storage)==8 &&
              offsetof(Key,discriminator)==0x20 && offsetof(Key,cache)==0x28);
inline uint64_t hash(std::string_view name){
    if(name.empty())return 0;
    uint64_t value=0xcbf29ce484222325ULL;
    for(unsigned char ch:name)value=(value*0x100000001b3ULL)^ch;
    return value;
}
inline bool matches(const Key& key,std::string_view name,const lyra_probe::ReadableMaps& maps){
    if(key.hash!=hash(name)||name.empty())return false;
    uintptr_t ptr=0;size_t size=0;
    if(key.discriminator==0){
        if(!(key.storage[0]&1)){
            size=key.storage[0]>>1;
            return size<=22&&size==name.size()&&
                std::memcmp(key.storage.data()+1,name.data(),size)==0;
        }
        std::memcpy(&size,key.storage.data()+8,8);
        std::memcpy(&ptr,key.storage.data()+16,8);
    }else if(key.discriminator==1){
        std::memcpy(&ptr,key.storage.data(),8);
        std::memcpy(&size,key.storage.data()+8,8);
    }else return false;
    return size==name.size()&&maps.contains(ptr,size)&&
        std::memcmp(reinterpret_cast<const void*>(ptr),name.data(),size)==0;
}
inline bool constructed(const Key& key,std::string_view name,const lyra_probe::ReadableMaps& maps){
    return key.discriminator==0&&key.cache==0&&matches(key,name,maps);
}
}
