#pragma once
#include "LyraProximity.hpp"
#include <bit>
#include <span>
#include <vector>
namespace lyra_proximity::wire {
// Canonical bounded big-endian message. Transport MUST provide authenticated
// sender and room membership independently. Decoding is not authentication.
constexpr std::size_t maxPacket=421;
using Bytes=std::vector<std::uint8_t>;
inline void put(Bytes& b,std::uint64_t v,int n){
    for(int i=n-1;i>=0;--i)b.push_back(std::uint8_t(v>>(i*8)));
}
inline void str(Bytes& b,std::string_view v){
    b.push_back(std::uint8_t(v.size()));b.insert(b.end(),v.begin(),v.end());
}
inline std::optional<Bytes> encode(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'L','Y','P',1};b.reserve(maxPacket);
    put(b,f.sequence,8);put(b,unsigned(f.playback),1);put(b,unsigned(f.radius),1);
    put(b,unsigned(f.positionMs),4);put(b,unsigned(f.durationMs),4);
    for(float v:{f.position.x,f.position.y,f.position.z})put(b,std::bit_cast<std::uint32_t>(v),4);
    str(b,f.peer);str(b,f.session);str(b,f.track);
    if(b.size()>maxPacket)return {};
    return b;
}
struct Reader{
    std::span<const std::uint8_t> b;std::size_t at=0;bool ok=true;
    std::uint64_t get(int n){
        if(!ok||n<0||std::size_t(n)>b.size()-at){ok=false;return 0;}
        std::uint64_t v=0;for(int i=0;i<n;++i)v=(v<<8)|b[at++];return v;
    }
    std::string str(){
        const auto n=get(1);
        if(!ok||n>128||n>b.size()-at){ok=false;return {};}
        std::string s(b.begin()+at,b.begin()+at+n);at+=n;return s;
    }
};
inline std::optional<Frame> decode(std::span<const std::uint8_t> bytes){
    if(bytes.size()<37||bytes.size()>maxPacket)return {};
    Reader r{bytes};
    if(r.get(4)!=0x4c595001)return {};
    Frame f;f.sequence=r.get(8);
    const auto state=r.get(1);if(state>2)return {};
    f.playback=static_cast<Playback>(state);f.radius=int(r.get(1));
    const auto pos=r.get(4),dur=r.get(4);
    if(pos>86400000||dur>86400000)return {};
    f.positionMs=int(pos);f.durationMs=int(dur);
    auto coord=[&](){return std::bit_cast<float>(std::uint32_t(r.get(4)));};
    f.position={coord(),coord(),coord()};
    f.peer=r.str();f.session=r.str();f.track=r.str();
    if(!r.ok||r.at!=bytes.size()||!valid(f))return {};
    return f;
}
}
