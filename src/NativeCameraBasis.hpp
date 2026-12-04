#pragma once
#include <cmath>
namespace lm_native_camera {
template<class V> bool basis(V forward,V up,V expected,V& f,V& r,V& u) {
    auto dot=[](V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;};
    auto cross=[](V a,V b){return V{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};};
    const float ff=dot(forward,forward),uu=dot(up,up);
    if(!std::isfinite(ff)||!std::isfinite(uu)||ff<.81f||ff>1.21f||uu<.81f||uu>1.21f)return false;
    forward=forward*(1.f/std::sqrt(ff));up=up*(1.f/std::sqrt(uu));
    const float alignment=dot(forward,expected);
    if(!std::isfinite(alignment)||alignment<.5f||std::abs(dot(forward,up))>.12f)return false;
    auto right=cross(forward,up);const float rr=dot(right,right);
    if(!std::isfinite(rr)||rr<.8f)return false;
    f=forward;r=right*(1.f/std::sqrt(rr));u=cross(r,f);
    return true;
}
}
