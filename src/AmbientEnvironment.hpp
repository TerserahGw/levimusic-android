#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "LyricsMotionTracking.hpp"
namespace lyra_ambient {
struct Budget{int count;float radius,height;int segments;};
inline Budget budget(int quality,int pressure,float frameMs){
 constexpr std::array<Budget,4> tiers{{{48,16.f,6.f,24},{160,32.f,12.f,40},{400,50.f,20.f,64},{560,50.f,20.f,96}}};
 // Global pressure already incorporates sustained render load. Combine the
 // local signal by maximum rather than counting the same slow frame twice.
 const int penalty=std::max(std::clamp(pressure,0,2),frameMs>42.f?1:0);
 return tiers[std::max(0,std::clamp(quality,0,3)-penalty)];
}
inline float rand01(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return float(x&0xffffffU)/16777216.f;}
inline float fade(float x){x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);}
inline float auroraRadius(float field,int layer){return 3.f*field*(.57f+.09f*float(layer));}
inline float curtainEnvelope(float angle,int layer){return fade((std::cos(angle+float(layer)*2.0943951f)+.78f)/.55f);}
inline float curtainOpacity(float v){return fade(v/.22f)*fade((1.f-v)/.62f);}
// Limit spatial harmonics to the mesh resolution so low tiers do not shimmer.
inline float curtainRipple(float angle,float time,int layer,int segments){
 const int n=segments>=48?11:segments>=24?5:2;
 const float fine=segments>=48?.10f*std::sin(angle*19.f+time*.43f):0.f;
 return std::clamp(.78f+.18f*std::sin(angle*float(n)-time*.8f+layer)+fine,0.f,1.f);
}
// A dead band avoids repeatedly dropping/restoring detail near the FPS threshold.
inline int framePenalty(int previous,float frameMs,int quality){
 const float enter=quality>=3?35.f:42.f,leave=quality>=3?27.f:33.f;
 if(!std::isfinite(frameMs))return previous;
 return frameMs>enter?1:frameMs<leave?0:std::clamp(previous,0,1);
}
// Budget complete strips for both anchors, not partially drawn rings. Keep all
// three curtains even on Low; pressure reduces tessellation instead of radius.
struct CurtainPlan{int segments,bands;bool glow;size_t cap,reserve;};
inline CurtainPlan curtainPlan(int tier,bool crossfade,bool glow){
 constexpr std::array<int,4> seg{10,24,48,64},bands{2,2,3,5};
 constexpr std::array<size_t,4> caps{300,900,1600,3600};
 tier=std::clamp(tier,0,3);const bool g=tier==3&&glow;
 return {seg[tier],bands[tier],g,caps[tier],size_t(3*seg[tier]*(bands[tier]+int(g))*(crossfade?2:1))};
}
// Require sustained overload before degrading; recovery is handled separately.
struct FramePressure {
 int penalty=0;float dwell=0;
 int update(float ms,int quality,float dt,bool enabled){
  if(!enabled){penalty=0;dwell=0;return 0;}
  const int wanted=framePenalty(penalty,ms,quality);
  if(wanted==penalty){dwell=0;return penalty;}
  dwell+=std::clamp(dt,0.f,.2f);
  // Severe stalls degrade promptly, normal pressure still requires sustained evidence.
  const float threshold=wanted?(ms>=65.f?.15f:.35f):2.0f;
  if(dwell>=threshold){penalty=wanted;dwell=0;}
  return penalty;
 }
};
inline float response(float dt,float s){return 1.f-std::exp(-std::clamp(dt,0.f,.2f)/std::max(s,.01f));}
// Compare displacement against elapsed *pose* time, not render time.
// A delayed tick at high speed is not necessarily a teleport.
template<class V> inline bool poseJump(V delta,int64_t elapsed,float speedLimit=150.f){
 if(elapsed<=0)return false;
 return lm_lyrics_motion::length(delta)>std::max(8.f,float(elapsed)*.001f*speedLimit);
}
// A motion estimator may rebase on a short high-speed pose jump without
// destroying the entire visual field. Recycle only after a larger discontinuity.
template<class V> inline bool visualDiscontinuity(V delta,int64_t elapsed){
 if(elapsed<=0)return false;
 return lm_lyrics_motion::length(delta)>std::max(24.f,float(elapsed)*.001f*240.f);
}
inline float sampleGain(int64_t age){return std::clamp(1.f-float(std::max<int64_t>(0,age-150))/150.f,0.f,1.f);}
template<class V> struct SpatialMotion{
 V center{},velocity{},sample{},target{};int64_t stamp=0;bool ready=false;
 lm_lyrics_motion::RenderPosition<V> render;
 void update(V p,int64_t sampleAt,int64_t now,float dt,bool reset){
  if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return;
  if(reset||!ready){center=sample=p;velocity=target={};stamp=sampleAt;ready=true;render={};render.update(p,velocity,0.f,true);return;}
  if(sampleAt>stamp){
   const float elapsed=float(sampleAt-stamp)*.001f;
   const V delta=p-sample;
   if(poseJump(delta,sampleAt-stamp)){center=sample=p;velocity=target={};stamp=sampleAt;render.update(p,velocity,0.f,true);return;}
   target=elapsed>.35f?V{}:delta*(1.f/std::max(elapsed,.01f));sample=p;stamp=sampleAt;
  }
  // Do not multiply the stored target repeatedly: stale decay must be
  // independent of render cadence (30 vs 60 vs 120 FPS).
  const V desired=lm_lyrics_motion::limit(target,150.f)*sampleGain(now-stamp);
  velocity.x+=(desired.x-velocity.x)*response(dt,.12f);velocity.z+=(desired.z-velocity.z)*response(dt,.12f);velocity.y+=(desired.y-velocity.y)*response(dt,.20f);
  const V predicted=sample+velocity*std::clamp(float(now-stamp)*.001f,0.f,.075f);
  center=render.update(predicted,velocity,dt*1000.f,false,.85f);
 }
};
inline float approach(float v,float target,float dt,float duration){const float step=std::clamp(dt,0.f,.2f)/std::max(duration,.01f);return v+std::clamp(target-v,-step,step);}
// Ease new particle capacity without ever exceeding a pressure/quality cap.
inline float recoverCount(float current,int cap,float dt,bool smooth){if(!smooth||current>float(cap))return float(cap);return std::min(float(cap),current+std::clamp(dt,0.f,.2f)*std::max(24.f,float(cap)/.85f));}
inline float verticalFade(float delta,float height){return fade((height-std::abs(delta))/std::max(.5f,height*.22f));}
inline float nearDetail(float distance,float depth){return fade((14.f-distance)/5.f)*fade((21.f-depth)/6.f);}
struct GroundGate{
 bool hidden=false;float pending=0,alpha=1,air=0;
 float update(bool water,bool glide,bool grounded,bool known,float vy,float speed,bool hideWater,bool hideGlide,bool hideFly,bool aura,float dt){
  dt=std::clamp(dt,0.f,.2f);if(grounded||water||glide)air=0;else if((known&&!grounded)||(!known&&(std::abs(vy)>2.2f||speed>11.f)))air+=dt;else air=std::max(0.f,air-dt*2.f);
  const bool flight=!glide&&air>1.15f;const bool want=(hideWater&&water)||(hideGlide&&glide)||(hideFly&&flight);
  if(want!=hidden){pending+=dt;if(pending>=(want?.20f:.30f)){hidden=want;pending=0;}}else pending=0;
  const float target=hidden?0.f:((glide||flight)&&aura?.65f:1.f);
  alpha=approach(alpha,target,dt,target<alpha?.60f:.80f);return fade(alpha);
 }
};
// Anchor the sky in world Y at first activation. Only horizontal travel is
// followed. World/actor/session discontinuities reset the containing Field.
template<class V> struct AuroraFollow{
 V center{};bool ready=false;
 V update(V target,float dt,float speed=0.f){
  if(!ready){center=target;ready=true;return center;}
  const V d=target-center;
  const float travel=fade((std::max(0.f,speed)-10.f)/28.f);
  const float tau=.24f-.12f*travel;
  const float k=response(dt,tau);
  center.x+=d.x*k;center.z+=d.z*k;
  return center;
 }
};
template<class V> struct RibbonAnchor{
 V current{},previous{};float blend=1;bool ready=false;
 void update(V p,float radius,float dt,float speed=0.f){
  if(!ready){current=previous=p;ready=true;return;}
  blend=approach(blend,1.f,dt,.65f);
  // At high travel speed, move both existing anchors together. This avoids
  // repeatedly duplicating the curtain mesh just to crossfade its position.
  // Vertical placement retains its existing independent anchor policy.
  const float travel=fade((speed-10.f)/22.f);
  const V error=p-current;
  const V shift=lm_lyrics_motion::limit(V{error.x,0.f,error.z}*response(dt,.22f),std::max(0.f,speed)*std::clamp(dt,0.f,.2f))*travel;
  current=current+shift;previous=previous+shift;
  const V d=p-current;
  if(blend>=1.f&&(std::hypot(d.x,d.z)>radius*.28f||std::abs(d.y)>std::max(2.f,radius*.12f))){previous=current;current=p;blend=0;}
 }
};
inline float softView(float z,float x,float y){return fade((z+.8f)/2.f)*fade((std::max(z,1.f)*2.8f-std::abs(x))/3.f)*fade((std::max(z,1.f)*2.1f-std::abs(y))/3.f);}
inline float lyricClearance(float d,float r,float alpha=1.f){return 1.f-.77f*std::clamp(alpha,0.f,1.f)*(1.f-fade((d-r*.55f)/std::max(.035f,r)));}
// 1.9.9 Beta2: Special Environment lyric protection, deliberately stronger
// than lyricClearance(): wider protected radius and a hard alpha floor of
// ~0.18 inside the lyric area so a luxury scene can never wash out text.
inline float specialLyricClearance(float d,float r,float alpha=1.f){
 const float a=std::clamp(alpha,0.f,1.f);
 const float inside=1.f-fade((d-r*.72f)/std::max(.04f,r*1.35f));
 return std::clamp(1.f-.82f*a*inside,.18f,1.f);
}
// Screen-centre dimming for special scenes (x/y are view-space ratios):
// geometry crossing the clean centre is pulled toward the same floor.
inline float specialCenterDim(float x,float y){
 const float d=std::sqrt(x*x+y*y);
 return .22f+.78f*fade((d-.16f)/.42f);
}
// Geometry closer to the camera than the lyric plane fades out when it
// overlaps the lyric screen area (overlap 0..1 from the cue test).
inline float specialNearPlaneFade(float depth,float lyricDistance,float overlap){
 if(overlap<=0.f||lyricDistance<=0.f)return 1.f;
 const float near=fade((depth-lyricDistance*.55f)/std::max(.3f,lyricDistance*.45f));
 return std::clamp(1.f-overlap*(1.f-near)*.85f,.15f,1.f);
}
// 1.9.10 Beta10 seamless (ordinary scenes ONLY): the three legacy
// curves above stay byte-exact for Incursion, whose rendered alpha
// must not change. Ordinary worlds get a deeper lyric-protection
// floor (~0.07 instead of 0.15-0.22) so geometry crossing the lyric
// area / screen centre / near plane is a faint wash, never a veil
// over text, plus a lower HUD/hotbar zone dim. Callers must select
// these only for non-Incursion scenes (see parent snippet).
inline float specialLyricClearanceOrdinary(float d,float r,float alpha=1.f){
 const float a=std::clamp(alpha,0.f,1.f);
 const float inside=1.f-fade((d-r*.72f)/std::max(.04f,r*1.35f));
 return std::clamp(1.f-.93f*a*inside,.07f,1.f);
}
inline float specialCenterDimOrdinary(float x,float y){
 const float d=std::sqrt(x*x+y*y);
 return .07f+.93f*fade((d-.16f)/.42f);
}
inline float specialNearPlaneFadeOrdinary(float depth,float lyricDistance,float overlap){
 if(overlap<=0.f||lyricDistance<=0.f)return 1.f;
 const float near=fade((depth-lyricDistance*.55f)/std::max(.3f,lyricDistance*.45f));
 return std::clamp(1.f-overlap*(1.f-near)*.94f,.06f,1.f);
}
// Lower HUD/hotbar zone dim (ordinary only): y is the view-space
// ratio (up positive, as in specialCenterDim). The hotbar band at
// the bottom of the screen (y <= ~-0.55) is pulled to 0.35x, easing
// back to 1x by y=-0.24, so ground wash / near elements never fight
// the hotbar. Centre and upper screen are exactly 1.
inline float specialHudZoneDim(float y){
 return .35f+.65f*fade((y+.55f)/.31f);
}
inline float visibility(float current,bool playing,float dt){return std::clamp(current+(playing?1.f:-1.f)*std::clamp(dt,0.f,.2f)/(playing?.55f:.75f),0.f,1.f);}
// Bounded neighborhood for a stopped HUD/world cue; no full-song retention.
inline std::array<size_t,2> fadeCueWindow(size_t count,size_t next){next=std::min(count,next);return {next>4?next-4:0,std::min(count,next+2)};}
using Palette=std::array<std::array<float,3>,3>;
struct PaletteTransition{Palette current{},from{},target{};float elapsed=0;bool known=false;
 void update(const Palette& next,float dt,float seconds){if(!known){current=from=target=next;known=true;return;}if(next!=target){from=current;target=next;elapsed=0;}elapsed+=std::clamp(dt,0.f,.2f);const float u=fade(elapsed/std::clamp(seconds,1.f,10.f));for(size_t i=0;i<3;++i)for(size_t j=0;j<3;++j)current[i][j]=from[i][j]+(target[i][j]-from[i][j])*u;}
};
inline float beatEnvelope(float previous,float onset,float dt){return std::max(std::clamp(onset,0.f,1.f),previous*std::exp(-std::clamp(dt,0.f,.2f)/.23f));}
struct Particle{float x=0,y=0,z=0,age=0,life=0,phase=0;uint32_t serial=0;};
inline void spawn(Particle& p,uint32_t seed,float x,float y,float z,const Budget& b){
 ++p.serial;seed^=p.serial*2654435761U;
 const float a=6.2831853f*rand01(seed),r=b.radius*std::sqrt(rand01(seed+1));
 p={x+r*std::cos(a),y+(rand01(seed+2)*2.f-1.f)*b.height,z+r*std::sin(a),0.f,4.f+8.f*rand01(seed+3),6.2831853f*rand01(seed+4),p.serial};
}
inline float opacity(const Particle& p,float d,float r,float entry=.65f){return fade(p.age/std::max(.12f,entry))*fade((p.life-p.age)/1.f)*fade((r-d)/std::max(1.f,r*.22f));}
inline int mixedStyle(unsigned mask,unsigned i){constexpr std::array<int,5> ids{1,2,3,4,6};unsigned n=0;for(unsigned b=0;b<ids.size();++b)if(mask&(1U<<b))++n;if(!n)return 0;i%=n;for(unsigned b=0;b<ids.size();++b)if((mask&(1U<<b))&&i--==0)return ids[b];return 0;}
inline float band(const std::array<float,12>& bands,float f){const float x=std::clamp(f,0.f,1.f)*11.f;const auto a=static_cast<unsigned>(x);return std::clamp(bands[a]+(bands[std::min(a+1,11U)]-bands[a])*(x-a),0.f,1.f);}
inline int adaptiveTier(int current,int desired,float& recovery,float dt){if(desired<current){recovery=0;return desired;}if(desired==current){recovery=0;return current;}recovery+=std::clamp(dt,0.f,.2f);if(recovery>=2.f){recovery=0;return current+1;}return current;}
// Bias newly recycled points ahead of travel without exceeding the configured field.
inline void leadSpawn(Particle& p,float x,float z,float vx,float vz,float radius){
 const float speed=std::hypot(vx,vz);
 if(speed<.01f)return;
 const float lead=std::min(radius*.45f,speed*.20f);
 float dx=p.x-x+vx/speed*lead,dz=p.z-z+vz/speed*lead;
 const float d=std::hypot(dx,dz),limit=radius*.96f;
 if(d>limit){dx*=limit/d;dz*=limit/d;}
 p.x=x+dx;p.z=z+dz;
}
inline int coverStyle(float r,float g,float b,float energy){
 const float hi=std::max({r,g,b}),lo=std::min({r,g,b});
 if(energy>.68f)return 5;
 if(energy<.20f)return 3;
 if(hi-lo<.08f)return 6;
 if(r>g*1.13f&&r>b*.90f)return 2;
 if(b>r*1.16f)return 1;
 if(g>r*1.10f||b>g*1.08f)return 4;
 return 7;
}
inline int style(int selected,float energy){return selected==0?(energy>.65f?5:energy<.25f?3:7):std::clamp(selected,1,10);}
}
