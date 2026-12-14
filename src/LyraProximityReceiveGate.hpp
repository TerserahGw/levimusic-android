#pragma once
#include "LyraProximityWire.hpp"
namespace lyra_proximity {
// Trusted observations come from the Minecraft adapter, never from network
// advertisements. An adapter must map authenticated peer to actual remote actor.
struct Observation {
    std::string room,peer;
    Vec pos{};
    Tick stamp{};
    bool sameDimension=false;
};
inline bool observed(const Observation& o,Tick now){
    return safeId(o.room,128)&&safeId(o.peer,128)&&valid(o.pos)&&
           o.sameDimension&&o.stamp>=0&&now>=o.stamp&&now-o.stamp<=1500;
}
class ReceiveGate {
    Session session_;
    std::string room_;
    std::map<std::string,Observation> actors_;
public:
    Settings& settings(){return session_.settings;}
    bool enter(std::string room,std::string self){
        leave();if(!session_.enter(room,std::move(self)))return false;
        room_=std::move(room);return true;
    }
    void leave(){session_.leave();room_.clear();actors_.clear();}
    bool observe(Observation o,Tick now){
        if(room_.empty()||o.room!=room_||!observed(o,now))return false;
        if(!actors_.contains(o.peer)&&actors_.size()>=64)return false;
        auto id=o.peer;
        actors_[id]=std::move(o);return true;
    }
    void remove(std::string_view id){actors_.erase(std::string(id));session_.forget(id);}
    void mute(std::string_view id,bool value){session_.mute(id,value);}
    bool receive(std::span<const std::uint8_t> packet,std::string_view authenticatedPeer,Tick now){
        auto frame=wire::decode(packet);
        if(!frame||frame->peer!=authenticatedPeer||frame->session!=room_)return false;
        auto a=actors_.find(frame->peer);
        if(a==actors_.end()||!observed(a->second,now))return false;
        // Reject contradictory coordinates; only trusted actor positions drive attenuation.
        if(distance(frame->position,a->second.pos)>8.f)return false;
        frame->position=a->second.pos;
        return session_.ingest(*frame,authenticatedPeer,now);
    }
    std::optional<Peer> select(Vec listener,Tick now,bool ownPlayback){
        // Remove expired actors, and invalidate their tracks without reusing a replay sequence.
        for(auto it=actors_.begin();it!=actors_.end();){
            if(!observed(it->second,now)){session_.forget(it->first);it=actors_.erase(it);}else ++it;
        }
        auto p=session_.select(listener,now,ownPlayback,[&](const Peer& peer)->std::optional<Vec>{
            auto a=actors_.find(peer.frame.peer);
            if(a==actors_.end())return {};
            return a->second.pos;
        });
        return p;
    }
};
}
