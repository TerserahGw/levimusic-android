// Aurelis Lyra 1.9.9 Beta22 cinematic special-focus smoke
// (Beta22: ordinary shots retuned aimPitch .20-.24 toward the
// Luxury World Transform sky/mega, azimuthOffset aligned to the
// mega bearing; Incursion shot untouched).
// (Beta9 Incursion Impact retained, per-scene shots added).
// Pure framing math from LyraCinematic.hpp (host stub build):
//  - ordinary special scenes (catalog 0..29) each own a distinct
//    shot from kSpecialSceneShots (radius/height/aim/lock/drift/
//    pitch/speed/azimuth offset) under the shared phase arc,
//    inside the Beta7 bounds (|aim|<=0.6, heightBias [0,0.40],
//    modest azimuthLock<=0.72, no roll), pairwise distinct in a
//    quantized tuple at every phase, and ignore the Beta9
//    progress/approach/flash/ending fields;
//  - Incursion gets the special AFK shot: camera azimuth behind the
//    player opposite the collision bearing with a slow bounded
//    drift, look-up aim toward the sky collision point (|aim|<=2.6,
//    mostly +Y), chorus push-in + impact roll (<=0.085), phase
//    choreography intro wide/loose/low-aim, verse drift with pitch
//    rising on approach, chorus push, bridge wide/slow, ending at
//    max lock / highest pitch / minimum radius, and a flash hold
//    (roll->0, radiusScale->1.05, drift frozen, then settle);
//  - bounds proof: azimuth vector-blend preserves orbit radius
//    exactly, specialClampShot enforces orbit<=5 and height
//    [-0.35,3.15], so the desired offset from the player focus is
//    <=sqrt(5^2+3.15^2)=5.91m; the consumer's existing
//    dist(native,desired)>9.8 exit check is unchanged on top.
// Build: g++ -std=c++20 -Wall -Wextra -Werror -O2
//   tests/cinematic_special_focus_smoke.cpp -o /tmp/cinematic_special_focus_smoke
#include "../src/LyraCinematic.hpp"
#include <cassert>
#include <cmath>

using namespace lyra_camera;

static constexpr float kPi = 3.14159265f;

static SpecialFocus focus(int phase, bool incursion = false,
                          float chorus = 0.f, float impact = 0.f) {
  SpecialFocus f;
  f.active = true;
  f.incursion = incursion;
  f.index = incursion ? 30 : 3;
  f.phase = phase;
  f.centerX = 100.f; f.centerY = 64.f; f.centerZ = -50.f;
  // Hero 38m along +Z from the centre (Incursion hero range).
  f.heroX = 100.f; f.heroY = 66.f; f.heroZ = -12.f;
  f.bearing = 0.f;
  f.heroDistance = 38.f;
  f.domainRadius = 72.f;
  f.chorus = chorus;
  f.impact = impact;
  if (incursion) {
    // Publisher formula: centre + bearing dir*55 + up 32.
    f.collisionX = f.centerX; f.collisionY = f.centerY + 32.f;
    f.collisionZ = f.centerZ + 55.f;
  } else {
    f.collisionX = f.heroX; f.collisionY = f.heroY;
    f.collisionZ = f.heroZ;
  }
  return f;
}

static float aimMag(const SpecialFraming& s) {
  return std::sqrt(s.aimX * s.aimX + s.aimY * s.aimY + s.aimZ * s.aimZ);
}
static float wrapDiff(float a, float b) {
  return std::abs(std::remainder(a - b, 2.f * kPi));
}
static bool near(float a, float b, float eps = .001f) {
  return std::abs(a - b) <= eps;
}
// Beta9 publisher fields on an Incursion focus.
static SpecialFocus impactFocus(int phase, float impact, float progress,
                                float approach, float flash,
                                float ending) {
  auto f = focus(phase, true, 0.f, impact);
  f.progress = progress; f.approach = approach;
  f.flash = flash; f.ending = ending;
  return f;
}

