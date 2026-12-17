#include "../src/GroundResonance.hpp"
#include "../src/UniversalAfkInput.hpp"
#include <cassert>
int main(){
 using namespace lyra_ground;
 for(int s=16;s<=19;++s)for(int t=0;t<4;++t)for(int b=0;b<300;++b)for(int l=1;l<=4;++l){
  auto p=plan(t,48,b,l,true,s);
  assert(cost(p)<=b&&p.layers<=t+1&&p.layers<=l);
  if(p.layers)assert(p.segments%(s==18?6:4)==0);
  auto core=plan(t,48,b,l,false,s);
  assert(p.segments==core.segments&&p.layers==core.layers);
 }
 Pulses p;p.update(.8f,.25f,1,.016f,false);assert(p.values[0].energy>.19f&&p.active()==1);
 for(int i=0;i<10;++i)p.update(.8f,.25f,1,.016f,false);
 assert(p.cursor==1&&Pulses::fade(p.values[0])>0);
 p.update(0,1,2,.2f,false);p.update(.8f,1,3,.016f,false);assert(p.cursor==2);
 p.update(.8f,1,3,.016f,false);assert(p.cursor==2);
 for(int i=0;i<10;++i)p.update(0,0,3,.2f,false,false);
 assert(p.active()==0);
 p.update(0,0,0,0,true);assert(p.cursor==0&&Pulses::fade(p.values[0])==0);
 assert(spectrumPosition(0,24)==spectrumPosition(24,24));
 assert(spectrumPosition(12,24)==1.f);
 assert(std::abs(hexRadius(0,1)-.8660254f)<.001f);
 assert(std::abs(hexRadius(tau/12,1)-1.f)<.001f);
 for(int i=0;i<300;++i)assert(wave(.1f*i,.3f*i,0,0,0)>=.025f);
 struct V {float x=0,y=0,z=0;};
 Anchor<V> anchor;
 assert(anchor.update({0,0,0},4,true,.02f,true).x==0);
 assert(anchor.update({1,0,0},4,true,.02f,false).x==0);
 for(int i=0;i<20;++i)anchor.update({8,0,0},4,true,.05f,false);
 assert(anchor.value.x==8&&anchor.alpha>.5f);
 assert(anchor.update({9,2,1},4,false,.02f,false).x==9&&anchor.alpha==1.f);
 using namespace lyra_afk;
 assert(!playerMotion(.015f,.3f,.2f));
 assert(!playerMotion(0,359.8f,0));
 assert(playerMotion(.08f,0,0)&&playerMotion(0,2,0));
 assert(!cameraMotion(.10f,.9998f,.999f,Phase::Idle));
 assert(cameraMotion(.4f,1,1,Phase::Idle));
 assert(cameraMotion(0,.99f,1,Phase::Entry));
 assert(!cameraMotion(.08f,.9998f,1,Phase::Settle));
 CameraEvidence evidence;
 assert(!evidence.moved(.23f,1,1,Phase::Idle,100));
 assert(!evidence.moved(.02f,1,1,Phase::Idle,116)&&!evidence.since);
 assert(!evidence.moved(.3f,1,1,Phase::Idle,200));
 assert(!evidence.moved(.3f,1,1,Phase::Idle,379));
 assert(evidence.moved(.3f,1,1,Phase::Idle,380));
 assert(evidence.moved(.9f,1,1,Phase::Idle,390));
 assert(!evidence.since);
 Warmup warm;
 for(uint64_t t=100;t<2100;t+=20)assert(!warm.update(t));
 assert(warm.update(2100));warm.reset();
 assert(!warm.update(3000));
}
