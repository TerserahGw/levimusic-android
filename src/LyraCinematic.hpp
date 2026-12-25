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
// 1.9.9 Beta7/Beta8: Special Environment focus published by the
// world renderer while a song scene is SHOWN (never for studio
// preview). phase mirrors lyra_special::Phase2 (0 intro, 1 verse,
// 2 chorus, 3 bridge, 4 outro); bearing is atan2(hero-centre) in
// the camera orbit convention (offset = r*(sin,cos)).
// Beta8: (collisionX,Y,Z) is the world point the AFK shot frames:
// for Incursion the planet-collision point in the sky ahead of the
// domain centre (centre + bearing dir*55 + up 32, elevation ~30
// degrees); for other scenes it is simply the hero point. impact
// is 0..1 (phase base + chorus-entry pulse + beat, publisher side).
// Publishing never arms, moves or unblocks the camera by itself;
// the director only reads this inside its existing verified bounds.
struct SpecialFocus{bool active=false,incursion=false;int index=-1,phase=1;
 float centerX=0,centerY=0,centerZ=0,bearing=0;
 float heroX=0,heroY=0,heroZ=0,heroDistance=0,domainRadius=0,chorus=0;
 float collisionX=0,collisionY=0,collisionZ=0,impact=0;};
// Bounded shot adjustment derived from a SpecialFocus. radiusScale
// multiplies the orbit offset before the existing radius<=5 clamp,
// heightBias is added before the existing height clamp, and
// (aimX,aimY,aimZ) is a world-space aim offset added to the lookAt
// aim vector (lookAt normalises, so magnitude only weights the
// offset against the focus->camera term). Non-Incursion keeps the
// Beta7 bound |aim|<=0.6 and heightBias in [0,0.40]. Incursion is
// the special shot: azimuth is the camera azimuth BEHIND the player
// opposite the collision bearing (collisionBearing+pi), azimuthLock
// blends the path direction toward it (vector blend, radius
// preserved exactly), driftAmp/driftRate drive a slow bounded
// azimuth oscillation in the consumer, aimPitch is the target
// look-up pitch toward the collision point (aim offset magnitude
// up to 2.6, mostly +Y, so the player sits low in frame and the
// planets high), heightBias may go to -0.20 (lower camera, more
// look-up; height clamp still [-0.35,3.15]), and roll is a small
// impact tilt the consumer adds before the existing +-0.085 clamp.
// speedScale only steers how fast the consumer eases these values
// (bridge = slow), never shot timing.
struct SpecialFraming{bool active=false,incursion=false;
 float radiusScale=1.f,heightBias=0.f,aimX=0.f,aimY=0.f,aimZ=0.f,
       aimWeight=0.f,speedScale=1.f,bearing=0.f;
 float collisionBearing=0.f,azimuth=0.f,azimuthLock=0.f,
       driftAmp=0.f,driftRate=0.f,aimPitch=0.f,roll=0.f,impact=0.f;};
