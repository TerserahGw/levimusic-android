#include "../src/NewEnvironments.hpp"
#include <cassert>
#include <cmath>
int main(){
 int f=-1;
 assert(lyra_newenv::parseKey("envSakuraDensity",f)==0&&f==lyra_newenv::kDensity);
 assert(lyra_newenv::parseKey("envRainReactive",f)==5&&f==lyra_newenv::kReactive);
 assert(lyra_newenv::parseKey("envFooEnabled",f)==-1);
 assert(lyra_newenv::parseKey("ambientIntensity",f)==-1);
 for(int e=0;e<lyra_newenv::kCount;++e){
  assert(!lyra_newenv::enabled(e)); // defaults off
  assert(lyra_newenv::get(e,lyra_newenv::kDensity)==lyra_newenv::defaultFor(e,lyra_newenv::kDensity));
  assert(lyra_newenv::particleCount(e,3)>lyra_newenv::particleCount(e,0));
  assert(lyra_newenv::particleCount(e,3)<=160);
  for(int c=0;c<6;++c){
   const auto col=lyra_newenv::color(e,c);
   assert(col.r>=0.f&&col.r<=1.f&&col.g>=0.f&&col.b<=1.f);
  }
 }
 lyra_newenv::setValue(0,lyra_newenv::kEnabled,1);
 assert(lyra_newenv::enabled(0)&&lyra_newenv::anyEnabled());
 lyra_newenv::setValue(0,lyra_newenv::kDensity,999);
 assert(lyra_newenv::get(0,lyra_newenv::kDensity)==200); // clamped
 lyra_newenv::autoActive()[1]=true;
 assert(lyra_newenv::enabled(1)); // auto-theme override
 assert(lyra_newenv::lightning(0.f)>.9f);
 assert(lyra_newenv::lightning(2.f)==0.f);
 assert(lyra_newenv::gust(1.f,0.f)>=.35f&&lyra_newenv::gust(1.f,0.f)<=1.f);
 assert(lyra_newenv::reactiveGain(2,0.f,1.f,0.f)>lyra_newenv::reactiveGain(2,0.f,0.f,0.f));

 // Beta7: per-env seeds, eased fade, equal-power gains.
 assert(lyra_newenv::defaultFor(5,lyra_newenv::kDensity)>lyra_newenv::defaultFor(3,lyra_newenv::kDensity));
 assert(lyra_newenv::defaultFor(5,lyra_newenv::kSize)==100); // rain slant neutral
 float prev=0.f;for(int i=0;i<20;++i){const float f=lyra_newenv::fadeStep(0,true,.1f);assert(f>=prev&&f<=1.f);prev=f;}
 assert(prev>.99f&&lyra_newenv::anyVisible());
 for(int i=0;i<20;++i)lyra_newenv::fadeStep(0,false,.1f);
 assert(!lyra_newenv::fading(0));
 assert(std::abs(lyra_newenv::equalPowerOut(0.f)-1.f)<1e-6f);
 assert(std::abs(lyra_newenv::equalPowerIn(1.f)-1.f)<1e-6f);
 const float mid=lyra_newenv::equalPowerOut(.5f);
 assert(std::abs(mid*mid+lyra_newenv::equalPowerIn(.5f)*lyra_newenv::equalPowerIn(.5f)-1.f)<1e-5f);
 assert(mid>.7f); // no linear 0.5 dip
 return 0;
}
