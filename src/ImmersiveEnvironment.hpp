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
#include "PerformanceDiagnostics.hpp"
#include "NativeProbeGuard.hpp"

namespace lm_immersive {
enum class Environment : int { Open=0, Cave=1, Underwater=2 };
enum class ProbeState : int { Unknown=0, Valid=1, Water=2 };
using BlockPos=lyra_terrain::BlockPos;
using IsInWaterFn=bool(*)(void*);
using IsSolidFn=bool(*)(void*,const BlockPos&);
inline std::atomic<bool> enabled{false},supported{false};
inline std::atomic<IsInWaterFn> isInWater{nullptr};
inline std::atomic<IsSolidFn> isSolid{nullptr};
inline uintptr_t imageBase=0;
inline size_t dimensionOffset=0x1e0,blockSourceOffset=0xd0,solidVtableSlot=0x1b8;
inline int64_t nowMs(){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline bool plausible(uintptr_t value,size_t alignment=alignof(void*)){
    return value>0x10000 && value<0x0001000000000000ULL && value%alignment==0;
}
inline void* playerRegion(void* player){
    static thread_local lyra_probe::ReadableMaps maps;
    if(!maps.ensure(nowMs()))return nullptr;
    const auto actor=reinterpret_cast<uintptr_t>(player);
    uintptr_t dimension=0,source=0,vtable=0,target=0;
    if(!plausible(actor)||!maps.read(actor+dimensionOffset,dimension)||!plausible(dimension))return nullptr;
    // Only use exact-profile fields. The dispatch slot is decoded from the
    // selected build's audited isSolid instruction (0x1b8 or 0x1c0).
    if(!maps.read(dimension+blockSourceOffset,source)||!plausible(source)||
       !maps.read(source,vtable)||!plausible(vtable)||
       !maps.read(vtable+solidVtableSlot,target)||!target||!maps.contains(target,4,true))return nullptr;
    return reinterpret_cast<void*>(source);
}
inline void prepare(uintptr_t base,bool exact26661,bool exact26703=false,bool exact26711=false){
    supported=false;isInWater=nullptr;isSolid=nullptr;imageBase=base;
    dimensionOffset=0x1e0;blockSourceOffset=0xd0;solidVtableSlot=0x1b8;
    if(!base||(!exact26661&&!exact26703&&!exact26711))return;
    // This full query checks both the live actor state and the block at the
    // actor's current position. The old +0xFD8DB60 entry only checked an ECS
    // component and could remain true after the player left water.
    const uintptr_t waterRva=exact26711?0xF58F438:exact26703?0xF5691E4:0xFD8DB68;
    const uintptr_t solidRva=exact26711?0xFCC7EA0:exact26703?0xFCA1BF8:0x10374160;
    if(exact26703||exact26711)solidVtableSlot=0x1c0;
    constexpr uint8_t waterSignature[]{0xff,0x43,0x01,0xd1,0xfd,0x7b,0x02,0xa9,
        0xf6,0x57,0x03,0xa9,0xf4,0x4f,0x04,0xa9,0xfd,0x83,0x00,0x91};
    constexpr uint8_t solid26661[]{0x09,0x00,0x40,0xf9,0x23,0x08,0x40,0xb9,
        0x28,0x08,0x40,0x29,0x24,0xdd,0x40,0xf9,0xe1,0x03,0x08,0x2a,0x80,0x00,0x1f,0xd6};
    constexpr uint8_t solid26703[]{0x09,0x00,0x40,0xf9,0x23,0x08,0x40,0xb9,
        0x28,0x08,0x40,0x29,0x24,0xe1,0x40,0xf9,0xe1,0x03,0x08,0x2a,0x80,0x00,0x1f,0xd6};
    const auto* water=reinterpret_cast<const uint8_t*>(base+waterRva);
    const auto* solid=reinterpret_cast<const uint8_t*>(base+solidRva);
    lyra_probe::ReadableMaps maps;
    if(!maps.refresh(nowMs()))return;
    const bool waterOk=maps.contains(base+waterRva,sizeof(waterSignature),true)&&std::memcmp(water,waterSignature,sizeof(waterSignature))==0;
    const uint8_t* solidSignature=(exact26703||exact26711)?solid26703:solid26661;
    const bool solidOk=maps.contains(base+solidRva,sizeof(solid26661),true)&&std::memcmp(solid,solidSignature,sizeof(solid26661))==0;
    if(waterOk)isInWater=reinterpret_cast<IsInWaterFn>(base+waterRva);
    if(solidOk)isSolid=reinterpret_cast<IsSolidFn>(base+solidRva);
    supported=solidOk;
    __android_log_print(solidOk&&waterOk?ANDROID_LOG_INFO:ANDROID_LOG_WARN,"LeviMusicImmersive",
        "environment bindings build=%s water=%d solid=%d slot=0x%zx",
        exact26711?"1.26.71.1":exact26703?"1.26.70.3":"1.26.66.1",int(waterOk),int(solidOk),solidVtableSlot);
}

struct Snapshot {
    lyra_terrain::Result terrain{};
    uintptr_t actor=0,world=0;
    int64_t sampled=0;
    bool waterKnown=false,inWater=false;
    bool enclosed=false,groundKnown=false;
    BlockPos groundOrigin{};
    int groundY=0;
    int64_t groundSampled=0;
    int64_t waterSampled=0;
};
inline std::mutex cacheMutex,publishedMutex;
inline Snapshot cache{},published{};
// Readers never wait for a native query; publication holds only the snapshot lock.
inline void publishCache(){std::lock_guard lock(publishedMutex);published=cache;}
struct PublishOnExit { ~PublishOnExit(){publishCache();} };
inline lyra_terrain::Scan scan{};
inline lyra_terrain::EnclosureLatch enclosure{};
inline uintptr_t scanSource=0;
inline int64_t lastSample=0,lastComplete=0,lastLog=0,lastWater=0;
inline BlockPos latest{};
inline bool haveLatest=false;
inline unsigned waterTrue=0,waterFalse=0;
inline BlockPos completeOrigin{};
inline std::atomic<bool> haveConsumers{false};
inline bool waterKnown(){return isInWater!=nullptr;}
inline bool waterAtPlayer(void* player){const auto fn=isInWater.load();return player&&fn&&fn(player);}
inline void resetLocked(){
    cache={};scan={};enclosure={};scanSource=0;lastSample=lastComplete=lastWater=lastLog=0;haveLatest=false;waterTrue=waterFalse=0;completeOrigin={};
}
inline void request(bool value){
    // This switch controls the audio/lyric consumer, not the shared terrain
    // producer. The tick retires the cache only when every consumer is gone.
    enabled.store(value);
}
inline void observePlayer(void* player,float x,float y,float z,uintptr_t world,int pressure=0,bool visualConsumer=false,bool moving=false,bool actorReady=true,int64_t now=nowMs(),bool groundConsumer=false,bool cameraConsumer=false){
    if(!enabled&&!visualConsumer&&!groundConsumer&&!cameraConsumer){
        if(!haveConsumers.exchange(false))return;
        std::lock_guard lock(cacheMutex);resetLocked();publishCache();return;
    }
    haveConsumers=true;
    lyra_perf::Scope timing(lyra_perf::Terrain);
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
    if(cache.sampled&&!lyra_terrain::nearby(feet,cache.terrain.feet)){cache.terrain={};cache.sampled=0;cache.enclosed=false;enclosure={};lastComplete=0;}
    if(cache.groundSampled&&(feet.x!=cache.groundOrigin.x||feet.z!=cache.groundOrigin.z||!lyra_terrain::nearby(feet,cache.groundOrigin,0,2))){cache.groundSampled=0;cache.groundKnown=false;}
    // Do not bypass interval limits when rapid motion repeatedly invalidates scans.
    if(scan.active&&!lyra_terrain::nearby(feet,scan.result.feet))scan={};
    // Water is sampled independently and shared by visual/audio consumers.
    if(!lastWater||now-lastWater>=100){
        lastWater=now;cache.waterKnown=waterKnown();const bool raw=cache.waterKnown&&waterAtPlayer(player);
        waterTrue=raw?std::min(3U,waterTrue+1):0;waterFalse=!raw?std::min(3U,waterFalse+1):0;
        if(!cache.waterKnown||waterFalse>=2)cache.inWater=false;else if(waterTrue>=3)cache.inWater=true;
        cache.waterSampled=cache.waterKnown?now:0;
    }
    if(cache.inWater&&!cameraConsumer){scan={};enclosure={};cache.enclosed=false;cache.groundKnown=false;cache.groundSampled=0;cache.terrain={};cache.terrain.feet=feet;cache.terrain.kind=lyra_terrain::Kind::Underwater;cache.sampled=now;return;}
    if(cache.terrain.kind==lyra_terrain::Kind::Underwater){cache.terrain={};cache.sampled=0;lastComplete=0;}
    const auto b=lyra_terrain::budget(pressure,moving);
    if(lastSample&&now-lastSample<b.intervalMs)return;
    lastSample=now;
    const auto solid=isSolid.load();
    void* source=supported&&solid?playerRegion(player):nullptr;
    const auto sourceId=reinterpret_cast<uintptr_t>(source);
    if(!source){
        scan={};enclosure={};scanSource=0;cache.terrain={};cache.sampled=0;cache.enclosed=false;cache.groundKnown=false;cache.groundSampled=0;lastComplete=0;
        if(!lastLog||now-lastLog>=3000){lastLog=now;__android_log_print(ANDROID_LOG_WARN,"LeviMusicImmersive","probe unavailable: exact binding/BlockSource missing");}
        return;
    }
    if(scanSource!=sourceId){scan={};enclosure={};cache.terrain={};cache.sampled=0;cache.enclosed=false;cache.groundKnown=false;cache.groundSampled=0;lastComplete=0;scanSource=sourceId;}
    if(scan.active&&(scan.limits.radius>b.radius||scan.limits.depth>b.depth))scan={};
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::microseconds(pressure>=2?750:1500);
    int remaining=b.queries;
    // Independent short center-column probe keeps the visualizer responsive while
    // moving. It shares the existing native call/time budget and never guesses ground.
    if(groundConsumer&&(!cache.groundSampled||now-cache.groundSampled>=150)){
        cache.groundKnown=false;cache.groundOrigin=feet;cache.groundSampled=now;
        for(int depth=1;depth<=3&&remaining>0;++depth){
            if(std::chrono::steady_clock::now()>=deadline)break;
            --remaining;const BlockPos p{feet.x,feet.y-depth,feet.z};
            if(solid(source,p)){cache.groundKnown=true;cache.groundY=p.y+1;break;}
        }
    }
    if(!scan.active&&lastComplete&&now-lastComplete<lyra_terrain::refreshInterval(b,lyra_terrain::nearby(feet,completeOrigin,0,0)))return;
    if(!scan.active)scan.begin(feet,b);
    const bool hadGround=scan.ray>=1;
    scan.advance([&](const BlockPos& p){return solid(source,p);},remaining,[&]{return std::chrono::steady_clock::now()>=deadline;});
    if(!groundConsumer&&!hadGround&&scan.ray>=1&&feet.x==scan.result.feet.x&&feet.z==scan.result.feet.z){
        cache.groundKnown=scan.result.groundKnown;cache.groundOrigin=scan.result.feet;
        cache.groundY=scan.result.groundY;cache.groundSampled=now;
    }
    if(!scan.done)return;
    cache.terrain=scan.result;cache.enclosed=enclosure.update(scan.result.kind);cache.sampled=now;lastComplete=now;completeOrigin=scan.result.feet;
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
    if(!s.sampled||now<s.sampled||now-s.sampled>2500){s.terrain={};s.sampled=0;s.enclosed=false;}
    if(!s.groundSampled||now<s.groundSampled||now-s.groundSampled>350){s.groundKnown=false;s.groundSampled=0;}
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
    return s.enclosed?Environment::Cave:Environment::Open;
}
inline const char* name(Environment value){
    return value==Environment::Underwater?"underwater":value==Environment::Cave?"cave":"open";
}
inline void unload(){
    request(false);{std::lock_guard lock(cacheMutex);resetLocked();publishCache();}
    isSolid=nullptr;isInWater=nullptr;supported=false;
}
}
