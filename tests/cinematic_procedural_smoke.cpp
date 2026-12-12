#include "../src/CinematicProcedural.hpp"
#include <cassert>
int main(){
 using namespace lyra_cine;uint32_t seed=17;
 for(int shot=0;shot<shotCount;++shot)for(int pass=0;pass<8;++pass){
  ProceduralPath p;p.build(shot,2.f,pass%2?1:-1,{},75,lyra_cine_smart::Phase::Climax,seed);
  assert(p.ready&&p.minimumDuration()>=7500&&p.minimumDuration()<=120000);
  auto prev=p.sample(0);
  for(int i=1;i<=1000;++i){auto x=p.sample(i/1000.f);float r=std::hypot(x.x,x.z);
   assert(std::isfinite(r)&&r>=2.649f&&r<=5.001f&&x.y>=-.351f&&x.y<=3.151f);
   assert(std::hypot(x.x-prev.x,x.z-prev.z)<.2f);prev=x;
  }
  auto start=polar(prev);ProceduralPath next;next.build((shot+1)%shotCount,-1.f,-1,{},100,lyra_cine_smart::Phase::Quiet,seed,&start);
  auto q=next.sample(0);assert(std::hypot(q.x-prev.x,q.z-prev.z)<.001f&&std::abs(q.y-prev.y)<.001f);
 }
 RhythmMotion rhythm;lyra_music_signal::Sample s{.8f,.2f,.2f,.9f,.7f,120,.9f,1,1000,1000,true};
 rhythm.update(s,1000,true,100,100,100);assert(rhythm.pulse==0);
 s.serial=2;s.stamp=1050;rhythm.update(s,1050,true,100,100,100);assert(rhythm.pulse>0&&rhythm.dolly(100)<=.055f);
 for(uint64_t n=1100;n<2000;n+=50)rhythm.update(s,n,false,100,100,100);
 assert(rhythm.pulse<.01f);
}
