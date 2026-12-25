// Aurelis Lyra 1.9.9 Beta7 "Incursion" cinematic special-focus smoke.
// Pure framing math from LyraCinematic.hpp (host stub build): phase
// framing (chorus push-in, verse calm, bridge wide/slow), Incursion
// hero-line aim, and the verified AFK shot bounds (orbit<=5, height
// [-0.35,3.15]) the consumer clamps to before its 9.8m check.
// Build: g++ -std=c++20 -Wall -Wextra -Werror -O2
//   tests/cinematic_special_focus_smoke.cpp -o /tmp/cinematic_special_focus_smoke
#include "../src/LyraCinematic.hpp"
#include <cassert>
#include <cmath>

using namespace lyra_camera;

static SpecialFocus focus(int phase, bool incursion = false,
                          float chorus = 0.f) {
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
  return f;
}

static float aimMag(const SpecialFraming& s) {
  return std::sqrt(s.aimX * s.aimX + s.aimY * s.aimY + s.aimZ * s.aimZ);
}

int main() {
  // Inactive / non-finite focus never steers the shot.
  assert(!specialFraming(SpecialFocus{}).active);
  { auto f = focus(2); f.heroX = NAN; assert(!specialFraming(f).active); }
  { auto f = focus(2); f.bearing = INFINITY;
    assert(!specialFraming(f).active); }
  publishSpecialFocus(focus(2, true));  // host stub: no-op, must link
  publishSpecialFocus({});

  const auto intro = specialFraming(focus(0));
  const auto verse = specialFraming(focus(1));
  const auto chorus = specialFraming(focus(2, false, 1.f));
  const auto bridge = specialFraming(focus(3));
  const auto outro = specialFraming(focus(4));
  for (const auto* s : {&intro, &verse, &chorus, &bridge, &outro}) {
    assert(s->active);
    assert(s->radiusScale >= .80f && s->radiusScale <= 1.12f);
    assert(s->heightBias >= 0.f && s->heightBias <= .40f);
    assert(aimMag(*s) <= .60001f);
    // Aim points along centre->hero (+Z here), never backwards.
    assert(s->aimZ > 0.f && std::abs(s->aimX) < .001f);
  }
  // Phase character: chorus pushes in hardest, verse stays calm,
  // bridge is widest/highest and slowest, intro/outro settle wide.
  assert(chorus.radiusScale < verse.radiusScale);
  assert(chorus.radiusScale < intro.radiusScale);
  assert(bridge.radiusScale > verse.radiusScale);
  assert(bridge.heightBias > verse.heightBias);
  assert(bridge.speedScale < verse.speedScale);
  assert(bridge.speedScale < chorus.speedScale);
  assert(verse.radiusScale > .95f && verse.radiusScale < 1.08f);
  assert(chorus.aimWeight > verse.aimWeight);
  // Chorus amount deepens the push-in monotonically.
  assert(specialFraming(focus(2, false, 1.f)).radiusScale <
         specialFraming(focus(2, false, 0.f)).radiusScale);

  // Incursion frames the hero line harder than a normal scene.
  const auto inc = specialFraming(focus(1, true));
  assert(inc.active && inc.incursion);
  assert(inc.aimWeight > verse.aimWeight);
  assert(aimMag(inc) > aimMag(verse));
  assert(inc.radiusScale < verse.radiusScale);
  assert(aimMag(specialFraming(focus(2, true, 1.f))) <= .60001f);

  // Hero on the centre falls back to the published bearing (+X).
  { auto f = focus(1, true);
    f.heroX = f.centerX; f.heroZ = f.centerZ; f.bearing = 1.5707963f;
    const auto s = specialFraming(f);
    assert(s.active && s.aimX > 0.f && std::abs(s.aimZ) < .001f); }

  // Out-of-range phase/chorus clamp instead of exploding.
  { const auto s = specialFraming(focus(99, true, 5.f));
    assert(s.active && aimMag(s) <= .60001f); }
  { const auto s = specialFraming(focus(-3, false, -2.f));
    assert(s.active && s.radiusScale <= 1.12f); }

  // Verified bounds clamp: orbit radius <=5, height [-0.35,3.15],
  // applied after any framing scale/bias the consumer adds.
  for (float scale : {.8f, 1.f, 1.12f}) {
    float x = 4.9f * scale, y = 3.1f + .4f, z = 4.9f * scale;
    specialClampShot(x, y, z);
    assert(std::hypot(x, z) <= 5.0001f);
    assert(y <= 3.15f && y >= -.35f);
    float x2 = -9.f, y2 = -4.f, z2 = 0.f;
    specialClampShot(x2, y2, z2);
    assert(std::hypot(x2, z2) <= 5.0001f && y2 == -.35f);
  }
  { float x = NAN, y = INFINITY, z = 1.f;
    specialClampShot(x, y, z);
    assert(std::isfinite(x) && std::isfinite(y) && std::isfinite(z)); }
}