inline SpecialFraming specialFraming(const SpecialFocus& f){
 SpecialFraming out;out.incursion=f.incursion;out.bearing=f.bearing;
 const auto finite=[](float v){return std::isfinite(v);};
 if(!f.active||!finite(f.centerX)||!finite(f.centerY)||!finite(f.centerZ)||
    !finite(f.heroX)||!finite(f.heroY)||!finite(f.heroZ)||!finite(f.bearing))
  return out;
 const float chorus=std::clamp(finite(f.chorus)?f.chorus:0.f,0.f,1.f);
 const float impact=std::clamp(finite(f.impact)?f.impact:0.f,0.f,1.f);
 out.impact=impact;
 const int phase=std::clamp(f.phase,0,4);
 float aimWeight=.45f;
 if(!f.incursion){ // Beta7 ordinary special framing, unchanged.
  switch(phase){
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
 // Beta8 Incursion special shot. Collision direction/elevation from
 // centre->collision; a missing/non-finite/degenerate collision
 // point falls back to the hero point, then to the bearing, so a
 // stale publisher degrades to a safe hero framing, never NaN.
 float cx=f.collisionX,cy=f.collisionY,cz=f.collisionZ;
 if(!finite(cx)||!finite(cy)||!finite(cz)){cx=f.heroX;cy=f.heroY;cz=f.heroZ;}
 float dx=cx-f.centerX,dz=cz-f.centerZ;
 float flat=std::hypot(dx,dz);
 if(flat<=.25f){ // degenerate: hero, else bearing at hero range
  dx=f.heroX-f.centerX;dz=f.heroZ-f.centerZ;flat=std::hypot(dx,dz);cy=f.heroY;
  if(flat<=.25f){dx=std::sin(f.bearing)*38.f;dz=std::cos(f.bearing)*38.f;
   flat=38.f;cy=f.centerY+32.f;}
 }
 const float dirX=dx/flat,dirZ=dz/flat;
 out.collisionBearing=std::atan2(dirX,dirZ);
 out.azimuth=out.collisionBearing+3.14159265f; // behind the player
 const float elevation=std::clamp(std::atan2(cy-f.centerY,flat),0.f,.65f);
 float pitchFactor=.55f,rollFactor=.35f;
 switch(phase){
  case 0: // intro: widest reveal, gentle lock, slow drift in
   out.radiusScale=1.10f;out.heightBias=.06f;aimWeight=.70f;out.speedScale=.75f;
   out.azimuthLock=.72f;out.driftAmp=.30f;out.driftRate=.10f;
   pitchFactor=.42f;rollFactor=.25f;break;
  case 2: // chorus: push-in low, tight lock, look up hardest, roll
   out.radiusScale=.90f-.08f*impact;out.heightBias=-.14f;
   aimWeight=.85f;out.speedScale=1.15f;
   out.azimuthLock=.95f;out.driftAmp=.08f;out.driftRate=.06f;
   pitchFactor=.78f+.12f*impact;rollFactor=1.f;break;
  case 3: // bridge: wide/high, loose lock, widest slowest drift
   out.radiusScale=1.12f;out.heightBias=.26f;aimWeight=.65f;out.speedScale=.55f;
   out.azimuthLock=.68f;out.driftAmp=.38f;out.driftRate=.05f;
   pitchFactor=.38f;rollFactor=.20f;break;
  case 4: // outro: settle wide, lock holds, drift/roll die down
   out.radiusScale=1.06f;out.heightBias=.08f;aimWeight=.72f;out.speedScale=.70f;
   out.azimuthLock=.88f;out.driftAmp=.12f;out.driftRate=.05f;
   pitchFactor=.45f;rollFactor=.15f;break;
  default: // verse: calm behind-player drift, steady look-up
   out.radiusScale=1.02f;out.heightBias=0.f;aimWeight=.78f;out.speedScale=.85f;
   out.azimuthLock=.82f;out.driftAmp=.20f;out.driftRate=.08f;
   pitchFactor=.55f;rollFactor=.35f;break;
 }
 out.aimPitch=std::clamp(elevation*pitchFactor,0.f,.50f);
 // Convert target pitch to an aim offset at nominal orbit radius
 // (path radius ~4 * radiusScale, camera ~0.35+heightBias above
 // focus): aimY lifts the lookAt vector to ~aimPitch while the
 // horizontal part pulls it along the collision bearing. A wider
 // actual radius pitches slightly less, chorus push-in slightly
 // more -- the choreography reinforces itself.
 const float aimHoriz=.75f;
 const float nominalR=4.f*out.radiusScale;
 out.aimX=dirX*aimHoriz;out.aimZ=dirZ*aimHoriz;
 out.aimY=std::tan(out.aimPitch)*(nominalR+aimHoriz)+.35f+out.heightBias;
 out.aimWeight=aimWeight;
 const float mag=std::sqrt(out.aimX*out.aimX+out.aimY*out.aimY+out.aimZ*out.aimZ);
 if(mag>2.6f){const float s=2.6f/mag;out.aimX*=s;out.aimY*=s;out.aimZ*=s;}
 // Small impact roll; sign alternates by catalog index so different
 // Incursion songs tilt different ways. Consumer adds this before
 // the existing +-0.085 clamp and user roll-strength scaling.
 out.roll=std::clamp((f.index%2?-1.f:1.f)*.085f*impact*rollFactor,
                     -.085f,.085f);
 out.radiusScale=std::clamp(out.radiusScale,.80f,1.12f);
 out.heightBias=std::clamp(out.heightBias,-.20f,.40f);
 out.azimuthLock=std::clamp(out.azimuthLock,0.f,.97f);
 out.driftAmp=std::clamp(out.driftAmp,0.f,.45f);
 out.driftRate=std::clamp(out.driftRate,0.f,.20f);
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
