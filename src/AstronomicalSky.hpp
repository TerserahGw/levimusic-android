#pragma once
#include "AstronomyCatalog.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstdint>
namespace lyra_astronomy {
constexpr double pi=3.14159265358979323846;
constexpr double rad=pi/180.;
inline double wrap(double x){return std::remainder(x,2.*pi);}
inline double sidereal(std::int64_t unixSeconds,double longitude){
    const double days=double(unixSeconds)/86400.-10957.5;
    return wrap((280.46061837+360.98564736629*days+std::clamp(longitude,-180.,180.))*rad);
}
struct Observer{
    double c,s,ct,st;
    Observer(double latitude,double lst):c(std::cos(std::clamp(latitude,-90.,90.)*rad)),s(std::sin(std::clamp(latitude,-90.,90.)*rad)),ct(std::cos(lst)),st(std::sin(lst)){}
    // Minecraft +X east, +Z south, +Y up. Equatorial J2000 unit vectors.
    V project(V v)const{
        const double meridian=v.x*ct+v.z*st;
        return {float(-v.x*st+v.z*ct),float(s*v.y+c*meridian),float(s*meridian-c*v.y)};
    }
};
// Clip a constellation segment to the visible hemisphere instead of
// rejecting both ends when only one is below the horizon.
inline bool clipHorizon(V& a,V& b,float horizon=-.015f){
    if(a.y<horizon&&b.y<horizon)return false;
    if(a.y<horizon||b.y<horizon){
        V& low=a.y<horizon?a:b;
        const V high=a.y<horizon?b:a;
        const float t=(horizon-low.y)/(high.y-low.y);
        low={std::lerp(low.x,high.x,t),horizon,std::lerp(low.z,high.z,t)};
    }
    return true;
}
// Clip against a camera plane, not a guessed horizontal/vertical FOV.
inline float projection(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline bool clipForward(V& a,V& b,V forward,float nearPlane){
    const float da=projection(a,forward)-nearPlane,db=projection(b,forward)-nearPlane;
    if(da<0.f&&db<0.f)return false;
    if(da<0.f||db<0.f){
        const float t=da/(da-db);
        const V p{std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),std::lerp(a.z,b.z,t)};
        if(da<0.f)a=p;else b=p;
    }
    return true;
}
// The particle softView function expects distances in blocks. Catalog
// positions are unit directions, so use an angular score instead.
inline float angularCoverage(float depth,float side,float up){
    if(depth<=0.f)return 0.f;
    const float x=std::abs(side)/std::max(depth,.001f);
    const float y=std::abs(up)/std::max(depth,.001f);
    const float edge=std::max(x/1.8f,y/1.3f);
    return std::clamp(1.f-edge*.45f,0.f,1.f);
}
// A long segment may cross the screen even when both endpoints and the
// midpoint are outside. In perspective space its projection is a straight line.
inline float segmentCoverage(V a,V b,V forward,V right,V up){
    const float za=std::max(projection(a,forward),.015f),zb=std::max(projection(b,forward),.015f);
    const float ax=projection(a,right)/za,ay=projection(a,up)/za;
    const float bx=projection(b,right)/zb,by=projection(b,up)/zb;
    const float dx=bx-ax,dy=by-ay;
    const float norm=dx*dx+dy*dy;
    const float t=norm>.000001f?std::clamp(-(ax*dx+ay*dy)/norm,0.f,1.f):0.f;
    return std::max({angularCoverage(1.f,ax,ay),angularCoverage(1.f,bx,by),
                     angularCoverage(1.f,ax+t*dx,ay+t*dy)});
}
inline float linePriority(float coverage,bool retained){
    return std::clamp(coverage,0.f,1.f)+(retained?.055f:0.f);
}
inline float lineHalfWidth(float radius,int percent){
    return radius*.0004f*std::clamp(percent,25,300)*.01f;
}
inline float lineOpacity(int percent){return std::clamp(percent,0,100)*.01f;}
// Invisible lines must not compete with visible stars for geometry.
inline std::size_t lineBudget(std::size_t available,bool enabled,int opacity){
    return enabled&&opacity>0?std::min(available*3/5,std::size_t(448)):0;
}
inline float magnitudeAlpha(float mag){return std::clamp(std::pow(10.f,-.17f*(mag+1.f)),.055f,1.f);}
inline float magnitudeSize(float mag){return std::clamp(1.4f-.14f*mag,.38f,1.7f);}
inline V starColor(float bv){
    const float t=std::clamp((bv+.35f)/2.15f,0.f,1.f);
    return {std::lerp(.65f,1.f,std::min(t*2.f,1.f)),std::lerp(.76f,.70f,t),std::lerp(1.f,.42f,t)};
}
// J2000 Galactic plane, basis vectors from the standard ICRS-to-Galactic rotation.
// The band is an artistic emission model, not a photographic sky survey.
inline V galactic(double longitude,double latitude){
    const double x=std::cos(latitude)*std::cos(longitude),y=std::cos(latitude)*std::sin(longitude),z=std::sin(latitude);
    return {float(-.0548755604*x+.4941094279*y-.8676661490*z),
            float(-.4838350155*x+.7469822445*y+.4559837762*z),
            float(-.8734370902*x-.4448296300*y-.1980763734*z)};
}
inline float galacticGlow(double longitude){
    return float(.26+.74*std::pow(.5+.5*std::cos(longitude),3.));
}
// More catalog stars than the original small five-star figures, still bounded
// by the overall renderer cap and other environment reservations.
inline std::size_t skyBudget(int tier,unsigned mask,std::size_t available,bool astronomy){
    constexpr std::array<std::size_t,4> legacy{60,160,320,540},expanded{100,300,650,1250};
    const auto q=std::clamp(tier,0,3);
    return mask?std::min(available,astronomy?expanded[q]:legacy[q]):0;
}
// Protect the enabled catalog from being starved by other geometry passes.
struct VisualReserve {std::size_t ground,ribbon,wave,trail;};
inline VisualReserve protectCatalog(std::size_t cap,VisualReserve v,bool astronomical){
    if(!astronomical||!cap)return v;
    const std::size_t floor=std::min(cap/4,std::size_t(320));
    const std::size_t other=cap-floor;
    const std::size_t total=v.ground+v.ribbon+v.wave+v.trail;
    if(total<=other)return v;
    return {v.ground*other/total,v.ribbon*other/total,v.wave*other/total,v.trail*other/total};
}
inline std::size_t starShare(std::size_t reserve,unsigned mask,unsigned effect){
    if(effect>=5||!(mask&(1U<<effect)))return 0;
    constexpr std::array<unsigned,5> weights{3,2,8,1,1};
    unsigned total=0,before=0;
    for(unsigned i=0;i<5;++i)if(mask&(1U<<i)){total+=weights[i];if(i<effect)before+=weights[i];}
    return reserve*(before+weights[effect])/total-reserve*before/total;
}
}
