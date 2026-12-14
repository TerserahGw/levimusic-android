#pragma once
#include "InfiniteAurora.hpp"
namespace lyra_cosmos {
// Small, deterministic world cells, generated on demand rather than saved.
struct CosmicCloud{double x,y,z,phase,fade,distance;std::uint64_t id;};
struct CloudSet{std::array<CosmicCloud,64> items{};std::size_t count=0;};
inline CloudSet cloudsNear(double x,double z,int range,int altitude,int seed,int density=100){
    CloudSet out;
    if(!valid(x)||!valid(z))return out;
    constexpr double cell=192.;
    const double r=std::clamp(range,128,660);
    const auto tx=std::int64_t(std::floor(x/cell)),tz=std::int64_t(std::floor(z/cell));
    const int n=int(std::ceil(r/cell))+1;
    const auto salt=std::uint64_t(std::clamp(seed,0,9999))+0x53e2bULL;
    for(int i=-n;i<=n;++i)for(int j=-n;j<=n;++j){
        const auto a=tx+i,b=tz+j;
        if(random(a,b,salt)>=.75*std::clamp(density,10,100)*.01)continue;
        const double px=(double(a)+.1+.8*random(a,b,salt+1))*cell;
        const double pz=(double(b)+.1+.8*random(a,b,salt+2))*cell;
        const double d=std::hypot(px-x,pz-z);
        if(d>=r)continue;
        CosmicCloud item{px,170.+std::clamp(altitude,-20,160)+40.*random(a,b,salt+3),pz,
            random(a,b,salt+4)*2.*pi,1.-smooth((d-r*.62)/(r*.38)),d,
            mix(std::uint64_t(a)*0x9e3779b97f4a7c15ULL^std::uint64_t(b)*0xd1b54a32d192ed03ULL^salt)};
        if(out.count<out.items.size())out.items[out.count++]=item;
        else {auto last=std::max_element(out.items.begin(),out.items.end(),[](const auto& u,const auto& v){return u.distance<v.distance;});if(d<last->distance)*last=item;}
    }
    std::sort(out.items.begin(),out.items.begin()+out.count,[](const auto& a,const auto& b){return a.distance==b.distance?a.id<b.id:a.distance<b.distance;});
    return out;
}
// Stream points move along a continuous open path defined in world coordinates.
struct StreamPoint{double x,y,z,fade;};
inline StreamPoint streamPoint(double x,std::int64_t lane,double altitude,double phase,int seed){
    const auto s=std::uint64_t(std::clamp(seed,0,9999))+0x85b3ULL;
    return {x,190.+altitude+18.*std::sin(x*.008+phase),
        double(lane)*256.+(noise(x/180.,lane,s)-.5)*90.+8.*std::sin(x*.018-phase),
        .4+.6*noise(x/80.,lane,s+1)};
}
}
