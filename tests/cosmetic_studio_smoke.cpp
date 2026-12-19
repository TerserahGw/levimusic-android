#include "../src/CosmeticStudio.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lyra_studio;
 assert(entry(0)==0&&entry(enterMs)==1&&lyra_studio::exit(0)==1&&lyra_studio::exit(exitMs)==0);
 assert(entry(400)>entry(200)&&lyra_studio::exit(400)<lyra_studio::exit(200));
 Blend b;b.reset(1000);float entryWeight=b.update(1400,true);assert(entryWeight>0&&entryWeight<1);
 assert(b.update(1400,false)==entryWeight);
 float exitWeight=b.update(1600,false);assert(exitWeight<entryWeight&&exitWeight>0);
 assert(b.update(1600,true)==exitWeight);assert(b.update(1700,true)>exitWeight);
 assert(b.update(2450,true)==1);assert(b.update(2450,false)==1);assert(b.update(3000,false)==0);
 Orbit o;o.reset(1,1000);auto a=o.update(1100,true);assert(a>1);
 float paused=o.update(1200,false);assert(paused>=a);
 for(uint64_t t=1300;t<=4000;t+=100)paused=o.update(t,false);
 assert(std::abs(o.update(100000,false)-paused)<.001f); // no jump after stalled rendering
 o.nudge(30);float moved=o.update(100100,false,-1);assert(moved>paused&&o.radius<4.1f);
 for(uint64_t t=100200;t<=104000;t+=100)o.update(t,false,-1);
 assert(std::abs(o.angle-paused-tau/12.f)<.001f&&std::abs(o.radius-3.45f)<.001f);
 for(float aspect:{.55f,1.33f,1.78f,2.4f,3.f})for(float radius:{3.45f,4.1f,4.75f})for(float angle=0;angle<tau;angle+=.1f){
  auto f=frame(angle,aspect,radius);
  assert(std::abs(std::hypot(f.dx,f.dz)-radius)<.001f);
  assert(std::abs(f.dy-cameraLift)<.001f&&focusHeight+f.dy<1.45f);
  assert(std::abs(f.aimY+.04f)<.001f&&lookDrop<.35f);
  const float rx=std::cos(angle),rz=-std::sin(angle);
  const float offset=-((f.aimX+f.dx)*rx+(f.aimZ+f.dz)*rz);
  assert(offset>=.549f&&offset<=3.201f);
 }
}
