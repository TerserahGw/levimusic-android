#pragma once
#include <string_view>
#include <string>
#include <cstdint>
#include <array>
#include <algorithm>
#include <cmath>
#include "CinematicSmart.hpp"
namespace lyra_camera {
struct LetterCue {std::string line,reading,sung,line2,sung2;float width=0,readingWidth=0,sungWidth=0,width2=0,sungWidth2=0,alpha=1;bool timed=false;bool operator==(const LetterCue&)const=default;};
struct TrackCard {std::string key,title,artist,image;float titleWidth=1.f,artistWidth=1.f;std::array<uint32_t,3> palette{0xff253049u,0xff171b29u,0xff56647du};};
struct View{float x=0,y=0,z=0,fx=0,fy=0,fz=0,ux=0,uy=1,uz=0;int shot=-1;bool valid=false;lyra_cine_smart::Cue cue{};unsigned skyMask=0;float shotProgress=0.f;};
// 1.9.9 Beta7: Special Environment focus published by the world
// renderer while a song scene is SHOWN (never for studio preview).
// phase mirrors lyra_special::Phase2 (0 intro, 1 verse, 2 chorus,
// 3 bridge, 4 outro); bearing is atan2(hero-centre) in the camera
// orbit convention (offset = r*(sin,cos)). The AFK director only
// reads this inside its existing verified shot bounds; publishing
// never arms, moves or unblocks the camera by itself.
struct SpecialFocus{bool active=false,incursion=false;int index=-1,phase=1;
 float centerX=0,centerY=0,centerZ=0,bearing=0;
 float heroX=0,heroY=0,heroZ=0,heroDistance=0,domainRadius=0,chorus=0;};
// Bounded shot adjustment derived from a SpecialFocus. radiusScale
// multiplies the orbit offset before the existing radius<=5 clamp,
// heightBias is added before the existing height clamp, and
// (aimX,aimY,aimZ) is a world-space aim offset of magnitude <=0.6
// toward the centre->hero line. speedScale only steers how fast the
// consumer eases these values (bridge = slow), never shot timing.
struct SpecialFraming{bool active=false,incursion=false;
 float radiusScale=1.f,heightBias=0.f,aimX=0.f,aimY=0.f,aimZ=0.f,
       aimWeight=0.f,speedScale=1.f,bearing=0.f;};
inline SpecialFraming specialFraming(const SpecialFocus& f){
 SpecialFraming out;out.incursion=f.incursion;out.bearing=f.bearing;
 const auto finite=[](float v){return std::isfinite(v);};
 if(!f.active||!finite(f.centerX)||!finite(f.centerY)||!finite(f.centerZ)||
    !finite(f.heroX)||!finite(f.heroY)||!finite(f.heroZ)||!finite(f.bearing))
  return out;
 const float chorus=std::clamp(finite(f.chorus)?f.chorus:0.f,0.f,1.f);
 float aimWeight=.45f;
 switch(std::clamp(f.phase,0,4)){
  case 0: // intro: wide, slightly high, gentle
   out.radiusScale=1.06f;out.heightBias=.18f;aimWeight=.35f;out.speedScale=.8f;break;
  case 2: // chorus: push-in, stronger hero aim, responsive
   out.radiusScale=.90f-.07f*chorus;out.heightBias=.22f;
   aimWeight=.62f+.13f*chorus;out.speedScale=1.15f;break;
  case 3: // bridge: wide/high and slow
   out.radiusScale=1.08f;out.heightBias=.30f;aimWeight=.50f;out.speedScale=.6f;break;
  case 4: // outro: settle wide
   out.radiusScale=1.05f;out.heightBias=.12f;aimWeight=.40f;out.speedScale=.75f;break;
  default: // verse: calm, near-neutral
   out.radiusScale=1.02f;out.heightBias=.05f;aimWeight=.45f;out.speedScale=.85f;break;
 }
 if(f.incursion){ // frame the incursion line/hero harder
  aimWeight=std::min(.85f,aimWeight+.18f);
  out.radiusScale*=.97f;out.heightBias+=.06f;
 }
 // Aim along centre->hero; fall back to the published bearing when
 // the hero sits (nearly) on the centre (surround-style scenes).
 float dx=f.heroX-f.centerX,dz=f.heroZ-f.centerZ;
 const float flat=std::hypot(dx,dz);
 if(flat>.25f){dx/=flat;dz/=flat;}
 else{dx=std::sin(f.bearing);dz=std::cos(f.bearing);}
 const float dy=std::clamp((f.heroY-f.centerY)*.02f,-.08f,.18f);
 out.aimWeight=aimWeight;
 out.aimX=dx*aimWeight*.7f;out.aimZ=dz*aimWeight*.7f;out.aimY=dy*aimWeight;
 const float mag=std::sqrt(out.aimX*out.aimX+out.aimY*out.aimY+out.aimZ*out.aimZ);
 if(mag>.6f){const float s=.6f/mag;out.aimX*=s;out.aimY*=s;out.aimZ*=s;}
 out.radiusScale=std::clamp(out.radiusScale,.80f,1.12f);
 out.heightBias=std::clamp(out.heightBias,0.f,.40f);
 out.active=true;return out;
}
// Existing verified AFK shot bounds, shared by consumer and smoke:
// horizontal orbit radius <=5, height within [-0.35,3.15]. The
// desired-translation <=9.8 check stays in the consumer.
inline void specialClampShot(float& x,float& y,float& z){
 if(!std::isfinite(x))x=0.f;
 if(!std::isfinite(z))z=0.f;
 if(!std::isfinite(y))y=0.f;
 const float radius=std::hypot(x,z);
 if(radius>5.f){x*=5.f/radius;z*=5.f/radius;}
 y=std::clamp(y,-.35f,3.15f);
}
#if defined(__ANDROID__)
void configureIdentity(bool);
void configureLog(std::string);
bool available();
bool compatible();
const char* status();
void configureOwner(std::string);
bool set(std::string_view,int);
void requestManual();
bool studioRequest(bool);
void studioCancel();
void studioOrbit(bool);
void studioRotate(int);
void studioZoomLevel(int);
void studioAspect(float);
int studioStatus();
bool cameraNeeded();
void setVisualBudget(int,int);
int get(std::string_view);
void runtimeStart();
void shutdown();
bool unload();
void prepare();
void observe(void*,float,float,float,float,float,uintptr_t);
void beforeRender(void*);
View view();
void setPlayback(bool,bool);
void expectTrackChange();
void beginTrackChange(TrackCard);
void finishTrackChange();
void cancelTrackChange();
void notifySeek();
void updateTrackCard(TrackCard);
bool trackTransitionVisible();
void setCue(const lyra_cine_smart::Cue&,LetterCue);
void targetLyrics(float,float,float,float);
void publishLyricVisibility(float);
void publishCosmos(unsigned,float,float,float);
void publishSpecialFocus(const SpecialFocus&);
bool letterboxLyrics();
void letterboxDiagnostics(int& currentPctX100,int& targetPctX100);
void activity();
bool hideHud();
#else
inline void configureIdentity(bool){}
inline void configureLog(std::string){}
inline bool available(){return false;}
inline bool compatible(){return false;}
inline const char* status(){return "Unsupported build";}
inline void configureOwner(std::string){}
inline bool set(std::string_view,int){return false;}
inline void requestManual(){}
inline bool studioRequest(bool){return false;}
inline void studioCancel(){}
inline void studioOrbit(bool){}
inline void studioRotate(int){}
inline void studioZoomLevel(int){}
inline void studioAspect(float){}
inline int studioStatus(){return 0;}
inline bool cameraNeeded(){return false;}
inline void setVisualBudget(int,int){}
inline int get(std::string_view){return 0;}
inline void runtimeStart(){}
inline void shutdown(){}
inline bool unload(){return true;}
inline void prepare(){}
inline void observe(void*,float,float,float,float,float,uintptr_t){}
inline void beforeRender(void*){}
inline View view(){return {};}
inline void setPlayback(bool,bool){}
inline void expectTrackChange(){}
inline void beginTrackChange(TrackCard){}
inline void finishTrackChange(){}
inline void cancelTrackChange(){}
inline void notifySeek(){}
inline void updateTrackCard(TrackCard){}
inline bool trackTransitionVisible(){return false;}
inline void setCue(const lyra_cine_smart::Cue&,LetterCue){}
inline void targetLyrics(float,float,float,float){}
inline void publishLyricVisibility(float){}
inline void publishCosmos(unsigned,float,float,float){}
inline void publishSpecialFocus(const SpecialFocus&){}
inline bool letterboxLyrics(){return false;}
inline void letterboxDiagnostics(int& currentPctX100,int& targetPctX100){currentPctX100=0;targetPctX100=0;}
inline void activity(){}
inline bool hideHud(){return false;}
#endif
}
