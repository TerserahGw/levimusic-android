#include "../src/LyricsFlightDynamics.hpp"
#include "flight_device_samples.hpp"
#include <cassert>
#include <array>
struct V{float x=0,y=0,z=0;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,float n){return {a.x*n,a.y*n,a.z*n};}
int main(){
 using namespace lm_flight;
 constexpr std::array<float,8> x{-.30f,.24f,-.08f,.35f,-.35f,.06f,.13f,-.35f};
 constexpr std::array<float,8> y{.17f,.22f,-.05f,-.14f,-.20f,.12f,-.25f,.015f};
 const auto front=packFront({.80f,.25f,.60f,.16f,.80f,.90f,.50f,.20f},{.12f,.18f,.09f,.14f,.18f,.09f,.21f,.10f});
 assert(front.size()==8);
 for(size_t i=0;i<front.size();++i){assert(front[i].scale>0.f&&front[i].scale<=1.f);}
 Composition<V> c;V direction{0,0,1};
 float blend=0,vert=0,span=4;bool vLatch=false;size_t count=0;
 for(const auto& s:flightDeviceSamples){
    // The log has magnitudes, not a measured 3D vector. Test synthetic
    // reversals and use the recorded frame interval at each sample.
    const V v{0,s.vertical,s.horizontal*(count%15<5?-1.f:1.f)};
    const float speed=length(v);
    const float dt=s.frameMs;
    for(float elapsed=0;elapsed<1000;elapsed+=dt){
        vLatch=vertical(v,vLatch);
        blend=lm_lyrics_motion::blendStep(blend,activation(v,speed,70,0,blend>.1f,true),dt);
        direction=travelDirection(v,V{0,0,1},direction,dt,.75f);
        vert+=(float(vLatch)-vert)*response(dt,180);
        span+=(distance(speed,8,64,3)-span)*response(dt,220);
        const float depth=s.view==2?4.f:vLatch?std::clamp(span*.65f,3.f,11.f):std::clamp(span,3.f,64.f);
        const auto center=c.update({0,vLatch?std::copysign(.11f,v.y):-.035f,depth},dt,false,.75f);
        const auto fit=compositionFit(center,.75f,vert,.70f,s.view==2);
        for(size_t i=0;i<x.size();++i){
            const auto p=composedLocal(center,s.view==2?front[i].x:x[i],s.view==2?front[i].y:y[i],float(i)*.025f,fit,.30f);
            assert(std::isfinite(p.x)&&std::isfinite(p.y)&&p.z>=1.f&&p.z<=74.f);
            assert(std::abs(p.x/p.z)<.43f&&std::abs(p.y/p.z)<.27f);
            const float angular=angularScale(p.z,2.f,.5f,fit.scale)/p.z;
            assert(angular>0.f&&std::isfinite(angular));
        }
        assert(std::isfinite(blend)&&blend>=0&&blend<=1);
    }
    ++count;
 }
 assert(count==126);
}
