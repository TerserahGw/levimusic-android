#include "../src/CelestialRework.hpp"
#include <cassert>
#include <cmath>
using namespace lyra_celestial;
int main(){
 for(int tier=0;tier<=3;++tier)for(int quota=0;quota<=540;++quota)for(int layers=1;layers<=4;++layers)for(int density:{10,50,100}){
  const auto p=plan(quota,tier,layers,density);
  assert(p.cost<=static_cast<unsigned>(quota));
  if(p.layers){assert(p.layers<=layers&&p.layers<=tier+1&&p.segments>=6&&p.sparks<=p.layers);assert(p.cost==static_cast<unsigned>(p.layers*p.segments*p.bands+p.sparks));}
  else assert(quota<6 || p.cost==0);
 }
 const auto high=plan(108,3,3,100);assert(high.layers==3&&high.bands==2);
 const auto low=plan(7,0,4,100);assert(low.layers==1&&low.bands==1);
 const auto a=halo(.8f,100.f,0,48.f,25.f,0,0),b=halo(.8f,100.f,0,48.f,25.f,1,1),c=halo(.8f,100.f,2,48.f,25.f,0,0);
 assert(std::hypot(b.x,b.z)>std::hypot(a.x,a.z));assert(std::abs(a.y-c.y)>1.f);
 const auto start=halo(0,100,0,48,25,0,0),end=halo(tau,100,0,48,25,0,0);
 assert(std::hypot(start.x-end.x,start.z-end.z)<.001f&&std::abs(start.y-end.y)<.001f);
 for(int i=0;i<=100;++i){
  const float u=i/100.f;
  for(int l=0;l<4;++l){
   auto p=stream(u,20000,l,48,25,.8,.7);
   assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z));assert(streamLight(u,100,l)>=0&&streamLight(u,100,l)<=1);
   assert(cloudRim(u*tau,1,.3,100,1)>.5f&&cloudRim(u*tau,1,.3,100,1)<1.5f);
  }
 }
 // Just before and after phase wrap no geometry should teleport.
 for(int l=0;l<4;++l)for(float u:{0.f,.2f,.5f,.8f,1.f}){
  const float t=tau/(2.f*.045f);
  const auto p=stream(u,t-.001f,l,48,25,.8,.7);
  const auto q=stream(u,t+.001f,l,48,25,.8,.7);
  assert(std::hypot(std::hypot(p.x-q.x,p.z-q.z),p.y-q.y)<.03f);
 }
 assert(streamLight(0,0,0)==0&&streamLight(1,0,0)==0);
}
