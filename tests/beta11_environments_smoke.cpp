// Beta11: viewport-covering layered fog, soft radial discs, enveloped
// reaction + per-band colour shift (ColorReact). Pure logic, deterministic.
#include "../src/NewEnvironments.hpp"
#include <cassert>
#include <cmath>
#include <string>
using namespace lyra_newenv;
static bool near(float a,float b,float eps=1e-4f){return std::abs(a-b)<=eps;}
int main(){
 // --- ColorReact field: parse / default / clamp for all 9 environments ---
 assert(kFields==8&&kColorReact==7);
 assert(suffixes[kColorReact]=="ColorReact");
 assert(lows[kColorReact]==0&&highs[kColorReact]==200&&defaults[kColorReact]==100);
 assert(!toggles[kColorReact]);
 for(int e=0;e<kCount;++e){
  int f=-1;
  const std::string key=std::string(prefixes[size_t(e)])+"ColorReact";
  assert(parseKey(key,f)==e&&f==kColorReact);
  assert(defaultFor(e,kColorReact)==100);
  assert(get(e,kColorReact)==100);
  assert(near(colorReactStrength(e),1.f));
  setValue(e,kColorReact,999);assert(get(e,kColorReact)==200);
  setValue(e,kColorReact,-5);assert(get(e,kColorReact)==0);
  setValue(e,kColorReact,100);
 }
 int f=-1;assert(parseKey("envSakuraColorReactX",f)==-1);

 // --- Fog coverage: geometry covers viewport for aspect 0.5..3.0 ---
 for(float d:{2.6f,3.5f,4.f,6.f,8.f}){
  for(float aspect=.5f;aspect<=3.001f;aspect+=.25f){
   const auto fog=fogExtent(d); // unknown aspect: worst-case sizing
   const auto view=viewportExtent(d,aspect);
   assert(fog.halfW>=view.halfW&&fog.halfH>=view.halfH);
   assert(fogCoverage(d,aspect)>=kFogMargin-.001f);
   // Known-aspect sizing also covers, with the same margin.
   const auto exact=fogExtent(d,aspect);
   assert(exact.halfW>=view.halfW&&exact.halfH>=view.halfH);
  }
  // Wider aspect needs a wider disc; height is aspect-independent.
  assert(fogExtent(d,3.f).halfW>fogExtent(d,.5f).halfW);
  assert(near(fogExtent(d,3.f).halfH,fogExtent(d,.5f).halfH));
  // Extent scales linearly with distance (constant angular coverage).
  assert(near(fogExtent(d*2.f).halfH,2.f*fogExtent(d).halfH,1e-3f));
 }
 // Profiles: fog 1 at centre, exactly 0 at rim, monotonic; vignette 0 at
 // centre and rim with a mid-radius peak.
 assert(near(fogProfile(0.f),1.f)&&fogProfile(1.f)==0.f);
 float prev=1.f;
 for(float r=0.f;r<=1.001f;r+=.05f){const float v=fogProfile(r);assert(v<=prev+1e-6f&&v>=0.f);prev=v;}
 assert(vignetteProfile(0.f)==0.f&&near(vignetteProfile(1.f),0.f,1e-6f));
 assert(vignetteProfile(.6f)>.8f&&vignetteProfile(.6f)>vignetteProfile(.15f));
 // Bounded tessellation.
 for(int tier=0;tier<4;++tier){
  assert(fogSegments(tier)*fogRings(tier)<=96);
  assert(discSegments(tier)>=5&&discSegments(tier)<=8);
 }

 // --- No-plus distribution: disc vertices are a rotated irregular ring ---
 for(int seg:{5,6,7,8}){
  const float rot=.37f;
  float minR=9.f,maxR=0.f;int axisCollapsed=0;
  for(int k=0;k<seg;++k){
   const float radius=discVertexRadius(12345u,k);
   assert(radius>=.82f&&radius<=1.18f);
   minR=std::min(minR,radius);maxR=std::max(maxR,radius);
   const auto pt=discPoint(k,seg,rot,radius);
   assert(near(std::hypot(pt.x,pt.y),radius,1e-5f));
   // Axis-collapsed = vertex on a cardinal axis (the old diamond/plus).
   if(std::abs(pt.x)<.02f||std::abs(pt.y)<.02f)++axisCollapsed;
  }
  assert(maxR-minR>.05f); // irregular radii, not a perfect polygon
  assert(axisCollapsed<seg/2);
 }
 // Distinct seeds give distinct rotations/radii (no repeated stamp).
 assert(discVertexRadius(1u,0)!=discVertexRadius(2u,0));
 // Patch rotation variance: spread over [0,pi), rarely axis-aligned.
 {
  float mean=0.f;int nearAxis=0;constexpr int n=64;
  float rots[n];
  for(int i=0;i<n;++i){rots[i]=patchRotation(uint32_t(i*31+7));mean+=rots[i];
   const float m=std::fmod(rots[i],1.5707963f);
   if(m<.06f||m>1.5107963f)++nearAxis;}
  mean/=n;float var=0.f;
  for(float r:rots)var+=(r-mean)*(r-mean);
  var/=n;
  assert(var>.35f); // uniform on [0,pi) has variance pi^2/12 ~= .82
  assert(nearAxis<n/4);
  for(int i=0;i<n;++i){
   const float sx=patchScale(uint32_t(i*31+7),1),sz=patchScale(uint32_t(i*31+7),2);
   assert(sx>=.6f&&sx<=1.4f&&sz>=.6f&&sz<=1.4f);
  }
 }

 // --- Envelope attack/release bounds ---
 {
  Envelope env;
  for(int i=0;i<5;++i)env.step(1.f,.016f); // 80ms of attack
  assert(env.value>.55f&&env.value<.80f);   // fast but not instant
  for(int i=0;i<20;++i)env.step(1.f,.016f);
  assert(env.value>.97f&&env.value<=1.f);
  const float peak=env.value;
  for(int i=0;i<6;++i)env.step(0.f,.016f); // 96ms of release
  assert(env.value>peak*.65f);              // release is much slower
  for(int i=0;i<20;++i)env.step(0.f,.016f); // ~416ms total release
  assert(env.value<peak*.45f&&env.value>peak*.15f);
  for(int i=0;i<200;++i)env.step(0.f,.016f);
  assert(env.value>=0.f&&env.value<.01f);
  // Single huge/NaN-ish steps stay bounded.
  Envelope e2;assert(e2.step(5.f,10.f)<=1.f);assert(e2.step(-3.f,10.f)>=0.f);
 }
 // Enveloped gain: rises toward raw gain, decays slowly after signal drops.
 {
  resetReaction(2);setValue(2,kReactive,1);
  const float raw=reactiveGain(2,0.f,1.f,0.f);
  float gain=reactionStep(2,.016f,0.f,1.f,0.f,0.f,0.f);
  assert(gain<raw&&gain>.72f); // no instant step to full gain
  for(int i=0;i<30;++i)gain=reactionStep(2,.016f,0.f,1.f,0.f,0.f,0.f);
  assert(near(gain,raw,.02f));
  const float held=reactionStep(2,.016f,0.f,0.f,0.f,0.f,0.f);
  assert(held>gain-.05f); // one silent frame barely drops gain
  for(int i=0;i<140;++i)gain=reactionStep(2,.016f,0.f,0.f,0.f,0.f,0.f);
  assert(near(gain,.72f,.03f));
  // Reactive off: gain pinned at 1, envelope decays to silence.
  setValue(2,kReactive,0);
  assert(reactionStep(2,.016f,1.f,1.f,1.f,1.f,1.f)==1.f);
  for(int i=0;i<120;++i)reactionStep(2,.016f,0.f,0.f,0.f,0.f,0.f);
  assert(reactionValue(2)<.01f);
  setValue(2,kReactive,1);resetReaction(2);
 }
 // Beat ring: Sculk/Ember only, needs Reactive + ColorReact>0, cooldown.
 {
  resetReaction(kSculk);setValue(kSculk,kReactive,1);setValue(kSculk,kColorReact,100);
  for(int i=0;i<40;++i)reactionStep(kSculk,.016f,0.f,1.f,0.f,0.f,0.f);
  assert(reactionState()[kSculk].ringAge<kRingLife); // fired on crossing
  const float age=reactionState()[kSculk].ringAge;
  for(int i=0;i<5;++i)reactionStep(kSculk,.016f,0.f,1.f,0.f,0.f,0.f);
  assert(reactionState()[kSculk].ringAge>age); // no refire while bass held
  resetReaction(0);setValue(0,kReactive,1);setValue(0,kColorReact,100);
  for(int i=0;i<40;++i)reactionStep(0,.016f,1.f,1.f,0.f,0.f,0.f);
  assert(reactionState()[0].ringAge>=kRingLife); // Sakura never rings
  resetReaction(2);setValue(2,kReactive,1);setValue(2,kColorReact,0);
  for(int i=0;i<40;++i)reactionStep(2,.016f,0.f,1.f,0.f,0.f,0.f);
  assert(reactionState()[2].ringAge>=kRingLife); // ColorReact 0 disables
  setValue(2,kColorReact,100);resetReaction(kSculk);resetReaction(0);resetReaction(2);
 }

 // --- Colour shift: identity at 0, per-band direction, clamped ---
 {
  const Rgb base=color(2,0); // Ember orange
  const Rgb same=reactColor(2,base,1.f,1.f,1.f,0.f);
  assert(same.r==base.r&&same.g==base.g&&same.b==base.b);
  const Rgb quiet=reactColor(2,base,0.f,0.f,0.f,1.f);
  assert(quiet.r==base.r&&quiet.g==base.g&&quiet.b==base.b);
  const Rgb bassHit=reactColor(2,base,1.f,0.f,0.f,1.f);
  assert(bassHit.g<base.g&&bassHit.r>=base.r); // toward red-hot
  const Rgb trebleHit=reactColor(2,base,0.f,0.f,1.f,1.f);
  assert(trebleHit.g>base.g); // toward yellow
  const Rgb crystal=color(3,0);
  const Rgb glint=reactColor(3,crystal,0.f,0.f,1.f,1.f);
  assert(glint.r>crystal.r&&glint.g>crystal.g); // treble whitens
  const Rgb ocean=color(1,0);
  const Rgb deep=reactColor(1,ocean,1.f,0.f,0.f,1.f);
  assert(deep.r<ocean.r&&deep.b>=ocean.b); // bass deepens blue
  for(int e=0;e<kCount;++e)for(float s:{0.f,.5f,1.f,2.f,9.f}){
   const Rgb c=reactColor(e,color(e,0),1.f,1.f,1.f,s);
   assert(c.r>=0.f&&c.r<=1.f&&c.g>=0.f&&c.g<=1.f&&c.b>=0.f&&c.b<=1.f);
  }
  // Stronger ColorReact shifts further.
  const Rgb mild=reactColor(2,base,1.f,0.f,0.f,.5f);
  const Rgb strong=reactColor(2,base,1.f,0.f,0.f,2.f);
  assert(strong.g<mild.g&&mild.g<base.g);
 }
 return 0;
}
