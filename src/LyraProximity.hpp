#pragma once
// Transport-independent Proximity Music state. Network adapters MUST authenticate
// the peer and prove shared world/dimension before calling ingest(). Never use
// local pointers as cross-client identities. No URLs, paths, or audio payloads.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <map>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace lyra_proximity {
using Tick = std::int64_t; // local monotonic milliseconds
struct Vec { float x{}, y{}, z{}; };
inline bool valid(Vec v) {
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)
        && std::abs(v.x)<=30000000.f&&std::abs(v.z)<=30000000.f&&std::abs(v.y)<=4096.f;
}
inline float distance(Vec a, Vec b) {
    return std::hypot(std::hypot(a.x-b.x,a.z-b.z),a.y-b.y);
}
struct Settings {
    bool enabled=false, broadcast=false, receive=true, spatial=true;
    int radius=32, volume=100;
};
inline float attenuation(float blocks, int radius) {
    if(!std::isfinite(blocks)||blocks<0) return 0;
    return std::clamp(1.f-blocks/float(std::clamp(radius,8,128)),0.f,1.f);
}
struct Spatial {float left{}, right{}, proximity{};};
inline Spatial spatial(Vec listener, Vec source, float yawDegrees, int radius,
                       int volume, bool directional=true) {
    if(!valid(listener)||!valid(source))return {};
    float gain=attenuation(distance(listener,source),radius);
    float pan=0;
    const float dx=source.x-listener.x,dz=source.z-listener.z;
    const float horizontal=std::hypot(dx,dz);
    if(directional&&horizontal>.01f&&std::isfinite(yawDegrees)){
        const float yaw=std::remainder(yawDegrees,360.f)*.017453292519943295f;
        pan=std::clamp((-std::cos(yaw)*dx-std::sin(yaw)*dz)/horizontal,-1.f,1.f);
    }
    const float out=gain*float(std::clamp(volume,0,100))/100.f;
    return {out*std::sqrt((1.f-pan)*.5f),out*std::sqrt((1.f+pan)*.5f),gain};
}
inline float fade(float current,float target,Tick dt) {
    if(!std::isfinite(current))current=0;
    if(!std::isfinite(target))target=0;
    const float a=1.f-std::exp(-float(std::clamp<Tick>(dt,0,1000))/240.f);
    return std::clamp(current+(target-current)*a,0.f,1.f);
}
enum class Playback { paused, playing, stopped };
struct Frame {
    std::string peer, session, track; // opaque validated catalog ID only
    std::uint64_t sequence{};
    Vec position{};
    int radius=32, positionMs=0, durationMs=0;
    Playback playback=Playback::stopped;
};
inline bool safeId(std::string_view id, size_t cap) {
    if(id.empty()||id.size()>cap)return false;
    for(unsigned char c:id)
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    return true;
}
inline bool valid(const Frame& f) {
    return safeId(f.peer,128)&&safeId(f.session,128)&&
        (f.playback==Playback::stopped||f.playback==Playback::paused||f.playback==Playback::playing)&&
        (f.playback==Playback::stopped?f.track.empty()||safeId(f.track,128):safeId(f.track,128))&&
        f.sequence>0&&valid(f.position)&&f.radius>=8&&f.radius<=128&&
        f.durationMs>=0&&f.durationMs<=86400000&&f.positionMs>=0&&
        f.positionMs<=f.durationMs;
}
struct Peer {Frame frame;Tick received{};};
constexpr Tick ttlMs=3500;
inline int targetPosition(const Peer& p,Tick now) {
    const Tick age=p.frame.playback==Playback::playing?
        std::clamp<Tick>(now-p.received,0,ttlMs):0;
    return int(std::min<Tick>(p.frame.durationMs,Tick(p.frame.positionMs)+age));
}
enum class SyncAction { none, load, play, pause, seek, stop };
struct Sync { SyncAction action=SyncAction::none; int positionMs=0; };
inline Sync reconcile(const Peer& p,Tick now,std::string_view loadedTrack,int localPosition,bool playing) {
    const int target=targetPosition(p,now);
    if(p.frame.playback==Playback::stopped)return {SyncAction::stop,0};
    if(loadedTrack!=p.frame.track)return {SyncAction::load,target};
    if(std::abs(Tick(localPosition)-target)>750)return {SyncAction::seek,target};
    if(p.frame.playback==Playback::playing&&!playing)return {SyncAction::play,target};
    if(p.frame.playback==Playback::paused&&playing)return {SyncAction::pause,target};
    return {SyncAction::none,target};
}
class Session {
    std::string room_,self_,selected_;
    std::uint64_t outgoing_=0;
    std::map<std::string,Peer> peers_;
    std::map<std::string,std::uint64_t> sequences_;
    std::map<std::string,bool> muted_;
public:
    Settings settings;
    void leave(){outgoing_=0;room_.clear();self_.clear();selected_.clear();peers_.clear();sequences_.clear();muted_.clear();}
    bool enter(std::string room,std::string self) {
        leave();
        if(!safeId(room,128)||!safeId(self,128))return false;
        room_=std::move(room);self_=std::move(self);return true;
    }
    // Local snapshot only. The transport layer owns peer authentication and
    // publication; not sent by this module. Never rebroadcast a received track.
    std::optional<Frame> publish(Vec pos,std::string track,int positionMs,int durationMs,
                                 Playback playback,bool locallyOwned) {
        if(!settings.enabled||!settings.broadcast||room_.empty()||!locallyOwned||
            outgoing_==UINT64_MAX)return {};
        Frame f{self_,room_,std::move(track),outgoing_+1,pos,
            std::clamp(settings.radius,8,128),positionMs,durationMs,playback};
        if(!valid(f))return {};
        ++outgoing_;return f;
    }
    bool ingest(const Frame& f, std::string_view verifiedPeer, Tick now) {
        if(!settings.enabled||!settings.receive||room_.empty()||now<0||
            !valid(f)||f.session!=room_||f.peer==self_||f.peer!=verifiedPeer)return false;
        auto seq=sequences_.find(f.peer);
        if(seq!=sequences_.end()&&f.sequence<=seq->second)return false;
        if(seq==sequences_.end()&&sequences_.size()>=128)return false;
        sequences_[f.peer]=f.sequence;
        if(f.playback==Playback::stopped){peers_.erase(f.peer);return true;}
        if(!peers_.contains(f.peer)&&peers_.size()>=64)return false;
        peers_[f.peer]={f,now};return true;
    }
    void forget(std::string_view peer){
        peers_.erase(std::string(peer));if(selected_==peer)selected_.clear();
    }
    void mute(std::string_view peer,bool value){
        if(!safeId(peer,128))return;
        if(!value){muted_.erase(std::string(peer));return;}
        if(muted_.size()<128)muted_[std::string(peer)]=true;
    }
    std::optional<Peer> select(Vec pos,Tick now,bool ownPlayback,
        const std::function<std::optional<Vec>(const Peer&)>& trustedPosition={}) {
        for(auto i=peers_.begin();i!=peers_.end();){
            if(now<i->second.received||now-i->second.received>ttlMs)i=peers_.erase(i);else ++i;
        }
        if(!settings.enabled||!settings.receive||ownPlayback||!valid(pos)){
            selected_.clear();return {};
        }
        const Peer* best=nullptr;float bestGain=0;
        const Peer* incumbent=nullptr;float oldGain=0;
        for(auto& [id,p]:peers_){
            if(muted_.contains(id)||p.frame.playback==Playback::stopped)continue;
            if(trustedPosition){auto actual=trustedPosition(p);if(!actual||!valid(*actual))continue;p.frame.position=*actual;}
            const float gain=attenuation(distance(pos,p.frame.position),p.frame.radius);
            if(gain<=0)continue;
            if(id==selected_){incumbent=&p;oldGain=gain;}
            if(gain>bestGain){best=&p;bestGain=gain;}
        }
        if(incumbent&&oldGain+.08f>=bestGain)best=incumbent;
        if(!best){selected_.clear();return {};}
        selected_=best->frame.peer;return *best;
    }
    // Expose normalized distance gain separately from handset volume for Beta2.
    static bool resonance(float proximity,bool ownPlayback){
        return !ownPlayback&&std::isfinite(proximity)&&proximity>=.75f;
    }
};
}
