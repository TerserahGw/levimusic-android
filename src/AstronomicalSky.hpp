#pragma once
#include "AstronomyCatalog.hpp"
#include <algorithm>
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
inline float magnitudeAlpha(float mag){return std::clamp(std::pow(10.f,-.17f*(mag+1.f)),.055f,1.f);}
inline float magnitudeSize(float mag){return std::clamp(1.4f-.14f*mag,.38f,1.7f);}
inline V starColor(float bv){
    const float t=std::clamp((bv+.35f)/2.15f,0.f,1.f);
    return {std::lerp(.65f,1.f,std::min(t*2.f,1.f)),std::lerp(.76f,.70f,t),std::lerp(1.f,.42f,t)};
}
}
