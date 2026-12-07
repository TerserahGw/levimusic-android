#pragma once

// Experimental client-side environment probe for LeviMusic immersive audio.
// The live BlockSource is resolved synchronously from the current player's
// Dimension, so enclosure rays always address that player's current world.
#include <android/log.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace lm_immersive {
enum class Environment : int { Open=0, Cave=1, Underwater=2 };
struct BlockPos { int x=0,y=0,z=0; };
using IsInWaterFn=bool(*)(void*);
using IsSolidFn=bool(*)(void*,const BlockPos&);
using GetBlockSourceFn=void*(*)(void*);

inline std::atomic<bool> enabled{false},supported{false};
inline std::atomic<int> environment{0};
inline std::atomic<int64_t> lastSample{0},lastWorldProbe{0},lastCaveEvidence{0},lastUnderwaterEvidence{0};
inline std::atomic<int> loggedEnvironment{-1},loggedProbeState{-1};
enum class ProbeState : int { Unknown=0, Valid=1, Water=2 };
inline std::atomic<ProbeState> probeState{ProbeState::Unknown};
inline std::atomic<uintptr_t> probeWorld{0},probeActor{0};
inline std::atomic<bool> probeUnderwater{false};
inline std::atomic<int> probePlayerX{0},probePlayerY{0},probePlayerZ{0};
inline std::atomic<int64_t> probePlayerSample{0};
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
inline void publish(Environment value,int roofHits=0,int wallHits=0){
    const int next=int(value);environment=next;
    const int previous=loggedEnvironment.exchange(next);
    if(previous!=next)__android_log_print(ANDROID_LOG_INFO,"LeviMusicImmersive",
        "environment=%s roof=%d walls=%d",
        value==Environment::Underwater?"underwater":value==Environment::Cave?"cave":"open",
        roofHits,wallHits);
}
inline bool solidAt(void* source,const BlockPos& pos){
    return isSolid&&isSolid(source,pos);
}
inline void* playerRegion(void* player){
    if(!plausible(reinterpret_cast<uintptr_t>(player)))return nullptr;
    void* dimension=nullptr;
    std::memcpy(&dimension,static_cast<uint8_t*>(player)+0x1E0,sizeof(dimension));
    if(!plausible(reinterpret_cast<uintptr_t>(dimension)))return nullptr;
    // 1.26.66.1: Dimension owns its live BlockSource at +0xD0. Reading the
    // field directly avoids the fragile virtual slot that Beta3 depended on.
    void* source=nullptr;
    std::memcpy(&source,static_cast<uint8_t*>(dimension)+0xD0,sizeof(source));
    if(plausible(reinterpret_cast<uintptr_t>(source)))return source;
    auto** vtable=*reinterpret_cast<void***>(dimension);
    if(!plausible(reinterpret_cast<uintptr_t>(vtable)))return nullptr;
    // Compatibility fallback for a layout-compatible hotfix.
    auto fn=reinterpret_cast<GetBlockSourceFn>(vtable[0x70/sizeof(void*)]);
    if(!plausible(reinterpret_cast<uintptr_t>(reinterpret_cast<void*>(fn)),1))return nullptr;
    source=fn(dimension);
    return plausible(reinterpret_cast<uintptr_t>(source))?source:nullptr;
}
inline void sampleEnclosure(void* source,const BlockPos& head,int64_t now){
    constexpr int roofOffsets[13][2]={{0,0},{1,0},{-1,0},{0,1},{0,-1},
        {2,0},{-2,0},{0,2},{0,-2},{3,0},{-3,0},{0,3},{0,-3}};
    int roofHits=0;
    for(const auto& d:roofOffsets){
        bool hit=false;
        for(int height=1;height<=12&&!hit;++height)
            hit=solidAt(source,{head.x+d[0],head.y+height,head.z+d[1]});
        if(hit)++roofHits;
    }
    int enclosedDirections=0;
    constexpr int directions[8][2]={{1,0},{-1,0},{0,1},{0,-1},
        {1,1},{1,-1},{-1,1},{-1,-1}};
    for(const auto& d:directions){
        bool blocked=false;
        for(int radius=1;radius<=8&&!blocked;++radius){
            for(int height:{-1,0,1,2}){
                if(solidAt(source,{head.x+d[0]*radius,head.y+height,
                                  head.z+d[1]*radius})){
                    blocked=true;break;
                }
            }
        }
        if(blocked)++enclosedDirections;
    }
    // A roof plus two obstructed directions is already a room/cave. A dense
    // horizontal enclosure is also accepted even when the ceiling is tall.
    const bool cave=(roofHits>=3&&enclosedDirections>=2)||roofHits>=7;
    probeState=ProbeState::Valid;
    if(cave){lastCaveEvidence=now;publish(Environment::Cave,roofHits,enclosedDirections);}
    else publish(now-lastCaveEvidence.load()<3500?Environment::Cave:Environment::Open,
                 roofHits,enclosedDirections);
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
inline bool waterKnown(){return isInWater!=nullptr;}
inline bool waterAtPlayer(void* player){return player&&isInWater&&isInWater(player);}
inline void observePlayer(void* player,float x,float y,float z,uintptr_t world=0){
    if(!enabled)return;
    const int64_t now=nowMs();
    const auto actor=reinterpret_cast<uintptr_t>(player);
    if(probeActor.exchange(actor)!=actor||probeWorld.exchange(world)!=world){
        probeWorld=world;lastSample=0;lastWorldProbe=0;lastCaveEvidence=0;lastUnderwaterEvidence=0;
        probeState=ProbeState::Unknown;probeUnderwater=false;publish(Environment::Open);
    }
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>3.1e7f||std::abs(z)>3.1e7f||std::abs(y)>1.e6f){probeState=ProbeState::Unknown;lastWorldProbe=0;return;}
    const BlockPos head{int(std::floor(x)),int(std::floor(y+1.55f)),int(std::floor(z))};
    probePlayerX=head.x;probePlayerY=head.y;probePlayerZ=head.z;
    probePlayerSample.store(now,std::memory_order_release);
    int64_t previous=lastSample.load(std::memory_order_relaxed);
    if(now-previous<450||!lastSample.compare_exchange_strong(
       previous,now,std::memory_order_relaxed))return;
    if(!player||!isInWater){probeState=ProbeState::Unknown;lastWorldProbe=0;publish(Environment::Open);return;}
    if(isInWater(player)){
        lastUnderwaterEvidence=now;lastWorldProbe=0;lastCaveEvidence=0;probeState=ProbeState::Water;probeUnderwater=true;publish(Environment::Underwater);return;
    }
    probeUnderwater=false;
    lastUnderwaterEvidence=0;
    void* source=supported&&isSolid?playerRegion(player):nullptr;
    if(plausible(reinterpret_cast<uintptr_t>(source))){
        lastWorldProbe=now;
        if(loggedProbeState.exchange(1)!=1)__android_log_print(ANDROID_LOG_INFO,
            "LeviMusicImmersive","live BlockSource acquired from Dimension+0xD0");
        sampleEnclosure(source,head,now);
    }else{
        if(loggedProbeState.exchange(0)!=0)__android_log_print(ANDROID_LOG_WARN,"LeviMusicImmersive","BlockSource unavailable; enclosure unknown");
        probeState=ProbeState::Unknown;lastWorldProbe=0;lastCaveEvidence=0;
        publish(Environment::Open);
    }
}
inline void request(bool value){
    enabled=value;
    if(!value){
        environment=0;lastSample=0;lastWorldProbe=0;lastCaveEvidence=0;lastUnderwaterEvidence=0;
        loggedEnvironment=-1;probeUnderwater=false;probePlayerSample=0;
        loggedProbeState=-1;probeState=ProbeState::Unknown;probeWorld=0;probeActor=0;
    }
}
inline ProbeState currentProbeState(){
    const auto state=probeState.load();const auto stamp=state==ProbeState::Water?lastUnderwaterEvidence.load():lastWorldProbe.load();
    return stamp>0&&nowMs()-stamp<=1400?state:ProbeState::Unknown;
}
inline Environment current(){return currentProbeState()==ProbeState::Unknown?Environment::Open:static_cast<Environment>(environment.load());}
inline const char* name(Environment value){
    return value==Environment::Underwater?"underwater":value==Environment::Cave?"cave":"open";
}
inline void unload(){
    request(false);
    isSolid=nullptr;isInWater=nullptr;supported=false;
}
} // namespace lm_immersive
