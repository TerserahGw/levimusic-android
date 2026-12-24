// Beta10 part A: Deep Dark Sculk (6), End Void (7), Mangrove Fireflies (8).
// Deterministic: pure logic only, no wall clock / date dependence.
#include "../src/NewEnvironments.hpp"
#include <cassert>
#include <cmath>
using namespace lyra_newenv;
int main(){
 int f=-1;
 assert(kCount==9&&kSculk==6&&kVoid==7&&kFirefly==8);
 assert(parseKey("envSculkEnabled",f)==6&&f==kEnabled);
 assert(parseKey("envVoidColor",f)==7&&f==kColor);
 assert(parseKey("envFireflyReactive",f)==8&&f==kReactive);
 assert(parseKey("envSculkBogus",f)==-1);
 for(int e=6;e<9;++e){
  assert(!enabled(e)); // default off
  assert(get(e,kEnabled)==0&&get(e,kExtra)==1&&get(e,kReactive)==1);
  assert(particleCount(e,0)<particleCount(e,3)&&particleCount(e,3)<=160);
  setValue(e,kDensity,200);assert(particleCount(e,3)==160); // cap
  setValue(e,kDensity,defaultFor(e,kDensity));
  for(int c=0;c<6;++c){const auto col=color(e,c);
   assert(col.r>=0.f&&col.r<=1.f&&col.g>=0.f&&col.g<=1.f&&col.b>=0.f&&col.b<=1.f);}
 }
 assert(defaultFor(kVoid,kSpeed)<defaultFor(kSculk,kSpeed)); // slower drift
 // Reactive wiring: Sculk=bass, Fireflies=melody(mid), Void gentle energy.
 assert(reactiveGain(kSculk,0.f,1.f,0.f)>reactiveGain(kSculk,0.f,0.f,0.f));
 assert(reactiveGain(kFirefly,0.f,0.f,0.f,1.f)>reactiveGain(kFirefly,0.f,0.f,0.f,0.f));
 assert(reactiveGain(kVoid,1.f,0.f,0.f)>reactiveGain(kVoid,0.f,0.f,0.f));
 assert(reactiveGain(kVoid,1.f,0.f,0.f)<reactiveGain(kSculk,0.f,1.f,0.f));
 setValue(kSculk,kReactive,0);assert(reactiveGain(kSculk,1.f,1.f,1.f,1.f)==1.f);
 setValue(kSculk,kReactive,1);
 // Sensor alternation: neighbours opposite phase at t where sin peaks.
 const float t=3.14159265f/(2.f*2.2f); // sin(2.2t)=1
 assert(sensorGlow(t,0,1.f,0.f)>sensorGlow(t,1,1.f,0.f)+.3f);
 assert(sensorGlow(t,1,1.f,1.f)>sensorGlow(t,1,1.f,0.f)); // bass lifts all
 for(int i=0;i<8;++i){const float g=sensorGlow(1.3f,i,1.f,.5f);assert(g>=0.f&&g<=1.f);}
 // Firefly blink bounded, melody brightens; void twinkle shallow.
 for(float tt=0.f;tt<10.f;tt+=.37f){
  const float b=fireflyBlink(tt,1.f,.5f);assert(b>=0.f&&b<=1.f);
  const float w=voidTwinkle(tt,2.f);assert(w>=.4f&&w<=1.f);
 }
 assert(fireflyBlink(3.14159265f/1.7f,0.f,1.f)>fireflyBlink(3.14159265f/1.7f,0.f,0.f));
 // Auto-theme decisions: opt-in + choice + signal all required.
 assert(isNightHour(19)&&isNightHour(23)&&isNightHour(4)&&!isNightHour(5)&&!isNightHour(12)&&!isNightHour(18));
 assert(deepCave(true,-1.f)&&!deepCave(true,0.f)&&!deepCave(false,-40.f));
 const AutoSignals deep{true,false,false,-32.f,12},shallow{true,false,false,20.f,12};
 const AutoSignals night{false,true,false,64.f,22},day{false,true,false,64.f,12};
 const AutoSignals nightWater{false,true,true,64.f,22},nightCave{true,false,false,64.f,22};
 assert(autoSculkWanted(true,3,deep));
 assert(!autoSculkWanted(false,3,deep)&&!autoSculkWanted(true,2,deep)&&!autoSculkWanted(true,3,shallow));
 assert(autoFireflyWanted(true,1,night));
 assert(!autoFireflyWanted(false,1,night)&&!autoFireflyWanted(true,0,night));
 assert(!autoFireflyWanted(true,1,day)&&!autoFireflyWanted(true,1,nightWater)&&!autoFireflyWanted(true,1,nightCave));
 // updateAutoTheme owns only 6/8 and defaults off.
 updateAutoTheme(deep);assert(!enabled(kSculk)); // autoThemeOn still false
 autoThemeOn=true;autoCaveChoice=3;autoNightChoice=1;
 updateAutoTheme(deep);assert(enabled(kSculk)&&!enabled(kFirefly));
 updateAutoTheme(night);assert(!enabled(kSculk)&&enabled(kFirefly));
 updateAutoTheme(day);assert(!enabled(kSculk)&&!enabled(kFirefly));
 autoThemeOn=false;autoCaveChoice=0;autoNightChoice=0;updateAutoTheme(night);
 // Fade works for new indices.
 float prev=0.f;for(int i=0;i<20;++i){const float v=fadeStep(kFirefly,true,.1f);assert(v>=prev&&v<=1.f);prev=v;}
 assert(prev>.99f&&anyVisible());
 for(int i=0;i<20;++i)fadeStep(kFirefly,false,.1f);
 assert(!fading(kFirefly)&&!anyEnabled());
 return 0;
}