int main() {
  // Inactive / non-finite focus never steers the shot.
  assert(!specialFraming(SpecialFocus{}).active);
  { auto f = focus(2); f.heroX = NAN; assert(!specialFraming(f).active); }
  { auto f = focus(2); f.bearing = INFINITY;
    assert(!specialFraming(f).active); }
  publishSpecialFocus(focus(2, true, 0.f, 1.f));  // host stub: links
  publishSpecialFocus({});

  // --- Ordinary scenes: Beta10 per-scene shot (focus index 3,
  // Event Horizon: wide/low/look-up) under the shared phase arc.
  const auto intro = specialFraming(focus(0));
  const auto verse = specialFraming(focus(1));
  const auto chorus = specialFraming(focus(2, false, 1.f));
  const auto bridge = specialFraming(focus(3));
  const auto outro = specialFraming(focus(4));
  for (const auto* s : {&intro, &verse, &chorus, &bridge, &outro}) {
    assert(s->active && !s->incursion);
    assert(s->radiusScale >= .80f && s->radiusScale <= 1.12f);
    assert(s->heightBias >= 0.f && s->heightBias <= .40f);
    assert(aimMag(*s) <= .60001f);
    assert(s->aimZ > 0.f && std::abs(s->aimX) < .001f);
    // Modest per-scene azimuth lock + bounded drift + small pitch,
    // roll still Incursion-only even with a stray impact value.
    assert(s->azimuthLock >= .04f && s->azimuthLock <= .72f);
    assert(s->driftAmp > 0.f && s->driftAmp <= .45f);
    assert(s->driftRate > 0.f && s->driftRate <= .20f);
    assert(s->aimPitch >= -.06f && s->aimPitch <= .24f);
    assert(s->roll == 0.f);
    // Behind the player: azimuth = bearing(0)+pi+scene offset(-.12).
    assert(wrapDiff(s->azimuth, kPi - .12f) < .001f);
  }
  assert(verse.aimPitch > .15f);  // sky look-up scene
  assert(chorus.radiusScale < verse.radiusScale);
  assert(bridge.radiusScale > verse.radiusScale);
  assert(bridge.speedScale < verse.speedScale);
  assert(chorus.azimuthLock > verse.azimuthLock);
  assert(bridge.azimuthLock < verse.azimuthLock);
  assert(chorus.driftAmp < verse.driftAmp);
  assert(bridge.driftAmp > verse.driftAmp);
  // Stray impact does not steer an ordinary scene.
  assert(specialFraming(focus(2, false, 1.f, 1.f)).azimuthLock ==
         chorus.azimuthLock);
  assert(specialFraming(focus(2, false, 1.f, 1.f)).roll == 0.f);
  assert(specialFraming(focus(2, false, 0.f)).radiusScale >
         specialFraming(focus(2, false, 1.f)).radiusScale);

  // --- Incursion special shot, every phase.
  const auto iIntro = specialFraming(focus(0, true, 0.f, .08f));
  const auto iVerse = specialFraming(focus(1, true, 0.f, .18f));
  const auto iChorus = specialFraming(focus(2, true, 1.f, 1.f));
  const auto iBridge = specialFraming(focus(3, true, 0.f, .12f));
  const auto iOutro = specialFraming(focus(4, true, 0.f, .05f));
  for (const auto* s : {&iIntro, &iVerse, &iChorus, &iBridge, &iOutro}) {
    assert(s->active && s->incursion);
    assert(s->radiusScale >= .80f && s->radiusScale <= 1.12f);
    assert(s->heightBias >= -.20f && s->heightBias <= .40f);
    // Behind the player: collision bearing +Z (0), azimuth = pi,
    // i.e. camera offset dir (sin,cos) = (0,-1), facing +Z/up.
    assert(wrapDiff(s->collisionBearing, 0.f) < .001f);
    assert(wrapDiff(s->azimuth, kPi) < .001f);
    // Beta9 intro/bridge locks are deliberately loose (.60/.64).
    assert(s->azimuthLock >= .55f && s->azimuthLock <= .97f);
    // Slow bounded drift only.
    assert(s->driftAmp > 0.f && s->driftAmp <= .45f);
    assert(s->driftRate > 0.f && s->driftRate <= .20f);
    // Look UP: positive pitch target, aim offset mostly +Y and
    // along the collision bearing, magnitude beyond the old 0.6
    // bound but never past the Incursion 2.6 bound.
    assert(s->aimPitch > .10f && s->aimPitch <= .50f);
    assert(s->aimY > 1.f && s->aimZ > 0.f && std::abs(s->aimX) < .001f);
    assert(aimMag(*s) > .6f && aimMag(*s) <= 2.6001f);
    assert(std::abs(s->roll) <= .085f);
  }
  // Phase choreography: intro wide, verse calm, chorus push-in
  // low/tight/hardest look-up + roll, bridge widest/slowest/loose,
  // outro settles wide with roll/drift dying down.
  assert(iIntro.radiusScale > iVerse.radiusScale);
  assert(iChorus.radiusScale < iVerse.radiusScale);
  assert(iChorus.radiusScale < iIntro.radiusScale);
  assert(iBridge.radiusScale >= iIntro.radiusScale);
  assert(iBridge.speedScale < iVerse.speedScale);
  assert(iBridge.speedScale < iChorus.speedScale);
  assert(iBridge.azimuthLock < iVerse.azimuthLock);
  assert(iBridge.driftAmp > iVerse.driftAmp);
  assert(iChorus.azimuthLock > iVerse.azimuthLock);
  assert(iChorus.heightBias < iVerse.heightBias);
  assert(iChorus.aimPitch > iVerse.aimPitch);
  assert(iChorus.aimPitch > iIntro.aimPitch);
  assert(iVerse.aimPitch > iBridge.aimPitch);
  assert(std::abs(iChorus.roll) > std::abs(iVerse.roll));
  assert(std::abs(iChorus.roll) > .05f);
  assert(iOutro.radiusScale > iChorus.radiusScale);
  assert(std::abs(iOutro.roll) < std::abs(iVerse.roll));
  assert(iOutro.driftAmp < iVerse.driftAmp);
  // Impact deepens chorus push-in, look-up and roll monotonically.
  const auto iChorusCalm = specialFraming(focus(2, true, 0.f, 0.f));
  assert(iChorus.radiusScale < iChorusCalm.radiusScale);
  assert(iChorus.aimPitch > iChorusCalm.aimPitch);
  assert(std::abs(iChorus.roll) > std::abs(iChorusCalm.roll));
  assert(iChorusCalm.roll == 0.f);
  // Roll sign alternates by catalog index.
  { auto f = focus(2, true, 0.f, 1.f); f.index = 31;
    assert(specialFraming(f).roll < 0.f && iChorus.roll > 0.f); }

  // Actual lookAt pitch at nominal chorus geometry: camera behind
  // at radius 4*radiusScale, height .35+heightBias above focus,
  // aim = focus-desired + specialAim. Must look clearly up (>15
  // degrees) while staying below the collision elevation (~30).
  {
    const float r = 4.f * iChorus.radiusScale;
    const float h = .35f + iChorus.heightBias;
    const float aimHoriz = r + iChorus.aimZ;  // facing +Z
    const float aimY = -h + iChorus.aimY;
    const float pitch = std::atan2(aimY, aimHoriz);
    assert(pitch > .26f && pitch < .55f);
    assert(std::abs(pitch - iChorus.aimPitch) < .03f);
  }

  // Collision direction is honoured, not just the hero bearing:
  // collision along +X/up -> azimuth 3pi/2, aim pulls +X/up.
  { auto f = focus(1, true, 0.f, .18f);
    f.collisionX = f.centerX + 55.f; f.collisionZ = f.centerZ;
    const auto s = specialFraming(f);
    assert(wrapDiff(s.collisionBearing, kPi / 2.f) < .001f);
    assert(wrapDiff(s.azimuth, 3.f * kPi / 2.f) < .001f);
    assert(s.aimX > 0.f && std::abs(s.aimZ) < .001f && s.aimY > 1.f); }

  // Degenerate / non-finite collision falls back safely (hero, then
  // bearing), never NaN and never inactive.
  { auto f = focus(1, true, 0.f, .18f);
    f.collisionX = NAN; f.collisionY = INFINITY;
    const auto s = specialFraming(f);
    assert(s.active && std::isfinite(s.aimY) && aimMag(s) <= 2.6001f); }
  { auto f = focus(1, true, 0.f, .18f);
    f.heroX = f.centerX; f.heroZ = f.centerZ;  // hero on centre
    f.collisionX = f.centerX; f.collisionZ = f.centerZ;
    f.bearing = kPi / 2.f;
    const auto s = specialFraming(f);
    assert(s.active && s.aimX > 0.f && s.aimY > 1.f);
    assert(wrapDiff(s.azimuth, 3.f * kPi / 2.f) < .001f); }

  // Out-of-range phase/chorus/impact clamp instead of exploding.
  { const auto s = specialFraming(focus(99, true, 5.f, 5.f));
    assert(s.active && aimMag(s) <= 2.6001f);
    assert(std::abs(s.roll) <= .085f && s.impact == 1.f); }
  { const auto s = specialFraming(focus(-3, true, -2.f, -2.f));
    assert(s.active && s.radiusScale <= 1.12f && s.roll == 0.f); }

  // --- Beta9 Incursion Impact choreography.
  // Backward-compatible defaults: a Beta8 publisher (fields left
  // at 0) gets the phase shot with zero echoes.
  { const SpecialFocus d;
    assert(d.progress == 0.f && d.approach == 0.f);
    assert(d.flash == 0.f && d.ending == 0.f);
    const auto s = specialFraming(focus(1, true, 0.f, .18f));
    assert(s.progress == 0.f && s.approach == 0.f);
    assert(s.flash == 0.f && s.ending == 0.f); }
  // Intro: widest radius, loosest lock, lowest aim, slow ease;
  // progress tightens the reveal slightly.
  assert(iIntro.radiusScale >= 1.10f);
  assert(iIntro.azimuthLock < iVerse.azimuthLock);
  assert(iIntro.azimuthLock < iBridge.azimuthLock + .05f);
  assert(iIntro.aimPitch < iVerse.aimPitch);
  assert(iIntro.aimPitch < iBridge.aimPitch);
  assert(iIntro.speedScale < iVerse.speedScale);
  { const auto late = specialFraming(impactFocus(0, .08f, 1.f, 0, 0, 0));
    assert(late.radiusScale < iIntro.radiusScale);
    assert(late.azimuthLock > iIntro.azimuthLock);
    assert(late.aimPitch > iIntro.aimPitch);
    assert(late.progress == 1.f); }
  // Verse: drift stays alive while approach raises pitch and
  // tightens radius/lock monotonically.
  { const auto far = specialFraming(impactFocus(1, .18f, 0, 0, 0, 0));
    const auto mid = specialFraming(impactFocus(1, .18f, 0, .5f, 0, 0));
    const auto nearIn = specialFraming(impactFocus(1, .18f, 0, 1, 0, 0));
    assert(far.driftAmp > 0.f && far.driftRate > 0.f);
    assert(nearIn.driftAmp > 0.f && nearIn.driftRate > 0.f);
    assert(far.aimPitch < mid.aimPitch);
    assert(mid.aimPitch < nearIn.aimPitch);
    assert(nearIn.aimPitch > far.aimPitch + .10f);
    assert(far.radiusScale > mid.radiusScale);
    assert(mid.radiusScale > nearIn.radiusScale);
    assert(far.azimuthLock < mid.azimuthLock);
    assert(mid.azimuthLock < nearIn.azimuthLock);
    assert(nearIn.heightBias < far.heightBias);
    assert(nearIn.approach == 1.f);
    // Progress alone also lifts verse pitch a little (song arc).
    assert(specialFraming(impactFocus(1, .18f, 1, 0, 0, 0)).aimPitch >
           far.aimPitch); }
  // Chorus: tightest phase lock, push-in radius, full impact roll.
  assert(iChorus.azimuthLock >= .95f);
  assert(iChorus.radiusScale <= .89f);
  assert(near(std::abs(iChorus.roll), .085f));
  // Bridge: widest/slowest/loose breather.
  assert(iBridge.radiusScale >= 1.10f);
  assert(iBridge.speedScale <= .55f);
  assert(iBridge.azimuthLock < iVerse.azimuthLock);
  assert(iBridge.driftAmp > iVerse.driftAmp);
  assert(iBridge.driftRate < iVerse.driftRate);
  // Ending: max lock, highest pitch, minimum radius, drift dead,
  // from outro and (phase-independent) from chorus; partial
  // ending blends between the phase shot and the ending shot.
  { const auto end = specialFraming(impactFocus(4, 1, 1, 1, 0, 1));
    assert(near(end.azimuthLock, .97f));
    assert(near(end.radiusScale, .80f));
    assert(near(end.aimPitch, .50f));
    assert(end.aimPitch > iChorus.aimPitch);
    assert(end.radiusScale < iChorus.radiusScale);
    assert(end.heightBias < iChorus.heightBias);
    assert(end.driftAmp <= .03f && end.driftRate <= .02f);
    assert(end.ending == 1.f);
    const auto endChorus = specialFraming(impactFocus(2, 1, 1, 1, 0, 1));
    assert(near(endChorus.azimuthLock, .97f));
    assert(near(endChorus.radiusScale, .80f));
    assert(near(endChorus.aimPitch, .50f));
    const auto half = specialFraming(impactFocus(2, 1, 1, 1, 0, .5f));
    assert(half.radiusScale < iChorus.radiusScale);
    assert(half.radiusScale > end.radiusScale);
    assert(half.azimuthLock > iChorus.azimuthLock);
    assert(half.azimuthLock < end.azimuthLock);
    assert(half.aimPitch > iChorus.aimPitch);
    assert(half.aimPitch <= end.aimPitch); }
  // Flash hold: roll levels, radius pulls back to ~1.05, drift
  // freezes (rate 0, amplitude/lock/pitch targets unchanged so
  // the drift target does not swing), ease goes fastest; partial
  // flash interpolates and falling flash settles back.
  { const auto pre = iChorus;
    const auto held = specialFraming(impactFocus(2, 1, 0, 1, 1, 0));
    assert(held.roll == 0.f);
    assert(near(held.radiusScale, 1.05f));
    assert(held.driftRate == 0.f);
    assert(held.driftAmp == pre.driftAmp && held.driftAmp > 0.f);
    assert(held.azimuthLock == pre.azimuthLock);
    assert(held.aimPitch == pre.aimPitch);
    assert(held.heightBias == pre.heightBias);
    assert(held.speedScale > pre.speedScale);
    assert(held.flash == 1.f);
    const auto half = specialFraming(impactFocus(2, 1, 0, 1, .5f, 0));
    assert(near(half.roll, pre.roll * .5f));
    assert(half.radiusScale > pre.radiusScale);
    assert(half.radiusScale < held.radiusScale);
    assert(near(half.driftRate, pre.driftRate * .5f));
    const auto settling = specialFraming(impactFocus(2, 1, 0, 1, .25f, 0));
    assert(settling.radiusScale < half.radiusScale);
    assert(settling.radiusScale > pre.radiusScale);
    assert(std::abs(settling.roll) > std::abs(half.roll));
    // Flash over the ending shot still holds still, lock/pitch max.
    const auto endFlash = specialFraming(impactFocus(4, 1, 1, 1, 1, 1));
    assert(endFlash.roll == 0.f && near(endFlash.radiusScale, 1.05f));
    assert(endFlash.driftRate == 0.f);
    assert(near(endFlash.azimuthLock, .97f));
    assert(near(endFlash.aimPitch, .50f)); }
  // Non-Incursion ignores every Beta9 field: the Beta10 scene
  // shot is bit-identical with or without them, every phase.
  for (int phase = 0; phase <= 4; ++phase) {
    const auto base = specialFraming(focus(phase, false, .7f, 1.f));
    auto f = focus(phase, false, .7f, 1.f);
    f.progress = 1.f; f.approach = 1.f; f.flash = 1.f; f.ending = 1.f;
    const auto s = specialFraming(f);
    assert(s.radiusScale == base.radiusScale);
    assert(s.heightBias == base.heightBias);
    assert(s.aimX == base.aimX && s.aimY == base.aimY);
    assert(s.aimZ == base.aimZ && s.aimWeight == base.aimWeight);
    assert(s.speedScale == base.speedScale);
    assert(s.azimuthLock == base.azimuthLock);
    assert(s.driftAmp == base.driftAmp);
    assert(s.driftRate == base.driftRate);
    assert(s.aimPitch == base.aimPitch && s.roll == 0.f);
  }
  // Bounds over the whole Beta9 input grid, plus non-finite /
  // out-of-range Beta9 fields clamping instead of exploding.
  for (int phase = 0; phase <= 4; ++phase)
    for (float v : {0.f, .5f, 1.f}) {
      const auto s = specialFraming(
          impactFocus(phase, v, v, 1.f - v, v, 1.f - v));
      assert(s.active && s.incursion);
      assert(std::isfinite(s.radiusScale) && std::isfinite(s.aimY));
      assert(std::isfinite(s.roll) && std::isfinite(s.aimPitch));
      assert(s.radiusScale >= .80f && s.radiusScale <= 1.12f);
      assert(s.heightBias >= -.20f && s.heightBias <= .40f);
      assert(s.azimuthLock >= 0.f && s.azimuthLock <= .97f);
      assert(s.driftAmp >= 0.f && s.driftAmp <= .45f);
      assert(s.driftRate >= 0.f && s.driftRate <= .20f);
      assert(s.aimPitch >= 0.f && s.aimPitch <= .50f);
      assert(std::abs(s.roll) <= .085f);
      assert(aimMag(s) <= 2.6001f);
    }
  { auto f = impactFocus(2, 1, NAN, INFINITY, NAN, -5.f);
    const auto s = specialFraming(f);
    assert(s.active && std::isfinite(s.aimY) && std::isfinite(s.roll));
    assert(s.progress == 0.f && s.flash == 0.f && s.ending == 0.f);
    assert(s.approach == 0.f);  // non-finite reads as 0, not 1
    assert(near(std::abs(s.roll), .085f)); }  // flash NaN: no hold
  { const auto s = specialFraming(impactFocus(2, 1, 9, 9, 9, 9));
    assert(s.progress == 1.f && s.approach == 1.f);
    assert(s.flash == 1.f && s.ending == 1.f);
    assert(s.roll == 0.f && near(s.radiusScale, 1.05f)); }

  // --- Beta10 per-scene shots: table, distinctness, clamps.
  {
    // Table exposure: 0..29 present, Incursion/unknown absent.
    for (int i = 0; i < 30; ++i) assert(specialSceneShot(i));
    assert(!specialSceneShot(30) && !specialSceneShot(-1));
    assert(kSpecialSceneShots.size() == 30);
    for (const auto& shot : kSpecialSceneShots) {
      assert(shot.radiusScale >= .95f && shot.radiusScale <= 1.07f);
      assert(shot.heightBias >= .02f && shot.heightBias <= .28f);
      assert(shot.aimWeight >= .40f && shot.aimWeight <= .68f);
      assert(shot.azimuthLock >= .10f && shot.azimuthLock <= .60f);
      assert(shot.driftAmp >= .05f && shot.driftAmp <= .36f);
      assert(shot.driftRate >= .026f && shot.driftRate <= .095f);
      assert(shot.aimPitch >= .20f && shot.aimPitch <= .24f);  // Beta22
      assert(shot.speedScale >= .62f && shot.speedScale <= 1.08f);
      assert(std::abs(shot.azimuthOffset) <= .48f);
    }
    // Thematic spot checks (catalog order in SpecialEnvironment).
    const auto& piano = *specialSceneShot(0);   // Moonlight Piano
    const auto& aisle = *specialSceneShot(2);   // Wedding Aisle
    const auto& horizon = *specialSceneShot(3); // Event Horizon
    const auto& orbit = *specialSceneShot(6);   // Lunar Orbit
    const auto& stage = *specialSceneShot(8);   // Opera Stage
    const auto& highway = *specialSceneShot(10);// Neon Highway
    const auto& vault = *specialSceneShot(18);  // Star Vault
    const auto& carpet = *specialSceneShot(26); // Magic Carpet
    const auto& golden = *specialSceneShot(29); // Golden Stage
    assert(piano.azimuthLock < .20f && piano.speedScale < .75f);
    assert(aisle.azimuthLock > .55f && aisle.azimuthOffset == 0.f);
    assert(aisle.driftAmp <= .05f);
    assert(horizon.aimPitch >= .20f && horizon.heightBias <= .03f);
    assert(vault.aimPitch >= .20f && vault.heightBias <= .02f);
    assert(orbit.azimuthLock <= .10f && orbit.driftAmp >= .34f);
    assert(stage.azimuthLock > .55f && stage.aimWeight > .60f);
    assert(highway.azimuthLock > .45f && highway.speedScale > 1.f);
    assert(carpet.heightBias >= .28f && carpet.driftAmp > .30f);
    assert(golden.azimuthLock >= .60f && golden.aimWeight > .65f);

    const auto sceneFocus = [](int index, int phase, float chorusV) {
      auto f = focus(phase, index == 30, chorusV, .5f);
      f.index = index;
      if (index == 30) {  // publisher collision point, as focus()
        f.collisionX = f.centerX; f.collisionY = f.centerY + 32.f;
        f.collisionZ = f.centerZ + 55.f;
      }
      return f;
    };
    // Pairwise distinct quantized tuple for all 31 scenes at
    // every phase (chorus at full chorus value, worst clamping).
    const auto quantized = [](const SpecialFraming& s) {
      const auto q = [](float v, float scale) {
        return int(std::lround(v * scale));
      };
      return std::array<int, 9>{
          q(s.radiusScale, 50.f), q(s.heightBias, 50.f),
          q(s.aimWeight, 50.f), q(s.azimuthLock, 50.f),
          q(s.driftAmp, 50.f), q(s.driftRate, 250.f),
          q(s.aimPitch, 50.f), q(s.speedScale, 50.f),
          q(std::remainder(s.azimuth - kPi, 2.f * kPi), 25.f)};
    };
    for (int phase = 0; phase <= 4; ++phase) {
      std::array<std::array<int, 9>, 31> tuples;
      for (int i = 0; i < 31; ++i)
        tuples[size_t(i)] =
            quantized(specialFraming(sceneFocus(i, phase, 1.f)));
      for (int i = 0; i < 31; ++i)
        for (int j = i + 1; j < 31; ++j)
          assert(tuples[size_t(i)] != tuples[size_t(j)]);
    }
    // Clamps + phase arc for every ordinary scene, all phases,
    // chorus swept; verse framing equals the table baseline.
    for (int i = 0; i < 30; ++i) {
      const auto& shot = *specialSceneShot(i);
      const auto verseS = specialFraming(sceneFocus(i, 1, 0.f));
      assert(near(verseS.radiusScale, shot.radiusScale));
      assert(near(verseS.heightBias, shot.heightBias));
      assert(near(verseS.aimWeight, shot.aimWeight));
      assert(near(verseS.azimuthLock, shot.azimuthLock));
      assert(near(verseS.driftAmp, shot.driftAmp));
      assert(near(verseS.aimPitch, shot.aimPitch));
      assert(wrapDiff(verseS.azimuth,
                      kPi + shot.azimuthOffset) < .001f);
      const auto chorusS = specialFraming(sceneFocus(i, 2, 1.f));
      const auto bridgeS = specialFraming(sceneFocus(i, 3, 0.f));
      assert(chorusS.radiusScale < verseS.radiusScale);
      assert(bridgeS.radiusScale > verseS.radiusScale);
      assert(bridgeS.speedScale < verseS.speedScale);
      assert(chorusS.azimuthLock > verseS.azimuthLock);
      assert(bridgeS.azimuthLock < verseS.azimuthLock);
      assert(chorusS.driftAmp < verseS.driftAmp);
      assert(bridgeS.driftAmp > verseS.driftAmp);
      for (int phase = 0; phase <= 4; ++phase)
        for (float chorusV : {0.f, .5f, 1.f}) {
          const auto s = specialFraming(sceneFocus(i, phase, chorusV));
          assert(s.active && !s.incursion && s.roll == 0.f);
          assert(std::isfinite(s.radiusScale) && std::isfinite(s.aimY));
          assert(s.radiusScale >= .80f && s.radiusScale <= 1.12f);
          assert(s.heightBias >= 0.f && s.heightBias <= .40f);
          assert(s.aimWeight >= .20f && s.aimWeight <= .82f);
          assert(aimMag(s) <= .60001f);
          assert(s.azimuthLock >= .04f && s.azimuthLock <= .72f);
          assert(s.driftAmp >= 0.f && s.driftAmp <= .45f);
          assert(s.driftRate >= 0.f && s.driftRate <= .20f);
          assert(s.aimPitch >= -.06f && s.aimPitch <= .24f);
        }
    }
    // Unknown index: neutral Beta7 shot, no azimuth steering.
    for (int bad : {-1, 30, 99}) {
      auto f = focus(1); f.index = bad;
      const auto s = specialFraming(f);
      assert(s.active && !s.incursion);
      assert(s.azimuthLock == 0.f && s.driftAmp == 0.f);
      assert(s.driftRate == 0.f && s.roll == 0.f);
      assert(near(s.radiusScale, 1.02f) && near(s.heightBias, .05f));
      assert(aimMag(s) <= .60001f);
    }
    // Beta10 Incursion smoothing: slower drift, looser bridge,
    // harder chorus pitch, all still inside the Beta8 clamps.
    assert(iVerse.driftRate < .09f && iBridge.driftRate < .04f);
    assert(iBridge.azimuthLock <= .62f && iBridge.driftAmp >= .40f);
    assert(iChorus.aimPitch > .46f && iChorus.aimPitch < .50f);
    assert(iIntro.azimuthLock <= .58f);
  }

  // --- Bounds proof (consumer geometry, replicated exactly).
  // Azimuth vector-blend preserves orbit radius for any path angle,
  // lock and drift offset; then specialClampShot enforces orbit<=5,
  // height [-0.35,3.15]. Desired offset from focus therefore stays
  // <=sqrt(5^2+3.15^2)=5.91m < 9.8m translation bound (consumer
  // still exits if dist(native,desired)>9.8, unchanged).
  for (float lock : {0.f, .35f, .68f, .82f, .95f, .97f}) {
    for (float pathAngle = 0.f; pathAngle < 2.f * kPi; pathAngle += .37f) {
      for (float drift : {-.38f, 0.f, .38f}) {
        const float radius = 6.5f;  // pre-clamp worst case
        float x = radius * std::sin(pathAngle);
        float z = radius * std::cos(pathAngle);
        const float azimuth = kPi + drift;
        const float bx = (1.f - lock) * x / radius +
                         lock * std::sin(azimuth);
        const float bz = (1.f - lock) * z / radius +
                         lock * std::cos(azimuth);
        const float blend = std::hypot(bx, bz);
        assert(blend > .05f);
        x = radius * bx / blend; z = radius * bz / blend;
        assert(std::abs(std::hypot(x, z) - radius) < .001f);
        float y = 3.1f + .4f;
        specialClampShot(x, y, z);
        assert(std::hypot(x, z) <= 5.0001f);
        assert(y <= 3.15f && y >= -.35f);
        assert(std::sqrt(x * x + y * y + z * z) <= 5.92f);
        float x2 = -9.f, y2 = -4.f, z2 = 0.f;
        specialClampShot(x2, y2, z2);
        assert(std::hypot(x2, z2) <= 5.0001f && y2 == -.35f);
      }
    }
  }
  { float x = NAN, y = INFINITY, z = 1.f;
    specialClampShot(x, y, z);
    assert(std::isfinite(x) && std::isfinite(y) && std::isfinite(z)); }
}
