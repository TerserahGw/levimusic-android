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
// Beta9 "Incursion Impact" adds four publisher fields (all 0..1,
// clamped in specialFraming, non-finite reads as 0, defaults keep
// Beta8 publishers working unchanged): progress is whole-song
// progress (slow reveal/arc tightening), approach is planet
// approach (0 far .. 1 at chorus/ending; verse pitch rises and
// the shot tightens with it), flash is the collision flash (while
// >0 the Incursion shot holds still, see specialFraming), and
// ending ramps the final shot (max lock, highest pitch, minimum
// radius) over whatever phase is current. Non-Incursion scenes
// ignore all four and keep the Beta7/Beta8 framing exactly.
struct SpecialFocus{bool active=false,incursion=false;int index=-1,phase=1;
 float centerX=0,centerY=0,centerZ=0,bearing=0;
 float heroX=0,heroY=0,heroZ=0,heroDistance=0,domainRadius=0,chorus=0;
 float collisionX=0,collisionY=0,collisionZ=0,impact=0;
 float progress=0,approach=0,flash=0,ending=0;};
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
// (bridge = slow, flash = fastest), never shot timing. Beta9
// echoes the clamped progress/approach/flash/ending inputs so the
// consumer can hold the azimuth/drift state while flash>0; the
// choreography itself is already encoded in the framing values.
// Beta10: ordinary scenes (catalog 0..29) each own a shot from
// kSpecialSceneShots below: azimuth is behind the player opposite
// the hero bearing plus the scene's azimuthOffset (0 = straight
// down the aisle/stage/road line, +/- = three-quarter view),
// azimuthLock is deliberately modest (<=0.72 after phase
// modulation, vs Incursion's 0.97) so the underlying AFK path
// still sways through it, drift is the same bounded consumer
// oscillation Incursion uses, and aimPitch is a small look-up
// (+, sky scenes) / look-down (-, field scenes) target folded
// into aimY inside the unchanged |aim|<=0.6 bound. Roll stays
// Incursion-only. An unknown/out-of-range index keeps the neutral
// Beta7-style shot (kNeutralSpecialShot), never a table entry.
struct SpecialFraming{bool active=false,incursion=false;
 float radiusScale=1.f,heightBias=0.f,aimX=0.f,aimY=0.f,aimZ=0.f,
       aimWeight=0.f,speedScale=1.f,bearing=0.f;
 float collisionBearing=0.f,azimuth=0.f,azimuthLock=0.f,
       driftAmp=0.f,driftRate=0.f,aimPitch=0.f,roll=0.f,impact=0.f;
 float progress=0.f,approach=0.f,flash=0.f,ending=0.f;};
// Beta22 retune: aimPitch .20-.24 for every ordinary scene (the
// Luxury World Transform sky/mega sits high) and azimuthOffset
// aligned to the scene's mega bearing in the SpecialScenes world
// descriptor table, so the AFK camera frames hero + mega together.
// Beta10 per-scene AFK shot, catalog indices 0..29 (index 30 is
// Incursion, choreographed separately in specialFraming). Values
// are the VERSE baseline; specialFraming adds the shared phase
// modulation (intro wider/looser, chorus push-in/tighter lock,
// bridge widest/slowest, outro settle) and clamps into the
// verified bounds: radiusScale [0.80,1.12], heightBias [0,0.40],
// aimWeight [0.20,0.82] with |aim|<=0.6, azimuthLock [0.04,0.72],
// driftAmp [0,0.45], driftRate [0,0.20], aimPitch [-0.06,0.24].
// Shot language by family: piano = close, slow, loose orbit;
// aisle/stage/road/bridge = high lock, tiny drift (dolly line);
// sky/orbit = wide, low camera, strong look-up pitch, loose lock
// (surround orbit); journey = locked behind, fast ease (tracking);
// intimate = closest radius, strong aim, slow ease.
struct SpecialSceneShot{
 float radiusScale,heightBias,aimWeight,azimuthLock,driftAmp,
       driftRate,aimPitch,speedScale,azimuthOffset;};
