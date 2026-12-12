#include "../src/CinematicMotion.hpp"
#include <cassert>
#include <cmath>
using namespace lyra_cine;
float distance(Shot a,Shot b){return std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z));}
int main(){
 assert(shotDuration(15,200,2*pi,4.5f)>7500);
 assert(shotDuration(25,100,.2f,4.f)==25000);
 Motion m;
 uint64_t clock=1000000;
 const Shot a{0,1,4,0,0,0},b{0,2,-4,.2f,.1f,.05f};
 auto last=m.update(a,1,clock,85,1800);
 clock+=16667;
 auto out=m.update(b,2,clock,85,1800);
 assert(distance(last,out)<.0001f);
 for(int i=0;i<420;++i){clock+=16667;last=out;out=m.update(b,2,clock,85,1800);assert(distance(last,out)<.15f);assert(std::hypot(out.x,out.z)>3.99f);}
 assert(distance(out,b)<.001f);
 // Changing frame cadence must not change the stationary target response.
 Motion slow,fast;slow.update(a,1,1000000,85,1800);fast.update(a,1,1000000,85,1800);
 slow.update(b,2,1000000,85,1800);fast.update(b,2,1000000,85,1800);
 Shot x{},y{};
 for(int i=1;i<=120;++i)x=slow.update(b,2,1000000+uint64_t(i)*1000000/30,85,1800);
 for(int i=1;i<=240;++i)y=fast.update(b,2,1000000+uint64_t(i)*1000000/60,85,1800);
 assert(distance(x,y)<.08f);
 // Full angular wrap: no reversal or discontinuity at +/- pi.
 Motion wrap;clock=1000000;last=wrap.update(cartesian({4,3.1f,1,0,0,0}),1,clock,85,1800);
 for(int i=1;i<=360;++i){clock+=16667;out=wrap.update(cartesian({4,3.1f+i*.012f,1,0,0,0}),1,clock,85,1800);assert(distance(last,out)<.12f);assert(std::isfinite(out.x)&&std::isfinite(out.z));last=out;}
 wrap.reset();assert(!wrap.ready);
 // Procedural acceleration remains bounded across a mid-motion shot reversal.
 Motion continuous;clock=1000000;continuous.update(a,1,clock,85,1800,true);
 for(int k=1;k<=360;++k){
  clock+=16667;const float old=continuous.velocity.angle;
  const int serial=k<180?1:2;
  const auto pose=continuous.update(cartesian({4,k<180?k*.01f:1.8f-(k-180)*.01f,1,0,0,0}),serial,clock,85,1800,true);
  assert(std::abs(continuous.velocity.angle-old)<=2.4f*.016667f+.0001f);
  assert(std::abs(continuous.velocity.angle)<=1.301f&&std::hypot(pose.x,pose.z)>=3.99f);
 }
 // The camera settles on a stationary target rather than oscillating indefinitely.
 for(int k=0;k<600;++k){clock+=16667;continuous.update(b,3,clock,85,1800,true);}
 assert(distance(cartesian(continuous.current),b)<.01f&&std::abs(continuous.velocity.angle)<.01f);
 continuous.reset();assert(continuous.velocity.angle==0.f);
 // The smoothed paths must remain inside the existing native translation bound.
 for(int shot=0;shot<shotCount;++shot){
  Motion pathMotion;clock=1000000;
  for(int i=0;i<=600;++i){clock+=16667;auto p=pathMotion.update(path(shot,i/600.f,.7f,1),shot,clock,85,1800);
   const float radius=std::hypot(p.x,p.z),len=std::hypot(radius,p.y);
   assert(radius>=1.649f&&radius<=5.001f&&p.y>=-.351f&&p.y<=3.151f);
   const float safe=safeScale(4.f,len);assert(safe>0&&4.f+safe*len<=9.651f);
  }
 }
}
