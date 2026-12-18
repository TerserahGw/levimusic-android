#include "../src/CinematicScenes.hpp"
#include <cassert>
#include <cmath>
#include <array>
int main(){
 using namespace lyra_cine;
 const uint64_t dur=20000;
 assert(timeline(0,dur).black==1);
 assert(timeline(blackHoldMs+fadeMs,dur).black==0);
 assert(timeline(dur+blackHoldMs+fadeMs,dur).progress==1);
 assert(timeline(dur+transitionMs-1,dur).black==1);
 float old=0;for(uint64_t t=0;t<dur+transitionMs;++t){const auto a=timeline(t,dur);assert(a.progress+1e-6f>=old&&a.progress<=1.000001f&&a.black>=0&&a.black<=1);old=a.progress;}
 uint32_t seed=12;Director director;int last=-1;
 for(int cycle=0;cycle<20;++cycle){std::array<bool,shotCount> seen{};for(int i=0;i<shotCount;++i){int n=director.next(seed);assert(n>=0&&n<shotCount&&!seen[n]&&n!=last);seen[n]=true;last=n;}}
 for(int group=1;group<=4;++group){
  Director filtered;int prior=-1;
  for(int cycle=0;cycle<12;++cycle){
   std::array<bool,shotCount> seen{};
   for(int i=0;i<shotCount/4;++i){int n=filtered.next(seed,group);assert(family(n)==group-1&&!seen[n]&&prior!=n);seen[n]=true;prior=n;}
  }
 }
 for(int i=0;i<shotCount;++i)for(int direction:{-1,1})for(int k=0;k<=200;k++)for(float scale:{.91f,1.09f}){
  auto v=path(i,k/200.f,.7f,direction,{scale,.16f,1.08f,2.f,-1});
  assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));
  assert(std::hypot(v.x,v.z)>=2.649f&&std::hypot(v.x,v.z)<=5.001f);
  assert(v.y>=-.351f&&v.y<=3.151f&&std::abs(v.roll)<=.068f&&std::abs(v.framing)<=.451f);
  const auto l=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
  for(float native:{1.f,4.f,5.5f,7.f}){float a=safeScale(native,l);assert(a>=0&&a<=1);if(a>0)assert(native+a*l<9.651f);}
 }
 assert(safeScale(12,4)==0&&barPixels(1000,1000)==90&&barPixels(1000,0)==0);
}
