#pragma once
#include "InfiniteAurora.hpp"
#include <array>
namespace lyra_cosmos {
struct Meteor{double x,y,z,dx,dy,dz,progress,alpha,length;bool fireball;std::uint64_t id;};
inline constexpr double meteorTile=192.;
inline constexpr std::int64_t meteorPeriod=9000;
// Change speed without jumping the event timeline or changing meteor IDs.
struct EventClock{
    std::int64_t last=0;double time=0.;bool ready=false;
    std::int64_t update(std::int64_t now,int speed){
        if(!ready||now<last){time=double(now);ready=true;}
        else time+=double(now-last)*std::clamp(speed,0,200)*.01;
        last=now;return std::int64_t(time);
    }
};
inline bool meteorAt(std::int64_t tx,std::int64_t tz,std::int64_t cycle,std::int64_t ms,int density,int altitude,Meteor& out){
    const auto seed=mix(std::uint64_t(cycle)^0x8d0c27b51ULL);
    const double chance=random(tx,tz,seed);
    if(chance>std::clamp(density,10,100)*.0028)return false;
    const double start=cycle*double(meteorPeriod)+random(tx,tz,seed+1)*6000.;
    const double duration=1500.+random(tx,tz,seed+2)*1500.;
    const double q=(ms-start)/duration;
    if(q<=0.||q>=1.)return false;
    const bool fireball=random(tx,tz,seed+3)<.055;
    const bool shower=random(0,0,seed+40)<.22;
    const double direction=shower?random(0,0,seed+41)*2.*pi+(random(tx,tz,seed+4)-.5)*.32:random(tx,tz,seed+4)*2.*pi;
    const double distance=55.+random(tx,tz,seed+5)*75.;
    const double dx=std::cos(direction)*distance, dz=std::sin(direction)*distance,dy=-distance*(.30+.25*random(tx,tz,seed+6));
    out={double(tx)*meteorTile+random(tx,tz,seed+7)*meteorTile+dx*q,
        170.+std::clamp(altitude,-20,160)+random(tx,tz,seed+8)*50.+dy*q,
        double(tz)*meteorTile+random(tx,tz,seed+9)*meteorTile+dz*q,
        dx,dy,dz,q,smooth(q*7.)*smooth((1.-q)*5.),fireball?.52:.30,fireball,mix(std::uint64_t(tx)*0x9e3779b97f4a7c15ULL^std::uint64_t(tz)*0xd1b54a32d192ed03ULL^seed)};
    return true;
}
struct Meteors{std::array<Meteor,128> items{};std::size_t count=0;};
inline Meteors nearbyMeteors(double x,double z,std::int64_t ms,int radius,int density,int altitude){
    Meteors out;if(!valid(x)||!valid(z)||ms<0)return out;
    const double r=std::clamp(radius,128,768);
    const auto tx=std::int64_t(std::floor(x/meteorTile)),tz=std::int64_t(std::floor(z/meteorTile)),cycle=ms/meteorPeriod;
    const int range=int(std::ceil((r+130.)/meteorTile));
    for(int i=-range;i<=range;++i)for(int j=-range;j<=range;++j)for(int previous=0;previous<2;++previous){
        Meteor m{};
        if(!meteorAt(tx+i,tz+j,cycle-previous,ms,density,altitude,m))continue;
        const double d=std::hypot(m.x-x,m.z-z);
        if(d>=r||out.count>=out.items.size())continue;
        m.alpha*=1.-smooth((d-r*.70)/(r*.30));out.items[out.count++]=m;
    }
    std::sort(out.items.begin(),out.items.begin()+out.count,[&](const Meteor&a,const Meteor&b){const double da=std::hypot(a.x-x,a.z-z),db=std::hypot(b.x-x,b.z-z);return da==db?a.id<b.id:da<db;});
    return out;
}
}
