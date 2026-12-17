#include "../src/GroundResonance.hpp"
#include "../src/UniversalAfkInput.hpp"
#include <cassert>
int main(){
 using namespace lyra_ground;
 for(int t=0;t<4;++t)for(int b=0;b<300;++b)for(int l=1;l<=4;++l){
  auto p=plan(t,48,b,l,true);
  assert(p.segments*p.layers*(p.glow?2:1)<=b&&p.layers<=t+1&&p.layers<=l);
 }
 Pulses p;p.update(.8f,.016f,false);assert(p.values[0].energy>.7f);
 for(int i=0;i<10;++i)p.update(.8f,.016f,false);
 assert(p.cursor==1&&Pulses::fade(p.values[0])>0);
 p.update(0,.2f,false);p.update(.8f,.016f,false);assert(p.cursor==2);
 p.update(0,0,true);assert(p.cursor==0&&Pulses::fade(p.values[0])==0);
 using namespace lyra_afk;
 assert(!playerMotion(.015f,.3f,.2f));
 assert(!playerMotion(0,359.8f,0));
 assert(playerMotion(.08f,0,0)&&playerMotion(0,2,0));
 assert(!cameraMotion(.10f,.9998f,.999f,Phase::Idle));
 assert(cameraMotion(.4f,1,1,Phase::Idle));
 assert(cameraMotion(0,.99f,1,Phase::Entry));
 assert(!cameraMotion(.08f,.9998f,1,Phase::Settle));
}
