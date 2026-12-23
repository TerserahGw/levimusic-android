#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <charconv>
#include <string>
#include <string_view>
namespace lyra_sky {
using Color=std::array<float,3>;
using Palette=std::array<Color,3>;
inline constexpr float tau=6.28318530718f;
inline constexpr Palette fallback{{{.28f,.54f,1.f},{.10f,.92f,.65f},{.72f,.26f,1.f}}};
struct HSV{float h,s,v;};
inline float unit(float n){return std::isfinite(n)?std::clamp(n,0.f,1.f):0.f;}
inline float wrap(float h){return h-std::floor(h);}
inline HSV hsv(Color c){
 for(auto& x:c)x=unit(x);
 const float hi=std::max({c[0],c[1],c[2]}),lo=std::min({c[0],c[1],c[2]}),d=hi-lo;
 float h=0;
 if(d>.0001f){if(hi==c[0])h=(c[1]-c[2])/d;else if(hi==c[1])h=2+(c[2]-c[0])/d;else h=4+(c[0]-c[1])/d;}
 return {wrap(h/6),hi>0?d/hi:0,hi};
}
inline Color rgb(HSV x){
 const float h=wrap(x.h)*6,s=unit(x.s),v=unit(x.v),c=v*s,z=c*(1-std::abs(std::fmod(h,2.f)-1)),m=v-c;
 const std::array<Color,6> p{{{c,z,0},{z,c,0},{0,c,z},{0,z,c},{z,0,c},{c,0,z}}};
 auto r=p[std::min(5,int(h))];for(auto& q:r)q+=m;return r;
}
inline float hueDelta(float a,float b){return wrap(b-a+.5f)-.5f;}
inline Color blend(Color a,Color b,float t){
 auto x=hsv(a),y=hsv(b);t=unit(t);
 if(x.s<.03f)x.h=y.h;
 if(y.s<.03f)y.h=x.h;
 return rgb({x.h+hueDelta(x.h,y.h)*t,x.s+(y.s-x.s)*t,x.v+(y.v-x.v)*t});
}
inline Palette grade(const Palette& in,int mode,float vibrancy,float saturation,float brightness){
 Palette out{};std::array<HSV,3> h{};int anchor=0;
 for(int i=0;i<3;++i){h[i]=hsv(in[i]);if(h[i].s*h[i].v>h[anchor].s*h[anchor].v)anchor=i;}
 const bool neutral=h[anchor].s<.15f||h[anchor].v<.08f;
 for(int i=0;i<3;++i){
  auto x=h[i];if(mode==2||neutral)x=hsv(fallback[i]);
  else if(mode==0){
   if(x.s<.18f||x.v<.09f){x=h[anchor];x.h=wrap(x.h+(i-1)*.095f);}
   if(i&&std::abs(hueDelta(h[0].h,x.h))<.045f)x.h=wrap(x.h+(i==1?.075f:-.105f));
   x.s=std::max(x.s,.63f);x.v=std::max(x.v,.72f);
  }else{x.v=std::max(x.v,.48f);}
  // Vibrancy boosts muted colors more than already saturated ones; preserve a colored highlight.
  x.s=unit((x.s+(vibrancy-1.f)*.55f*(1.f-x.s))*saturation);x.v=unit(x.v*brightness);
  out[i]=rgb(x);
 }
 return out;
}
inline Palette effectPalette(const Palette& base,int mode){
 if(mode==0)return base;
 if(mode==1)return fallback;
 constexpr std::array<float,6> hues{0.f,.11f,.33f,.50f,.63f,.78f};
 auto p=base;const float h=hues[size_t(std::clamp(mode,2,7)-2)];
 for(size_t i=0;i<p.size();++i)p[i]=rgb({wrap(h+float(i)*.045f),.72f,.75f+.10f*float(i)});
 return p;
}
// Preserve the cover's chromatic identity. Each effect gets a modest
// analogous accent, with brightness bounded by the user's graded palette.
inline Palette harmonicPalette(const Palette& base,unsigned effect,float amount,float anticipation){
 amount=unit(amount);anticipation=unit(anticipation);
 if(amount<=.0001f)return base;
 constexpr std::array<float,8> offsets{.045f,-.065f,.035f,-.025f,.055f,-.04f,.025f,-.015f};
 const float offset=offsets[std::min<size_t>(effect,offsets.size()-1)];
 Palette out=base;
 for(size_t i=0;i<out.size();++i){
  auto x=hsv(base[i]);
  if(x.s<.03f||x.v<.01f)continue;
  const float drift=offset*(i==1?-0.65f:1.f)*amount;
  x.h=wrap(x.h+drift);
  x.s=unit(x.s+(1.f-x.s)*amount*(.12f+.08f*anticipation));
  x.v=std::min(x.v*(1.f-.08f*amount*(i==0?1.f:0.f)),1.f);
  out[i]=rgb(x);
 }
 return out;
}
inline void smoothEffectPalette(Palette& current,const Palette& target,float dt,bool reset){
 if(reset){current=target;return;}if(current==target)return;
 const float k=1.f-std::exp(-std::clamp(dt,0.f,.2f)/.24f);
 for(size_t i=0;i<current.size();++i)current[i]=blend(current[i],target[i],k);
}
inline float ease(float t){t=unit(t);return t*t*(3-2*t);}
struct Transition{
 Palette current{},from{},target{};float elapsed=0;bool ready=false;
 void update(const Palette& next,float dt,float seconds){
  if(!ready){current=from=target=next;ready=true;return;}
  if(next!=target){from=current;target=next;elapsed=0;}
  elapsed+=std::clamp(dt,0.f,.2f);const float x=ease(elapsed/std::clamp(seconds,.2f,10.f));
  for(int i=0;i<3;++i)current[i]=x>=1?target[i]:x<=0?from[i]:blend(from[i],target[i],x);
 }
};
inline float skyVisibility(int kind){return kind==2?.42f:kind==3||kind==4||kind==5?0.f:1.f;}
// Hold a confirmed environment briefly through incomplete scans, then
// return to a conservative neutral opacity. Never keep state across a world reset.
struct AtmosphereDirector {
 float gain=1.f,target=1.f,pending=1.f,dwell=0.f,unknown=0.f;
 bool ready=false;
 float update(int kind,bool water,bool enabled,float dt){
  dt=std::isfinite(dt)?std::clamp(dt,0.f,.2f):0.f;
  if(!enabled){target=pending=1.f;dwell=unknown=0.f;ready=false;}
  else if(water||kind==5){target=pending=0.f;dwell=unknown=0.f;ready=true;}
  else if(kind==0){
   unknown+=dt;dwell=0.f;pending=target;
   if(unknown>=1.25f||!ready){target=pending=.65f;}
  }else{
   unknown=0.f;const float next=skyVisibility(kind);
   if(!ready){target=pending=next;ready=true;dwell=0.f;}
   else if(next==target){pending=target;dwell=0.f;}
   else {if(next!=pending){pending=next;dwell=0.f;}dwell+=dt;
    if(dwell>=(next<target?.25f:.65f)){target=pending;dwell=0.f;}}
  }
  const float step=dt/(target<gain?.65f:1.35f);
  gain+=std::clamp(target-gain,-step,step);
  return unit(gain);
 }
};
// Only use fresh, local ground evidence; offset is retained on the legacy
// feet-relative path, while adaptive placement sits just above the solid surface.
struct GroundFollow {
 float y=0.f,blend=0.f;bool ready=false;
 float update(float fallback,float surface,bool known,float dt){
  dt=std::isfinite(dt)?std::clamp(dt,0.f,.2f):0.f;
  if(!ready){y=fallback;ready=true;}
  const bool valid=known&&std::isfinite(surface)&&std::abs(surface-fallback)<8.f;
  const float target=valid?1.f:0.f;
  const float step=dt/(valid?.35f:.25f);
  blend+=std::clamp(target-blend,-step,step);
  const float wanted=valid?fallback+(surface-fallback)*blend:fallback;
  y+=(wanted-y)*(1.f-std::exp(-dt/.12f));
  return y;
 }
};
inline float curtainHeight(float radius,int layer,float heightScale){return radius*(.32f+.11f*layer)*heightScale;}
inline float curtainAltitude(float radius,int layer,float heightScale){return radius*(.44f+.13f*layer)*heightScale;}
inline float curtainFold(float a,float t,int layer,int segments){
 return  .09f*std::sin(3*a+.23f*t+layer)+(segments>=24?.038f*std::sin(7*a-.16f*t+layer*.8f):0.f)+(segments>=48?.017f*std::sin(13*a+.11f*t):0.f);
}
inline float curtainLift(float a,float t,int layer,int segments){
 return .055f*std::sin(a*2+t*.21f+layer)+(segments>=24?.018f*std::sin(a*6-t*.17f):0.f);
}
inline Color shade(const Palette& p,int layer,float v){
 const auto color=blend(p[layer%3],p[(layer+1)%3],ease(v)*.86f);
 auto h=hsv(color);h.v=unit(h.v*(.84f+.16f*std::sin(v*3.14159265f)));return rgb(h);
}
inline Color particle(const Palette& p,int style,unsigned i){
 auto x=hsv(p[(i+unsigned(style))%3]);x.h=wrap(x.h+(style==2?.035f:style==3?-.025f:0.f));x.v=unit(x.v*(.87f+.13f*float(i%7)/6.f));return rgb(x);
}
inline unsigned enabledCount(unsigned mask){unsigned n=0;for(unsigned i=0;i<5;++i)n+=(mask>>i)&1U;return n;}
inline unsigned skyWeight(unsigned mask){constexpr unsigned weights[]{3,1,2,1,1};unsigned sum=0;for(unsigned i=0;i<5;++i)if(mask&(1U<<i))sum+=weights[i];return sum;}
inline size_t weightedQuota(size_t reserve,unsigned mask,unsigned effect){
 if(effect>=5||!(mask&(1U<<effect)))return 0;
 const unsigned total=skyWeight(mask),before=skyWeight(mask&((1U<<effect)-1U)),weight=skyWeight(1U<<effect);
 return reserve*(before+weight)/total-reserve*before/total;
}
inline size_t celestialReserve(int tier,unsigned mask,size_t available){
 constexpr std::array<size_t,4> max{60,160,320,540};
 return std::min(available,std::min(max[std::clamp(tier,0,3)],size_t(skyWeight(mask))*108));
}
// Distances and object size are independent of quality and each other.
struct Placement {float altitude=0,radius=1,size=1;};
inline Placement placement(int height,int radius,int size){return {float(std::clamp(height,-20,160)),float(std::clamp(radius,8,220)),std::clamp(size,25,400)*.01f};}
inline Placement smoothPlacement(Placement previous,Placement target,float dt,bool reset){
 if(reset)return target;
 const float k=1.f-std::exp(-std::clamp(dt,0.f,.2f)/.48f);
 return {previous.altitude+(target.altitude-previous.altitude)*k,previous.radius+(target.radius-previous.radius)*k,previous.size+(target.size-previous.size)*k};
}
inline float auroraBase(float altitude,int layer){return altitude+float(layer)*6.f;}
inline float nebulaDensity(float radial,float depth){return ease(1.f-radial)*(.48f+.52f*ease(1.f-std::abs(depth)));}
inline int nebulaLayers(size_t remaining,int wedges,int visible,int wanted){
 if(visible<=0||wedges<=0)return 0;
 const size_t reserve=size_t(visible-1)*size_t(wedges);
 if(remaining<size_t(wedges))return 0;
 if(remaining<=reserve)return 1;
 return std::clamp(int((remaining-reserve)/size_t(wedges)),1,std::max(1,wanted));
}
struct NebulaPlan{int clouds=0,layers=0,wedges=0,rings=1;size_t cost=0;};
inline NebulaPlan nebulaPlan(size_t quota,int visible,int desiredLayers,int wedges,bool detailed){
 if(visible<=0||wedges<=0||desiredLayers<=0)return {};
 const int clouds=std::min(visible,int(quota/size_t(wedges)));
 if(!clouds)return {};
 const size_t row=size_t(clouds)*size_t(wedges);
 const int layers=std::min(desiredLayers,int(quota/row));
 const int rings=detailed&&layers>=2&&quota>=row*size_t(layers)*2?2:1;
 return {clouds,layers,wedges,rings,row*size_t(layers)*size_t(rings)};
}
inline float nebulaRim(float angle,float seed,float depth,float clock,float amount){
 return 1.f+.13f*std::sin(angle*3.f+seed+depth)+.05f*std::sin(angle*5.f-seed+depth*2.f)
     +.045f*unit(amount)*std::sin(angle*2.f+clock*.17f+depth);
}
// Beta9: per-cloud, per-depth accent mix so nebula slices vary in hue
// through the volume instead of one flat two-color ramp. Bounded and
// seed-stable; 0 at the far shell keeps the original silhouette color.
inline float nebulaColorMix(float depth,float seed){
 const float core=ease(1.f-std::abs(std::clamp(depth,-1.f,1.f)));
 return core*(.14f+.20f*(.5f+.5f*std::sin(seed*2.7f+depth*1.9f)));
}
// Core slices glow slightly more, outer shells slightly less; the mean
// stays ~1 so overall brightness/look is preserved.
inline float nebulaDepthGain(float depth){
 return .90f+.20f*ease(1.f-std::abs(std::clamp(depth,-1.f,1.f)));
}
// Constellation lines fade out as they approach the horizon instead of
// ending in a hard clipped edge. y is the unit direction's height.
inline float constellationHorizonFade(float y){return ease((y+.015f)/.14f);}
inline float volumeAlpha(float opacity,int layers){return 1.f-std::pow(1.f-unit(opacity),1.f/float(std::max(1,layers)));}
inline float periodic(float t,float period){return t/period-std::floor(t/period);}
// Nested, deterministic angular slots. Every prefix covers the sky without moving existing objects.
inline float slotAngle(unsigned slot){return tau*wrap(float(slot)*.61803398875f);}
inline float slotFade(unsigned slot,float count){return ease(count-float(slot));}
inline float meteorEnvelope(float q){return ease(q/.12f)*ease((1.f-q)/.22f);}
inline float auroraBand(float v){return ease(v/.12f)*ease((1.f-v)/.83f);}
using Composition=std::array<int,16>;
inline constexpr std::array<std::string_view,16> compositionKeys{
 "ambientStyle","ambientIntensity","ambientDensity","ambientGround","ambientGroundMix","ambientAuroraBrightness",
 "ambientNebula","ambientMeteor","ambientConstellation","ambientHalo","ambientStream",
 "ambientNebulaMix","ambientMeteorMix","ambientConstellationMix","ambientHaloMix","ambientStreamMix"};
inline constexpr std::array<Composition,14> compositions{{
 {4,80,60,0,70,125,0,0,1,0,0,65,45,55,55,50},
 {1,88,65,0,75,95,1,1,1,0,1,100,65,80,60,65},
 {6,42,35,0,50,60,0,1,1,0,0,40,25,42,35,35},
 {7,100,100,1,85,125,1,1,1,1,1,100,80,90,65,80},
 {10,78,65,0,65,80,0,0,0,0,0,55,45,50,50,50},
 {8,65,55,0,55,100,1,0,1,0,0,70,25,45,35,35},
 {1,92,72,1,75,100,1,1,1,1,1,90,55,85,80,70},
 {8,95,85,1,100,115,0,1,0,1,1,40,65,35,95,100},
 {6,30,25,0,45,55,0,0,0,0,0,30,20,30,25,25},
 {7,100,100,1,100,150,1,1,1,1,1,100,100,100,100,100},
 {2,72,70,1,80,70,0,0,0,0,1,45,20,30,40,70},
 {9,62,55,0,60,55,0,0,0,1,1,40,15,25,70,85},
 {6,88,80,1,90,60,0,1,0,0,0,35,70,20,30,40},
 {7,76,60,1,85,110,0,0,1,1,1,50,30,60,75,65}
}};
inline int compositionId(const Composition& current){for(size_t i=0;i<compositions.size();++i)if(current==compositions[i])return int(i)+1;return 0;}
inline std::string encodeComposition(const Composition& value){std::string out="1";for(int x:value){out+=',';out+=std::to_string(x);}return out;}
inline bool decodeComposition(std::string_view input,Composition& result){
 if(!input.starts_with("1,"))return false;
 input.remove_prefix(2);Composition parsed{};
 for(size_t i=0;i<parsed.size();++i){
  const auto end=input.find(',');const auto token=input.substr(0,end);int value=0;
  const int low=i==2?10:i==5?25:0,high=i==0?10:i==3||(i>=6&&i<=10)?1:i==5?150:100;
  if(token.empty())return false;
  const auto r=std::from_chars(token.data(),token.data()+token.size(),value);
  if(r.ec!=std::errc{}||r.ptr!=token.data()+token.size()||value<low||value>high)return false;
  parsed[i]=value;
  if(i+1==parsed.size()){if(end!=input.npos)return false;}
  else {if(end==input.npos)return false;input.remove_prefix(end+1);}
 }
 result=parsed;return true;
}
inline float densitySlots(float base,int density){return std::max(1.f,base*std::clamp(density,10,100)*.01f);}
inline float advanceClock(float clock,float dt,int speed){return clock+std::clamp(dt,0.f,.2f)*std::clamp(speed,0,200)*.01f;}
inline float qualityCount(float previous,float target,float dt){return std::min(target,previous+std::max(0.f,dt)*18.f);}
inline size_t quota(size_t reserve,unsigned active,unsigned ordinal){return active?reserve/active+(ordinal<reserve%active?1:0):0;}
}

