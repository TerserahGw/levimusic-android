// Beta14 render optimization smoke: caches return Beta13 values bit-for-bit,
// particle/glow/fog quad counts match Beta13 formulas, early culls only skip
// work Beta13 would have rejected, and cache hits behave as documented.
// Optional host-only micro-benchmark: run with --bench (numbers are this
// machine only, never a device claim; timing is printed, not asserted).
#include "../src/NewEnvironments.hpp"
#include "../src/AmbientEnvironment.hpp"
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
using namespace lyra_newenv;
static bool bitsEq(float a,float b){return floatBits(a)==floatBits(b);}
// Beta13 envelope, verbatim.
struct RefEnvelope{
 float value=0.f;
 float step(float target,float dt){
  target=unit(target);
  const float tau=target>value?kAttackTau:kReleaseTau;
  const float k=1.f-std::exp(-std::clamp(dt,0.f,.2f)/tau);
  value+=(target-value)*k;
  return value;
 }
};
int main(int argc,char** argv){
 // --- Counts unchanged vs Beta13 formulas ---
 {
  const int base[4]={22,44,72,96};
  for(int e=0;e<kCount;++e)for(int density:{0,25,70,90,100,130,200}){
   setValue(e,kDensity,density);
   for(int tier=0;tier<4;++tier)
    assert(particleCount(e,tier)==std::clamp(base[tier]*density/100,0,160));
  }
  for(int e=0;e<kCount;++e)setValue(e,kDensity,defaultFor(e,kDensity));
  const int fogSeg[4]={12,16,20,24},fogRing[4]={3,3,4,4},discSeg[4]={5,6,7,8};
  const int fogQuads[4]={36,48,80,96};
  for(int tier=0;tier<4;++tier){
   assert(fogSegments(tier)==fogSeg[tier]&&fogRings(tier)==fogRing[tier]);
   assert(discSegments(tier)==discSeg[tier]);
   // Fog disc: centre fan (seg) + (rings-1) ring strips (seg each).
   assert(fogSegments(tier)*fogRings(tier)==fogQuads[tier]);
   // Glow halo / ground patch / particle disc: one fan = discSegments quads;
   // beat ring (and Ultra echo): fogSegments quads each. Unchanged in Beta14.
   assert(discSegments(tier)>=5&&fogSegments(tier)>=12);
  }
 }
 // --- Envelope: bit-identical to Beta13 over attack/release/clamp/no-op ---
 {
  Envelope env;RefEnvelope ref;
  uint32_t seed=12345;
  for(int i=0;i<4000;++i){
   seed=seed*1664525U+1013904223U;
   const float target=rand01(seed);
   const float dt=(i%97==0)?0.f:(i%89==0)?.5f:.008f+rand01(seed>>8)*.03f;
   assert(bitsEq(env.step(target,dt),ref.step(target,dt)));
  }
  // Silent decay to exactly the Beta13 value, then exact no-op steps.
  for(int i=0;i<300;++i)assert(bitsEq(env.step(0.f,.016f),ref.step(0.f,.016f)));
  const float v=env.value;
  assert(bitsEq(env.step(v,.016f),v));       // target==value
  assert(bitsEq(env.step(1.f,0.f),v));       // dt==0
  assert(bitsEq(env.step(1.f,-1.f),v));      // clamped dt==0
  // Same dt across envelopes: coefficient cache hits after first use.
  const auto before=renderCacheStats();
  Envelope a,b;
  a.step(1.f,.0166f);b.step(1.f,.0166f);     // attack, same dt
  a.step(0.f,.0166f);b.step(0.f,.0166f);     // release, same dt
  const auto after=renderCacheStats();
  assert(after.hits-before.hits>=2);
 }
 // --- Disc/patch/angle caches: bit-identical, hit on repeat ---
 {
  const auto before=renderCacheStats();
  const uint32_t seed=987654321U;
  const auto& pts=discLocalPoints(seed,8);
  const float rot=rand01(seed)*6.2831853f;
  for(int k=0;k<8;++k){
   const auto ref=discPoint(k,8,rot,discVertexRadius(seed,k));
   assert(bitsEq(pts[size_t(k)].x,ref.x)&&bitsEq(pts[size_t(k)].y,ref.y));
  }
  const auto mid=renderCacheStats();
  assert(mid.misses>before.misses);
  const auto& again=discLocalPoints(seed,8);
  assert(&again==&pts);
  assert(renderCacheStats().hits>mid.hits);
  for(uint32_t s:{1u,7u,12345u,800013u,815237u})for(int seg:{5,6,7,8}){
   const auto& p=discLocalPoints(s,seg);
   const float r=rand01(s)*6.2831853f;
   for(int k=0;k<seg;++k){
    const auto ref=discPoint(k,seg,r,discVertexRadius(s,k));
    assert(bitsEq(p[size_t(k)].x,ref.x)&&bitsEq(p[size_t(k)].y,ref.y));
   }
  }
  for(uint32_t s:{3u,217u,370003u}){
   const auto g=patchGeometry(s);
   const float r=patchRotation(s);
   assert(bitsEq(g.cosRot,std::cos(r))&&bitsEq(g.sinRot,std::sin(r)));
   assert(bitsEq(g.scale1,patchScale(s,1))&&bitsEq(g.scale2,patchScale(s,2)));
   const auto g2=patchGeometry(s);
   assert(bitsEq(g2.cosRot,g.cosRot)&&bitsEq(g2.scale2,g.scale2));
  }
  for(float a:{0.f,.37f,1.2f,3.1f,6.283f,-2.5f}){
   const auto sc=angleSinCos(a);
   assert(bitsEq(sc.c,std::cos(a))&&bitsEq(sc.s,std::sin(a)));
   const auto sc2=angleSinCos(a);
   assert(bitsEq(sc2.c,sc.c)&&bitsEq(sc2.s,sc.s));
  }
 }
 // --- Fog caches: unit circle, ring profile, extents bit-identical ---
 {
  for(int seg:{12,16,20,24}){
   const auto& circle=unitCircle(seg);
   for(int k=0;k<=seg;++k){ // includes k==seg, as Beta13 evaluated it
    const float a=6.2831853f*float(k)/float(seg);
    assert(bitsEq(circle[size_t(k)].x,std::cos(a)));
    assert(bitsEq(circle[size_t(k)].y,std::sin(a)));
   }
  }
  const auto before=renderCacheStats();
  (void)unitCircle(24);(void)fogRingProfile(3,false);
  assert(renderCacheStats().hits>before.hits);
  for(int tier=0;tier<4;++tier)for(bool vig:{false,true}){
   const auto& profile=fogRingProfile(tier,vig);
   const int rings=fogRings(tier);
   for(int j=0;j<=rings;++j){
    const float r=float(j)/float(rings);
    const float ref=vig?vignetteProfile(r):fogProfile(r);
    assert(bitsEq(profile[size_t(j)],ref));
    // Alpha the render pass emits: peak*profile, as Beta13's alphaAt.
    assert(bitsEq(.37f*profile[size_t(j)],.37f*ref));
   }
  }
  for(float d:{2.6f,3.5f,4.f,6.5f,8.f})for(float aspect:{.5f,1.f,1.78f,3.f}){
   const auto fog=fogExtent(d,aspect);
   const float halfH=std::clamp(d,.5f,64.f)
    *std::tan(std::clamp(115.f,20.f,170.f)*.008726646f)*kFogMargin;
   assert(bitsEq(fog.halfH,halfH));
   assert(bitsEq(fog.halfW,halfH*std::clamp(aspect,.5f,3.f)));
   const auto view=viewportExtent(d,aspect);
   const float vh=std::clamp(d,.5f,64.f)
    *std::tan(std::clamp(115.f,20.f,170.f)*.008726646f);
   assert(bitsEq(view.halfH,vh)&&bitsEq(view.halfW,vh*std::clamp(aspect,.5f,3.f)));
   // Repeat calls hit the extent cache with identical results.
   assert(bitsEq(fogExtent(d,aspect).halfW,fog.halfW));
  }
 }
 // --- Early culls: sufficient conditions for Beta13 emitting nothing ---
 {
  // softViewExactlyZero <=> softView()==0 on a finite grid.
  for(float z=-3.f;z<=12.f;z+=.37f)
   for(float x=-20.f;x<=20.f;x+=1.31f)
    for(float y=-20.f;y<=20.f;y+=1.73f){
     const bool zero=lyra_ambient::softView(z,x,y)==0.f;
     assert(zero==softViewExactlyZero(z,x,y));
    }
  assert(!softViewExactlyZero(std::nanf(""),0.f,0.f)); // NaN: Beta13 path
  // behindPlane: whenever it fires, every disc rim vertex is behind -.25.
  uint32_t seed=777;
  auto rnd=[&]{seed=seed*1664525U+1013904223U;return rand01(seed);};
  int fired=0;
  for(int trial=0;trial<4000;++trial){
   float fx=rnd()*2.f-1.f,fy=rnd()*2.f-1.f,fz=rnd()*2.f-1.f;
   const float fl=std::sqrt(fx*fx+fy*fy+fz*fz)+1e-6f;fx/=fl;fy/=fl;fz/=fl;
   const float cx=(rnd()*2.f-1.f)*30.f,cy=(rnd()*2.f-1.f)*10.f,cz=(rnd()*2.f-1.f)*30.f;
   const float ux=(rnd()*2.f-1.f)*4.f,uy=(rnd()*2.f-1.f)*4.f,uz=(rnd()*2.f-1.f)*4.f;
   const float wx=(rnd()*2.f-1.f)*4.f,wy=(rnd()*2.f-1.f)*4.f,wz=(rnd()*2.f-1.f)*4.f;
   const float centerDepth=cx*fx+cy*fy+cz*fz;
   const float du=ux*fx+uy*fy+uz*fz,dw=wx*fx+wy*fy+wz*fz;
   if(!behindPlane(centerDepth,1.18f*(std::abs(du)+std::abs(dw))))continue;
   ++fired;
   const auto& pts=discLocalPoints(uint32_t(trial*97+13),8);
   for(int k=0;k<8;++k){
    const float vx=cx+ux*pts[size_t(k)].x+wx*pts[size_t(k)].y;
    const float vy=cy+uy*pts[size_t(k)].x+wy*pts[size_t(k)].y;
    const float vz=cz+uz*pts[size_t(k)].x+wz*pts[size_t(k)].y;
    assert(vx*fx+vy*fy+vz*fz<-.25f);
   }
  }
  assert(fired>200); // predicate actually triggers on behind geometry
  assert(!behindPlane(0.f,0.f)&&behindPlane(-1.f,.5f));
  // Alpha bound: firing implies every emission alpha <= .008 threshold.
  assert(bitsEq(maxAlphaMultiplier(0,1.f),1.25f));
  assert(bitsEq(maxAlphaMultiplier(3,2.5f),2.5f));
  assert(bitsEq(maxAlphaMultiplier(3,.25f),.9f));
  assert(bitsEq(maxAlphaMultiplier(5,2.5f),.55f));
  assert(bitsEq(maxAlphaMultiplier(8,1.f),1.2f));
  for(int e=0;e<kCount;++e)for(float bound=0.f;bound<.05f;bound+=.0007f){
   if(!alphaBelowEmitThreshold(bound,maxAlphaMultiplier(e,2.5f)))continue;
   for(float protect:{0.f,.23f,.5f,1.f})
    assert(bound*protect*maxAlphaMultiplier(e,2.5f)<=.008f);
  }
  assert(!alphaBelowEmitThreshold(-1.f,1.f));
  assert(!alphaBelowEmitThreshold(std::nanf(""),1.f));
  assert(alphaBelowEmitThreshold(0.f,2.5f));
 }
 // --- Diagnostics mirrors ---
 {
  diagQuadsPerFrame=123;diagCacheHitsPerFrame=45;
  diagCacheMissesPerFrame=6;diagCulledPerFrame=7;
  assert(diagQuadsPerFrame.load()==123&&diagCacheHitsPerFrame.load()==45);
  assert(diagCacheMissesPerFrame.load()==6&&diagCulledPerFrame.load()==7);
 }
 if(argc>1&&std::string(argv[1])=="--bench"){
  using Clock=std::chrono::steady_clock;
  auto ns=[&](Clock::time_point a,Clock::time_point b,int frames){
   return double(std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count())/frames;
  };
  // A: one environment frame of disc rims, 96 particles x 8 rim points.
  constexpr int kFrames=20000,kParticles=96;
  float sumRef=0.f,sumCache=0.f;
  auto t0=Clock::now();
  for(int f=0;f<kFrames;++f)for(int i=0;i<kParticles;++i){
   const uint32_t s=uint32_t(i*97+13);
   const float r=rand01(s)*6.2831853f;
   for(int k=0;k<8;++k){
    const auto pt=discPoint(k,8,r,discVertexRadius(s,k));
    sumRef+=pt.x+pt.y;
   }
  }
  auto t1=Clock::now();
  for(int f=0;f<kFrames;++f)for(int i=0;i<kParticles;++i){
   const auto& pts=discLocalPoints(uint32_t(i*97+13),8);
   for(int k=0;k<8;++k)sumCache+=pts[size_t(k)].x+pts[size_t(k)].y;
  }
  auto t2=Clock::now();
  assert(bitsEq(sumRef,sumCache));
  std::printf("[host-only bench] disc rims 96 particles: Beta13 %.0f ns/frame, "
              "Beta14 cached %.0f ns/frame\n",ns(t0,t1,kFrames),ns(t1,t2,kFrames));
  // B: one tier-3 fog disc: Beta13 point()/alphaAt() per quad corner vs
  // shared grid + cached profile (same quads, same values).
  const float peak=.2f,halfW=20.f,halfH=7.f;
  float fogRef=0.f,fogCache=0.f;
  t0=Clock::now();
  for(int f=0;f<kFrames;++f){
   const int seg=24,rings=4;
   auto point=[&](int k,float r){
    const float a=6.2831853f*float(k)/float(seg);
    return halfW*r*std::cos(a)+halfH*r*std::sin(a);
   };
   auto alphaAt=[&](float r){return peak*fogProfile(r);};
   for(int k=0;k<seg;++k){
    const float r1=1.f/float(rings);
    fogRef+=point(k,r1)+point(k+1,r1)+alphaAt(r1)+alphaAt(0.f);
   }
   for(int j=1;j<rings;++j){
    const float r0=float(j)/float(rings),r1=float(j+1)/float(rings);
    for(int k=0;k<seg;++k)
     fogRef+=point(k,r0)+point(k+1,r0)+point(k+1,r1)+point(k,r1)
      +alphaAt(r0)+alphaAt(r1);
   }
  }
  t1=Clock::now();
  for(int f=0;f<kFrames;++f){
   const int seg=24,rings=4;
   const auto& circle=unitCircle(seg);
   const auto& profile=fogRingProfile(3,false);
   float grid[4][25];
   for(int j=1;j<=rings;++j){
    const float r=float(j)/float(rings);
    for(int k=0;k<=seg;++k)
     grid[j-1][k]=halfW*r*circle[size_t(k)].x+halfH*r*circle[size_t(k)].y;
   }
   for(int k=0;k<seg;++k)
    fogCache+=grid[0][k]+grid[0][k+1]+peak*profile[1]+peak*profile[0];
   for(int j=1;j<rings;++j)
    for(int k=0;k<seg;++k)
     fogCache+=grid[j-1][k]+grid[j-1][k+1]+grid[j][k+1]+grid[j][k]
      +peak*profile[size_t(j)]+peak*profile[size_t(j+1)];
  }
  t2=Clock::now();
  std::printf("[host-only bench] fog disc tier3 geometry+alpha: Beta13 %.0f ns/disc, "
              "Beta14 shared %.0f ns/disc (checksum delta %.6f)\n",
              ns(t0,t1,kFrames),ns(t1,t2,kFrames),double(fogRef-fogCache));
  // C: envelope steps, 9 environments x 4 bands, one dt per frame.
  constexpr int kEnvFrames=200000;
  float envRef=0.f,envCache=0.f;
  t0=Clock::now();
  {
   RefEnvelope envs[36];
   for(int f=0;f<kEnvFrames;++f){
    const float target=(f/100)%2?0.f:1.f;
    for(auto& e:envs)envRef+=e.step(target,.0166f);
   }
  }
  t1=Clock::now();
  {
   Envelope envs[36];
   for(int f=0;f<kEnvFrames;++f){
    const float target=(f/100)%2?0.f:1.f;
    for(auto& e:envs)envCache+=e.step(target,.0166f);
   }
  }
  t2=Clock::now();
  assert(bitsEq(envRef,envCache));
  std::printf("[host-only bench] envelopes 36/frame: Beta13 %.0f ns/frame, "
              "Beta14 cached %.0f ns/frame\n",
              ns(t0,t1,kEnvFrames),ns(t1,t2,kEnvFrames));
 }
 return 0;
}
