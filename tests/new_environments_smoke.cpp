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
  assert(lyra_newenv::get(e,lyra_newenv::kDensity)==100);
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
 return 0;
}
