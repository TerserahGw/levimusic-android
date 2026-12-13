#pragma once
#include <algorithm>
#include <cmath>
namespace lyra_cine_lyrics {
inline float finite(float x,float fallback){return std::isfinite(x)?x:fallback;}
inline float response(float dtMs,float timeMs){return 1.f-std::exp(-std::clamp(finite(dtMs,16.f),0.f,100.f)/std::max(1.f,timeMs));}
inline float lensScale(float fov){
 constexpr float rad=.017453292519943295f;
 return std::tan(std::clamp(finite(fov,70.f),45.f,110.f)*rad*.5f)/std::tan(70.f*rad*.5f);
}
struct Controls{
 float depth=4.f,multiplier=2.5f,target=.05f,lens=1.f,side=1.f;
 bool ready=false;
 void update(float d,int size,int height,int fov,float nextSide,float dt,bool reset){
  d=std::clamp(finite(d,4.f),2.5f,6.f);
  const float m=std::clamp(size,50,1000)*.01f,h=std::clamp(height,2,12)*.01f,l=lensScale(float(fov));
  nextSide=nextSide<0?-1.f:1.f;
  if(reset||!ready){depth=d;multiplier=m;target=h;lens=l;side=nextSide;ready=true;return;}
  const float g=response(dt,125.f);
  depth+=(d-depth)*g;multiplier+=(m-multiplier)*g;target+=(h-target)*g;lens+=(l-lens)*g;
  side+=(nextSide-side)*response(dt,210.f);
 }
};
// Soft-knee fit: keep the slider responsive beyond the old hard plateau,
// while maintaining the same maximum angular footprint.
inline float softFit(float requested,float limit){
 limit=std::max(.000001f,finite(limit,.000001f));requested=std::max(0.f,finite(requested,0.f));
 const float knee=limit*.72f;
 if(requested<=knee)return requested;
 const float span=limit-knee,over=requested-knee;
 return knee+span*over/(span+over);
}
inline float glyphScale(const Controls& c,float width,float height,bool reading,bool adaptive,float animation){
 width=std::max(1.f,finite(width,1.f));height=std::max(1.f,finite(height,1.f));
 const float depth=std::clamp(c.depth,2.5f,6.f),ref=adaptive?depth:4.f;
 const float target=ref*c.target*c.multiplier*c.lens*(reading?.50f:1.f);
 const float limitWidth=depth*.58f*c.lens/width;
 const float limitHeight=depth*(reading?.065f:.135f)*c.lens/height;
 return softFit(target/height*std::clamp(finite(animation,1.f),.5f,1.3f),std::min(limitWidth,limitHeight));
}
// Derive the effect envelope from the FINAL displayed glyph geometry, never
// the normal-camera panel dimensions. All units are world-space.
struct FxEnvelope {float width,height,particleSize,particleX,particleY,trail,split,lift;};
inline FxEnvelope fxEnvelope(float scale,float glyphWidth,float glyphHeight){
 const float unit=std::clamp(finite(scale,.01f),.0001f,.5f);
 const float w=unit*std::clamp(finite(glyphWidth,1.f),1.f,4096.f);
 const float h=unit*std::clamp(finite(glyphHeight,1.f),1.f,4096.f);
 return {w,h,std::clamp(h*.09f,unit*.7f,unit*4.f),w*.54f+h*.28f,h*.82f,h*.40f,h*.12f,h*.42f};
}
// Reserve a safe lateral lane for the actual glyph width, including a
// small FX margin. Long lines stay in frame rather than crossing the edge.
// Keep the previous side when the player is near center; avoid alternating
// sides merely because a new shot has an opposite index parity.
inline float compositionSide(float avatarX,float previous,int shot,bool reset){
 const float x=finite(avatarX,0.f);
 if(std::abs(x)>.085f)return x>0.f?-1.f:1.f;
 return reset?((shot%2)?1.f:-1.f):(previous<0.f?-1.f:1.f);
}
inline float compositionLane(float preferred,float glyphWidth,float depth,float lens){
 const float safeDepth=std::max(.01f,finite(depth,4.f)*std::max(.01f,finite(lens,1.f)));
 const float space=std::max(0.f,.75f-std::max(0.f,finite(glyphWidth,0.f))/(2.f*safeDepth));
 return std::clamp(finite(preferred,.32f),0.f,space);
}
inline float instrumentalSize(const Controls& c,bool adaptive,float animation=1.f){
 const float d=std::clamp(finite(c.depth,4.f),2.5f,6.f),ref=adaptive?d:4.f;
 const float desired=softFit(ref*c.target*c.multiplier*c.lens,d*.135f*c.lens)*3.0f;
 return std::clamp(desired*std::clamp(finite(animation,1.f),.5f,1.3f),.02f,d*.48f*c.lens);
}
inline float revealAfterCard(float current,float dtMs,bool covered){
 if(covered)return 0.f;
 return std::min(1.f,std::max(0.f,finite(current,0.f))+std::clamp(finite(dtMs,0.f),0.f,100.f)/360.f);
}
inline float fxGain(float base,float strength,float energy,float vocal){
 return std::clamp(finite(base,0.f)*std::clamp(finite(strength,1.f),0.f,2.f)*
   (1.12f+.25f*std::clamp(finite(energy,0.f),0.f,1.f)+.30f*std::clamp(finite(vocal,0.f),0.f,1.f)),0.f,1.f);
}
// Smooth transitions even if the user jumps directly between calendar events.
struct SeasonFade {
 int kind=0;float mix=0;
 void update(int requested,float dt){
  requested=std::clamp(requested,0,2);
  const float step=std::clamp(finite(dt,0.f),0.f,.2f)/1.2f;
  if(kind!=requested&&mix>0.f){mix=std::max(0.f,mix-step);return;}
  if(kind!=requested)kind=requested;
  mix=std::clamp(mix+(requested?step:-step),0.f,1.f);
 }
};
inline bool midnightCelebration(int year,int month,int day,int hour,int minute){
 return year==2027&&month==1&&day==1&&hour==0&&minute>=0&&minute<10;
}
inline int seasonalDate(int year,int month,int day){
 if(year==2026&&month==12&&day>=24&&day<=26)return 1;
 if((year==2026&&month==12&&day==31)||(year==2027&&month==1&&day==1))return 2;
 return 0;
}
}