// Neutral fallback for an unknown index: the old Beta7 shot
// (verse radius 1.02 / height 0.05 / aim 0.45, no lock or drift).
inline constexpr SpecialSceneShot kNeutralSpecialShot{
 1.02f,.05f,.45f,0.f,0.f,0.f,0.f,.85f,0.f};
inline constexpr std::array<SpecialSceneShot,30> kSpecialSceneShots{{
 // 0 Moonlight Piano: slow piano orbit, slight look-up to the moon
 {.98f,.10f,.48f,.16f,.22f,.035f,.20f,.68f,-.35f},
 // 1 Sakura Piano: gentle orbit under falling petals, higher
 {1.00f,.16f,.44f,.14f,.26f,.040f,.22f,.72f,.30f},
 // 2 Wedding Aisle: straight dolly down the aisle, almost no drift
 {.99f,.06f,.56f,.58f,.05f,.030f,.24f,.78f,0.f},
 // 3 Event Horizon: wide, low, hard look-up at the sky event
 {1.06f,.03f,.62f,.44f,.12f,.028f,.21f,.70f,-.12f},
 // 4 Storm Deck: tracking sway, wide fast drift, responsive
 {1.02f,.14f,.52f,.34f,.30f,.085f,.23f,1.02f,.22f},
 // 5 Rising Tide: slow high rise, wide, look-up
 {1.05f,.24f,.46f,.20f,.20f,.038f,.20f,.66f,-.28f},
 // 6 Lunar Orbit: surround orbit, loosest lock, widest drift
 {1.07f,.22f,.42f,.10f,.34f,.045f,.22f,.74f,.45f},
 // 7 Planet Drift: widest slowest drift of the catalog
 {1.07f,.18f,.40f,.12f,.36f,.026f,.24f,.62f,-.48f},
 // 8 Opera Stage: stage dolly, strong hero aim, small drift
 {.97f,.14f,.64f,.56f,.07f,.034f,.21f,.88f,.10f},
 // 9 Sketch World: playful close orbit, quick drift
 {.95f,.12f,.50f,.18f,.28f,.095f,.23f,1.06f,-.40f},
 // 10 Neon Highway: journey tracking, locked behind, fastest ease
 {.96f,.05f,.58f,.48f,.09f,.070f,.20f,1.08f,.06f},
 // 11 Disco Orbit: close orbit, high, lively drift
 {.96f,.20f,.54f,.15f,.30f,.080f,.22f,1.00f,.38f},
 // 12 Golden Carousel: carousel orbit, wide steady drift
 {1.01f,.16f,.50f,.22f,.32f,.060f,.24f,.92f,-.32f},
 // 13 Midnight Mirror: intimate close, slow, near-level aim
 {.95f,.08f,.60f,.36f,.10f,.032f,.21f,.64f,.18f},
 // 14 Bloom Field: low wide field shot, slight look-down
 {1.06f,.04f,.44f,.24f,.24f,.042f,.23f,.76f,-.20f},
 // 15 Starlight Dance: dance orbit, medium everything, look-up
 {1.00f,.15f,.52f,.26f,.27f,.065f,.20f,.96f,.34f},
 // 16 Rainy Piano: intimate piano, locked-ish, slow, tiny drift
 {.96f,.07f,.55f,.38f,.08f,.030f,.22f,.66f,-.16f},
 // 17 Fallen Kingdom: epic wide and high, strong aim
 {1.07f,.26f,.58f,.32f,.16f,.036f,.24f,.72f,.14f},
 // 18 Star Vault: sky look-up, lowest camera, strongest aim
 {1.05f,.02f,.66f,.50f,.10f,.027f,.21f,.68f,.08f},
 // 19 Ember Heart: closest, strongest aim, low and still
 {.95f,.06f,.68f,.42f,.07f,.038f,.23f,.80f,-.08f},
 // 20 Pain Forge: close/low/strong like Ember but fast and locked
 {.95f,.05f,.66f,.46f,.06f,.055f,.20f,1.04f,.12f},
 // 21 Paper Sky: highest wide drift under the paper sky
 {1.07f,.28f,.45f,.18f,.33f,.050f,.22f,.70f,.42f},
 // 22 Lost City: journey tracking through the city, medium lock
 {1.03f,.13f,.54f,.40f,.18f,.052f,.24f,.90f,-.24f},
 // 23 Desert Road: road tracking, high lock, low camera
 {1.00f,.04f,.57f,.54f,.08f,.045f,.21f,.98f,-.05f},
 // 24 Ice Palace: wide, high, slow, look-up at the palace
 {1.06f,.25f,.56f,.34f,.14f,.031f,.23f,.64f,.20f},
 // 25 Coral Stage: underwater sway, wide slow drift
 {1.02f,.19f,.53f,.30f,.29f,.044f,.20f,.78f,-.36f},
 // 26 Magic Carpet: flight shot, highest camera, wide drift
 {1.04f,.28f,.51f,.28f,.31f,.058f,.22f,.94f,.26f},
 // 27 Marigold Bridge: bridge dolly line, high lock, small drift
 {1.01f,.11f,.59f,.52f,.09f,.036f,.24f,.82f,.04f},
 // 28 Casita Rooms: close interior orbit, quick small drift
 {.97f,.13f,.49f,.21f,.23f,.068f,.21f,.98f,-.44f},
 // 29 Golden Stage: tightest stage lock, strongest stage aim
 {.98f,.15f,.67f,.60f,.05f,.042f,.23f,.92f,.07f},
}};
// Table entry for catalog 0..29, nullptr otherwise (Incursion and
// unknown indices have no table shot).
inline const SpecialSceneShot* specialSceneShot(int index){
 if(index<0||index>=int(kSpecialSceneShots.size()))return nullptr;
 return &kSpecialSceneShots[size_t(index)];
}
inline SpecialFraming specialFraming(const SpecialFocus& f){
 SpecialFraming out;out.incursion=f.incursion;out.bearing=f.bearing;
 const auto finite=[](float v){return std::isfinite(v);};
 if(!f.active||!finite(f.centerX)||!finite(f.centerY)||!finite(f.centerZ)||
    !finite(f.heroX)||!finite(f.heroY)||!finite(f.heroZ)||!finite(f.bearing))
  return out;
 const float chorus=std::clamp(finite(f.chorus)?f.chorus:0.f,0.f,1.f);
 const float impact=std::clamp(finite(f.impact)?f.impact:0.f,0.f,1.f);
 const auto unit=[&](float v){return std::clamp(finite(v)?v:0.f,0.f,1.f);};
 const float progress=unit(f.progress),approach=unit(f.approach),
             flash=unit(f.flash),ending=unit(f.ending);
 out.impact=impact;out.progress=progress;out.approach=approach;
 out.flash=flash;out.ending=ending;
 // Beta10: smoothstep the choreography inputs (echoes above stay
 // the raw clamped values). Endpoints and midpoints are exact
 // (0, .5, 1 map to themselves), so the ending lock / flash hold
 // targets are unchanged, but ramps ease in and out instead of
 // kinking at phase boundaries -- smoother, and the late-ending
 // tightening lands harder.
 const auto smoothK=[](float v){return v*v*(3.f-2.f*v);};
 const float progressK=smoothK(progress),approachK=smoothK(approach),
             flashK=smoothK(flash),endingK=smoothK(ending);
 const int phase=std::clamp(f.phase,0,4);
 float aimWeight=.45f;
 if(!f.incursion){ // Beta10 per-scene shot + shared phase arc.
  // Verse baseline from the scene's table entry (neutral Beta7
  // shot for an unknown index); the phase modulation preserves
  // the Beta7 arc shape for every scene -- intro wider/looser,
  // chorus push-in with tighter lock and stronger aim, bridge
  // widest/highest/slowest with the widest drift, outro settle --
  // while the table keeps all 30 scenes pairwise distinct.
  // Beta9 progress/approach/flash/ending stay Incursion-only and
  // are ignored here exactly as before.
  const SpecialSceneShot* entry=specialSceneShot(f.index);
  const SpecialSceneShot& shot=entry?*entry:kNeutralSpecialShot;
  float radiusDelta=0.f,heightDelta=0.f,aimDelta=0.f,lockDelta=0.f,
        driftFactor=1.f,rateFactor=1.f,pitchDelta=0.f,speedFactor=1.f;
  switch(phase){
   case 0: // intro: wide, slightly high, gentle, looser lock
    radiusDelta=.035f;heightDelta=.05f;aimDelta=-.06f;lockDelta=-.04f;
    driftFactor=1.10f;pitchDelta=-.02f;speedFactor=.90f;break;
   case 2: // chorus: push-in, stronger aim, tighter lock, responsive
    radiusDelta=-.105f-.05f*chorus;heightDelta=.07f;
    aimDelta=.14f+.10f*chorus;lockDelta=.10f;
    driftFactor=.55f;rateFactor=1.15f;pitchDelta=.035f;
    speedFactor=1.22f;break;
   case 3: // bridge: wide/high, slow, loosest lock, widest drift
    radiusDelta=.05f;heightDelta=.12f;aimDelta=.04f;lockDelta=-.07f;
    driftFactor=1.25f;rateFactor=.80f;pitchDelta=-.015f;
    speedFactor=.70f;break;
   case 4: // outro: settle wide, drift dies down
    radiusDelta=.025f;heightDelta=.03f;aimDelta=-.04f;lockDelta=.03f;
    driftFactor=.70f;pitchDelta=-.01f;speedFactor=.86f;break;
   default:break; // verse: the table baseline itself
  }
  out.radiusScale=std::clamp(shot.radiusScale+radiusDelta,.80f,1.12f);
  out.heightBias=std::clamp(shot.heightBias+heightDelta,0.f,.40f);
  aimWeight=std::clamp(shot.aimWeight+aimDelta,.20f,.82f);
  out.speedScale=shot.speedScale*speedFactor;
  // Behind the player opposite the hero, offset per scene; the
  // neutral shot keeps lock/drift at 0 (no azimuth steering).
  out.collisionBearing=f.bearing;
  out.azimuth=f.bearing+3.14159265f+shot.azimuthOffset;
  out.azimuthLock=entry?std::clamp(shot.azimuthLock+lockDelta,.04f,.72f):0.f;
  out.driftAmp=std::clamp(shot.driftAmp*driftFactor,0.f,.45f);
  out.driftRate=std::clamp(shot.driftRate*rateFactor,0.f,.20f);
  out.aimPitch=std::clamp(shot.aimPitch+pitchDelta,-.06f,.24f);
  // Aim along centre->hero; fall back to the published bearing when
  // the hero sits (nearly) on the centre (surround-style scenes).
  float dx=f.heroX-f.centerX,dz=f.heroZ-f.centerZ;
  const float flat=std::hypot(dx,dz);
  if(flat>.25f){dx/=flat;dz/=flat;}
  else{dx=std::sin(f.bearing);dz=std::cos(f.bearing);}
  const float dy=std::clamp((f.heroY-f.centerY)*.02f,-.08f,.18f);
  out.aimWeight=aimWeight;
  // Horizontal gain .62 (was .7) leaves headroom for the pitch
  // term in aimY; the |aim|<=0.6 clamp below is unchanged.
  out.aimX=dx*aimWeight*.62f;out.aimZ=dz*aimWeight*.62f;
  out.aimY=dy*aimWeight+out.aimPitch*1.1f;
  const float mag=std::sqrt(out.aimX*out.aimX+out.aimY*out.aimY+out.aimZ*out.aimZ);
  if(mag>.6f){const float s=.6f/mag;out.aimX*=s;out.aimY*=s;out.aimZ*=s;}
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
 // Beta9 choreography. Intro is the wide, loose, low-aim reveal
 // (progress tightens it slightly as the song arc advances); verse
 // drifts while approach raises the pitch and tightens radius/
 // lock; chorus pushes in hardest with full impact roll; bridge
 // is the wide/slow/loose breather; outro settles unless ending
 // (below) takes over. Every value stays inside the Beta8 clamps
 // applied at the end of this function.
 float pitchFactor=.55f,rollFactor=.35f;
 switch(phase){
  case 0: // intro: widest reveal, loosest lock, aim low-ish
   out.radiusScale=1.12f-.03f*progressK;out.heightBias=.10f;
   aimWeight=.62f;out.speedScale=.66f;
   out.azimuthLock=.56f+.12f*progressK;
   out.driftAmp=.34f-.06f*progressK;out.driftRate=.055f;
   pitchFactor=.32f+.10f*progressK;rollFactor=.20f;break;
  case 2: // chorus: push-in low, tight lock, look up, impact roll
   out.radiusScale=.89f-.07f*impact;out.heightBias=-.16f;
   aimWeight=.92f;out.speedScale=1.25f;
   out.azimuthLock=.96f;out.driftAmp=.06f-.02f*impact;
   out.driftRate=.04f;
   pitchFactor=.82f+.10f*impact;rollFactor=1.f;break;
  case 3: // bridge: wide/high, loose lock, widest slowest drift
   out.radiusScale=1.12f;out.heightBias=.28f;aimWeight=.62f;
   out.speedScale=.46f;
   out.azimuthLock=.60f;out.driftAmp=.42f;out.driftRate=.032f;
   pitchFactor=.36f;rollFactor=.15f;break;
  case 4: // outro: settle, lock holds, drift/roll die down
   out.radiusScale=1.04f;out.heightBias=.06f;aimWeight=.74f;
   out.speedScale=.72f;
   out.azimuthLock=.90f;out.driftAmp=.08f;out.driftRate=.035f;
   pitchFactor=.48f;rollFactor=.12f;break;
  default: // verse: drift, pitch/tightening rise with approach
   out.radiusScale=1.05f-.11f*approachK-.02f*progressK;
   out.heightBias=.02f-.10f*approachK;
   aimWeight=.76f+.10f*approachK;out.speedScale=.82f+.28f*approachK;
   out.azimuthLock=.76f+.16f*approachK;
   out.driftAmp=.26f-.06f*approachK-.04f*progressK;
   out.driftRate=.075f-.015f*approachK;
   pitchFactor=.46f+.30f*approachK+.08f*progressK;
   rollFactor=.30f+.30f*approachK;break;
 }
 const auto blend=[&](float& v,float target,float k){
  v+=(target-v)*k;};
 // Ending overrides any phase as it ramps: lock to the .97 max,
 // pitch to the highest target (.50 clamp), radius to the .80
 // minimum, drift nearly dead, camera lowest. Flash (below) is
 // applied after, so a final flash still holds the shot still.
 if(ending>0.f){
  blend(out.radiusScale,.80f,endingK);
  blend(out.heightBias,-.19f,endingK);
  blend(aimWeight,.95f,endingK);
  blend(out.speedScale,.90f,endingK);
  blend(out.azimuthLock,.97f,endingK);
  blend(out.driftAmp,.02f,endingK);
  blend(out.driftRate,.015f,endingK);
  blend(pitchFactor,1.02f,endingK);
  blend(rollFactor,.90f,endingK);
 }
 // Flash hold: pull back to radiusScale 1.05 and ease fast
 // (speedScale 1.30 = consumer's fastest bucket) while roll is
 // scaled to 0 below and driftRate to 0. driftAmp and
 // azimuthLock deliberately keep their pre-flash values: the
 // consumer's drift target is azimuth+driftAmp*sin(phase), so
 // freezing the phase (rate 0, consumer also holds its azimuth
 // state while flash>0) holds the camera still, whereas zeroing
 // driftAmp would swing it back to centre. Height/pitch targets
 // are unchanged, so as flash falls every value settles back to
 // the phase/ending shot it interrupted.
 if(flash>0.f){
  blend(out.radiusScale,1.05f,flashK);
  blend(out.speedScale,1.30f,flashK);
  out.driftRate*=1.f-flashK;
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
 // Beta9: flash levels the horizon (roll -> 0 at flash=1).
 out.roll=std::clamp((f.index%2?-1.f:1.f)*.085f*impact*rollFactor*
                     (1.f-flashK),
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
void publishEnvelopeBeat(uint64_t,uint64_t,float,uint64_t);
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
inline void publishEnvelopeBeat(uint64_t,uint64_t,float,uint64_t){}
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
