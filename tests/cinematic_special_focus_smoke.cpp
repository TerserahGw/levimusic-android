// Aurelis Lyra 1.9.9 Beta8 "Incursion" cinematic special-focus smoke.
// Pure framing math from LyraCinematic.hpp (host stub build):
//  - ordinary special scenes keep the Beta7 framing exactly
//    (phase push-in/calm/wide, |aim|<=0.6, no azimuth lock/roll);
//  - Incursion gets the special AFK shot: camera azimuth behind the
//    player opposite the collision bearing with a slow bounded
//    drift, look-up aim toward the sky collision point (|aim|<=2.6,
//    mostly +Y), chorus push-in + impact roll (<=0.085), phase
//    choreography intro wide / verse calm / chorus push / bridge
//    wide-slow / outro settle;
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

int main() {
  // Inactive / non-finite focus never steers the shot.
  assert(!specialFraming(SpecialFocus{}).active);
  { auto f = focus(2); f.heroX = NAN; assert(!specialFraming(f).active); }
  { auto f = focus(2); f.bearing = INFINITY;
    assert(!specialFraming(f).active); }
  publishSpecialFocus(focus(2, true, 0.f, 1.f));  // host stub: links
  publishSpecialFocus({});

  // --- Ordinary scenes: Beta7 framing unchanged, no special shot.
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
    // No azimuth lock, drift, look-up pitch or roll off Incursion,
    // even if a stray impact value is published.
    assert(s->azimuthLock == 0.f && s->driftAmp == 0.f);
    assert(s->aimPitch == 0.f && s->roll == 0.f);
  }
  assert(chorus.radiusScale < verse.radiusScale);
  assert(bridge.radiusScale > verse.radiusScale);
  assert(bridge.speedScale < verse.speedScale);
  assert(specialFraming(focus(2, false, 1.f, 1.f)).azimuthLock == 0.f);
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
    assert(s->azimuthLock >= .65f && s->azimuthLock <= .97f);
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
