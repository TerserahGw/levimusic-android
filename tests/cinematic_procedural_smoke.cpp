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
 for(int quality=0;quality<=2;++quality){ProceduralPath p;p.build(18,0,1,{},100,lyra_cine_smart::Phase::Climax,seed,nullptr,quality,0);assert(p.used==pathKnots(quality,0));const auto duration=p.minimumDuration();for(int j=p.used;j<ProceduralPath::count;++j)p.knots[j].angle=99999.f;assert(p.minimumDuration()==duration);for(int i=0;i<=100;++i){auto q=p.sample(i*.01f);assert(std::hypot(q.x,q.z)>=2.649f&&std::hypot(q.x,q.z)<=5.001f);}}
 ProceduralPath p;p.build(0,0,1,{},0,lyra_cine_smart::Phase::Neutral,seed);lyra_terrain::Result terrain;assert(positiveRisk(p,terrain,0,0,0,1,0)==0);terrain.hitKnown[0]=true;terrain.hitBlocks[0]={0,0,0};assert(positiveRisk(p,terrain,0,0,0,1,0)==9);
 RecoveryGate recovery;assert(recovery.ready(1000));recovery.begin(1000);recovery.obstructed(2000);assert(!recovery.ready(16999)&&recovery.ready(17000));recovery.begin(17000);recovery.obstructed(18000);assert(recovery.until==48000);recovery.begin(48000);recovery.obstructed(49000);assert(recovery.until==109000);recovery.begin(109000);recovery.obstructed(140000);assert(recovery.until==155000);recovery.reset();assert(recovery.ready(1));
 TargetLead lead;lead.observe(0,0,0,1000);lead.observe(.05f,0,0,1050);assert(lead.lead(1050).x>0&&lead.lead(1050).x<=.12f);lead.observe(4,0,0,1100);assert(lead.lead(1100).x==0);assert(lead.lead(1500).x==0);
 assert(continuityDirection(.5f,-1,true)==1&&continuityDirection(-.5f,1,true)==-1&&continuityDirection(.5f,-1,false)==-1);
 lyra_cine_smart::Cue dense;dense.timed=dense.vocal=true;dense.localDensity=6;
 auto gain=compositionGain(dense,true);assert(gain.framing<1.f&&gain.roll<1.f&&gain.aim==1.f);assert(compositionGain(dense,false).roll==1.f);
 RhythmMotion rhythm;lyra_music_signal::Sample s{.8f,.2f,.2f,.9f,.7f,120,.9f,1,1000,1000,true};
 rhythm.update(s,1000,true,100,100,100);assert(rhythm.pulse==0);
 s.serial=2;s.stamp=1050;rhythm.update(s,1050,true,100,100,100);assert(rhythm.pulse>0&&rhythm.dolly(100)<=.055f);
 for(uint64_t n=1100;n<2000;n+=50)rhythm.update(s,n,false,100,100,100);
 assert(rhythm.pulse<.01f);
 rhythm.reset();s.serial=10;s.stamp=2000;s.beatAt=2000;rhythm.update(s,2000,true,100,100,100);
 s.serial=11;s.stamp=2300;rhythm.update(s,2300,true,100,100,100);assert(rhythm.pulse==0.f);
 s.serial=12;s.stamp=3000;s.beatAt=3000;rhythm.update(s,3000,true,100,100,100);assert(rhythm.pulse==0.f);
}
