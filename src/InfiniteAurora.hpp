#pragma once
// Deterministic open aurora curtains; no player-relative center, terrain writes,
// global allocations or stored world-sized grid. Coordinates stay in double.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>

namespace lyra_cosmos {
constexpr double tile=128., laneWidth=224., worldLimit=30000000.;
constexpr double pi=3.14159265358979323846;
inline double smooth(double x){x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);}
inline std::uint64_t mix(std::uint64_t x){
    x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);
}
inline double random(std::int64_t a,std::int64_t b,std::uint64_t seed){
    return double(mix(std::uint64_t(a)*0x9e3779b97f4a7c15ULL^std::uint64_t(b)*0xd1b54a32d192ed03ULL^seed)>>11)*0x1p-53;
}
inline double noise(double x,std::int64_t lane,std::uint64_t seed){
    const auto i=std::int64_t(std::floor(x));
    const double f=smooth(x-double(i));
    return std::lerp(random(i,lane,seed),random(i+1,lane,seed),f);
}
struct Config{int seed=0,distance=384,altitude=150,height=70,density=75,layers=3;};
struct Edge{double x,y,z,rise,alpha;};
inline Edge sample(double x,std::int64_t lane,int layer,const Config& c,double phase,double reaction=0.){
    const auto seed=std::uint64_t(std::clamp(c.seed,0,9999));
    const double offset=random(0,lane,seed+19)*2.*pi;
    const double broad=noise(x/360.,lane,seed+41);
    const double fold=noise(x/54.,lane,seed+83);
    const double fine=noise(x/15.,lane,seed+97);
    const double wave=std::sin(x*.017+offset+phase)*5.+std::sin(x*.043+offset-phase*2.)*2.;
    const double activity=noise(x/280.,lane,seed+151);
    const double cutoff=1.-std::clamp(c.density,10,100)*.01;
    const double envelope=smooth((activity-cutoff)/.34);
    const double ray=.60+.40*fine;
    const double z=double(lane)*laneWidth+(random(0,lane,seed+31)-.5)*46.
        +(broad-.5)*95.+(fold-.5)*30.+wave*(1.+.20*std::clamp(reaction,0.,1.))+layer*7.;
    return {x,double(std::clamp(c.altitude,40,400))+(broad-.5)*19.+layer*3.,
        z,double(std::clamp(c.height,20,200))*(.70+.28*fold+.10*fine),
        envelope*ray*(layer==0?1.:layer==1?.36:.18)};
}
struct Chunk{std::int64_t x{},lane{};double distance{};};
struct Chunks{std::array<Chunk,225> entries{};std::size_t count=0;};
inline bool valid(double v){return std::isfinite(v)&&std::abs(v)<=worldLimit;}
inline double distanceToChunk(double x,double z,std::int64_t tx,std::int64_t lane){
    // Conservative bounds include folds and parallel layers.
    const double dx=std::max({double(tx)*tile-x,0.,x-double(tx+1)*tile});
    const double dz=std::max(0.,std::abs(z-double(lane)*laneWidth)-110.);
    return std::hypot(dx,dz);
}
inline Chunks nearby(double x,double z,const Config& c){
    Chunks out;
    if(!valid(x)||!valid(z))return out;
    const double radius=std::clamp(c.distance,128,768);
    const auto tx=std::int64_t(std::floor(x/tile)),tz=std::int64_t(std::floor(z/laneWidth));
    const int nx=int(std::ceil(radius/tile))+1,nz=int(std::ceil((radius+110.)/laneWidth))+1;
    for(int dz=-nz;dz<=nz;++dz)for(int dx=-nx;dx<=nx;++dx){
        const auto a=tx+dx,b=tz+dz;
        const double d=distanceToChunk(x,z,a,b);
        if(d>=radius||out.count>=out.entries.size())continue;
        out.entries[out.count++]={a,b,d};
    }
    std::sort(out.entries.begin(),out.entries.begin()+out.count,[](const Chunk& a,const Chunk& b){
        if(a.distance!=b.distance)return a.distance<b.distance;
        if(a.lane!=b.lane)return a.lane<b.lane;
        return a.x<b.x;
    });
    return out;
}
inline double distanceFade(const Edge& p,double x,double z,int radius){
    const double r=std::clamp(radius,128,768);
    return 1.-smooth((std::hypot(p.x-x,p.z-z)-r*.68)/(r*.32));
}
inline int segments(int tier){return 4<<std::clamp(tier,0,3);}
inline double phase(std::int64_t nowMs,int speed){
    // Absolute clock avoids restarting the shape on pose/track/renderer resets.
    // Fixed period with integer harmonics gives a seamless wrap.
    constexpr std::int64_t period=120000;
    const double cycles=double(nowMs)/period*std::clamp(speed,0,200)*.01;
    return std::remainder(cycles,1.)*2.*pi;
}
inline double opacity(double v){
    v=std::clamp(v,0.,1.);
    return smooth(v/.10)*(1.-smooth((v-.18)/.82))*(.70+.30*std::exp(-5.*v));
}
}
