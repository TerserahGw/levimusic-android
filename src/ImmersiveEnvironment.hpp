#pragma once
// All native queries run synchronously on the existing local-player tick.
// No native pointer is dereferenced by render or audio threads.
#include <android/log.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include "TerrainSampler.hpp"

namespace lm_immersive {
enum class Environment : int { Open=0, Cave=1, Underwater=2 };
enum class ProbeState : int { Unknown=0, Valid=1, Water=2 };
using BlockPos=lyra_terrain::BlockPos;
using IsInWaterFn=bool(*)(void*);
using IsSolidFn=bool(*)(void*,const BlockPos&);
inline std::atomic<bool> enabled{false},supported{false};
inline IsInWaterFn isInWater=nullptr;
inline IsSolidFn isSolid=nullptr;
inline uintptr_t imageBase=0;
inline int64_t nowMs(){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline bool plausible(uintptr_t value,size_t alignment=alignof(void*)){
    return value>0x10000 && value<0x0001000000000000ULL && value%alignment==0;
}
inline void* playerRegion(void* player){
    if(!plausible(reinterpret_cast<uintptr_t>(player)))return nullptr;
    void* dimension=nullptr;
    std::memcpy(&dimension,static_cast<uint8_t*>(player)+0x1E0,sizeof(dimension));
    if(!plausible(reinterpret_cast<uintptr_t>(dimension)))return nullptr;
    // Only use the existing exact-profile direct field. No guessed vtable fallback.
    void* source=nullptr;
    std::memcpy(&source,static_cast<uint8_t*>(dimension)+0xD0,sizeof(source));
    return plausible(reinterpret_cast<uintptr_t>(source))?source:nullptr;
}
inline void prepare(uintptr_t base,bool exact26661){
    supported=false;isInWater=nullptr;isSolid=nullptr;imageBase=base;
    if(!base||!exact26661)return;
    // This full query checks both the live actor state and the block at the
    // actor's current position. The old +0xFD8DB60 entry only checked an ECS
    // component and could remain true after the player left water.
    constexpr uintptr_t waterRva=0xFD8DB68;
    constexpr uintptr_t solidRva=0x10374160;
    constexpr uint8_t waterSignature[]{0xff,0x43,0x01,0xd1,0xfd,0x7b,0x02,0xa9,
        0xf6,0x57,0x03,0xa9,0xf4,0x4f,0x04,0xa9,0xfd,0x83,0x00,0x91};
    constexpr uint8_t solidSignature[]{0x09,0x00,0x40,0xf9,0x23,0x08,0x40,0xb9,
        0x28,0x08,0x40,0x29,0x24,0xdd,0x40,0xf9,0xe1,0x03,0x08,0x2a,0x80,0x00,0x1f,0xd6};
    const auto* water=reinterpret_cast<const uint8_t*>(base+waterRva);
    const auto* solid=reinterpret_cast<const uint8_t*>(base+solidRva);
    const bool waterOk=std::memcmp(water,waterSignature,sizeof(waterSignature))==0;
    if(waterOk)isInWater=reinterpret_cast<IsInWaterFn>(base+waterRva);
    if(!waterOk||std::memcmp(solid,solidSignature,sizeof(solidSignature))){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicImmersive",
            "environment access signature mismatch");
        return;
    }
    isInWater=reinterpret_cast<IsInWaterFn>(base+waterRva);
    isSolid=reinterpret_cast<IsSolidFn>(base+solidRva);
    supported=true;
    __android_log_print(ANDROID_LOG_INFO,"LeviMusicImmersive",
        "synchronous Actor dimension probe ready");
}

struct Snapshot {
    lyra_terrain::Result terrain{};
    uintptr_t actor=0,world=0;
    int64_t sampled=0;
    bool waterKnown=false,inWater=false;
    int64_t waterSampled=0;
};
inline std::mutex cacheMutex,publishedMutex;
inline Snapshot cache{},published{};
// Readers never wait for a native query; publication holds only the snapshot lock.
inline void publishCache(){std::lock_guard lock(publishedMutex);published=cache;}
struct PublishOnExit { ~PublishOnExit(){publishCache();} };
inline lyra_terrain::Scan scan{};
inline uintptr_t scanSource=0;
inline int64_t lastSample=0,lastComplete=0,lastLog=0,lastWater=0;
inline BlockPos latest{};
inline bool haveLatest=false;
inline std::atomic<bool> haveConsumers{false};
inline bool waterKnown(){return isInWater!=nullptr;}
inline bool waterAtPlayer(void* player){return player&&isInWater&&isInWater(player);}
inline void resetLocked(){
    cache={};scan={};scanSource=0;lastSample=lastComplete=lastWater=lastLog=0;haveLatest=false;
}
inline void request(bool value){
    if(enabled.exchange(value)==value)return;
    if(!value){std::lock_guard lock(cacheMutex);resetLocked();publishCache();}
}
inline void observePlayer(void* player,float x,float y,float z,uintptr_t world,int pressure=0,bool visualConsumer=false,bool moving=false,bool actorReady=true,int64_t now=nowMs()){
    if(!enabled&&!visualConsumer){
        if(!haveConsumers.exchange(false))return;
        std::lock_guard lock(cacheMutex);resetLocked();publishCache();return;
    }
    haveConsumers=true;
    std::lock_guard lock(cacheMutex);
    PublishOnExit publication;
    const auto actor=reinterpret_cast<uintptr_t>(player);
    if(!actor||!world||!actorReady||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>3.1e7f||std::abs(z)>3.1e7f||std::abs(y)>1.e6f){
        resetLocked();return;
    }
    if(cache.actor!=actor||cache.world!=world){resetLocked();cache.actor=actor;cache.world=world;}
    const BlockPos feet{int(std::floor(x)),int(std::floor(y)),int(std::floor(z))};
    if(haveLatest&&!lyra_terrain::nearby(feet,latest,16,12)){resetLocked();cache.actor=actor;cache.world=world;}
    latest=feet;haveLatest=true;
    if(cache.sampled&&!lyra_terrain::nearby(feet,cache.terrain.feet)){cache.terrain={};cache.sampled=0;}
    if(scan.active&&!lyra_terrain::nearby(feet,scan.result.feet)){scan={};lastSample=0;}
    // Water is sampled independently and shared by visual/audio consumers.
    if(!lastWater||now-lastWater>=100){
        lastWater=now;cache.waterKnown=waterKnown();cache.inWater=cache.waterKnown&&waterAtPlayer(player);cache.waterSampled=cache.waterKnown?now:0;
    }
    if(cache.inWater){scan={};cache.terrain={};cache.terrain.feet=feet;cache.terrain.kind=lyra_terrain::Kind::Underwater;cache.sampled=now;return;}
    if(cache.terrain.kind==lyra_terrain::Kind::Underwater){cache.terrain={};cache.sampled=0;lastComplete=0;}
    const auto b=lyra_terrain::budget(pressure,moving);
    if(lastSample&&now-lastSample<b.intervalMs)return;
    lastSample=now;
    void* source=supported&&isSolid?playerRegion(player):nullptr;
    const auto sourceId=reinterpret_cast<uintptr_t>(source);
    if(!source){
        scan={};scanSource=0;cache.terrain={};cache.sampled=0;lastComplete=0;
        if(!lastLog||now-lastLog>=3000){lastLog=now;__android_log_print(ANDROID_LOG_WARN,"LeviMusicImmersive","probe unavailable: exact binding/BlockSource missing");}
        return;
    }
    if(scanSource!=sourceId){scan={};cache.terrain={};cache.sampled=0;lastComplete=0;scanSource=sourceId;}
    if(scan.active&&(scan.limits.radius>b.radius||scan.limits.depth>b.depth))scan={};
    if(!scan.active&&lastComplete&&now-lastComplete<b.refreshMs)return;
    if(!scan.active)scan.begin(feet,b);
    scan.advance([&](const BlockPos& p){return isSolid(source,p);},b.queries);
    if(!scan.done)return;
    cache.terrain=scan.result;cache.sampled=now;lastComplete=now;
    if(!lastLog||now-lastLog>=3000){
        lastLog=now;const auto& r=cache.terrain;
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicImmersive","probe=%s pos=%d,%d,%d groundKnown=%d groundY=%d roof=%d walls=%d solids=%d queries=%d budget=%d radius=%d interval=%d",
            lyra_terrain::name(r.kind),feet.x,feet.y,feet.z,int(r.groundKnown),r.groundY,r.roof,r.walls,r.positives,r.queries,b.queries,b.radius,b.intervalMs);
    }
}
inline Snapshot snapshot(uintptr_t actor=0,uintptr_t world=0,int64_t now=nowMs()){
    Snapshot s;
    {std::lock_guard lock(publishedMutex);s=published;}
    if((actor&&s.actor!=actor)||(world&&s.world!=world))return {};
    if(!s.sampled||now<s.sampled||now-s.sampled>1500){s.terrain={};s.sampled=0;}
    if(!s.waterSampled||now<s.waterSampled||now-s.waterSampled>350){s.waterKnown=false;s.inWater=false;s.waterSampled=0;if(s.terrain.kind==lyra_terrain::Kind::Underwater){s.terrain={};s.sampled=0;}}
    return s;
}
inline ProbeState currentProbeState(){
    const auto s=snapshot();
    if(s.waterKnown&&s.inWater)return ProbeState::Water;
    return s.terrain.kind==lyra_terrain::Kind::Unknown?ProbeState::Unknown:ProbeState::Valid;
}
inline Environment current(uintptr_t actor=0,uintptr_t world=0){
    const auto s=snapshot(actor,world);
    if(s.waterKnown&&s.inWater)return Environment::Underwater;
    const auto k=s.terrain.kind;
    return k==lyra_terrain::Kind::Cave||k==lyra_terrain::Kind::Room?Environment::Cave:Environment::Open;
}
inline const char* name(Environment value){
    return value==Environment::Underwater?"underwater":value==Environment::Cave?"cave":"open";
}
inline void unload(){
    request(false);{std::lock_guard lock(cacheMutex);resetLocked();publishCache();}
    isSolid=nullptr;isInWater=nullptr;supported=false;
}
}
