// Aurelis Lyra 1.9.9 Beta1 Special Environment smoke test (standalone).
// Build: g++ -std=c++20 -Wall -Wextra -Werror -O2
//   //   tests/special_environment_smoke.cpp -o /tmp/special_environment_smoke
#include "../src/SpecialScenes.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

using namespace lyra_special;

static int emittedQuads(int index, int tier, Variant variant = Variant::Normal,
                        float fade = 1.f, float phase = 1.f,
                        const EnvSettings* settings = nullptr,
                        float* maxDist = nullptr) {
  SceneParams p;
  p.index = index;
  p.time = 3.7f;
  p.beat = 0.8f;
  p.energy = 0.7f;
  p.fade = fade;
  p.phaseScale = phase;
  p.tier = tier;
  p.settings = settings ? *settings : defaultSettings(index);
  p.eye = {0, 1.6f, 0};
  p.anchor = {0, 0, 0};
  p.forward = {0, 0, 1};
  p.variant = variant;
  int count = 0;
  float far = 0;
  const SceneReport r = renderScene(
      p, [&](const std::array<Vec, 4>& pts, Color rgb,
             const std::array<float, 4>& alpha) {
        ++count;
        for (const Vec& v : pts) {
          assert(std::isfinite(v.x) && std::isfinite(v.y) &&
                 std::isfinite(v.z));
          far = std::max(far, lp::length(v - p.anchor));
        }
        for (float ch : rgb) assert(ch >= 0.f && ch <= 1.f);
        for (float a : alpha) assert(a >= 0.f && a <= 1.f);
      });
  assert(r.emitted == count);
  assert(r.emitted <= r.budget);
  assert(r.budget <= lp::quadCap(tier));
  if (maxDist) *maxDist = far;
  return count;
}

int main() {
  // ---- Catalog shape -----------------------------------------------------
  assert(kCount == 30);
  std::set<std::string> titles, envs;
  std::set<int> motifs;
  for (int i = 0; i < kCount; ++i) {
    titles.insert(std::string(kCatalog[size_t(i)].title));
    envs.insert(std::string(kCatalog[size_t(i)].environment));
    motifs.insert(int(sceneInfo(i).motif));
    // Every catalog song recognises itself with its credited artist.
    assert(matchSpecial(kCatalog[size_t(i)].title,
                        kCatalog[size_t(i)].artist) == i);
  }
  assert(titles.size() == 30 && envs.size() == 30 && motifs.size() == 30);

  // Distinct signature palettes (exact tuple + primary colour distance).
  for (int i = 0; i < kCount; ++i)
    for (int j = i + 1; j < kCount; ++j) {
      assert(sceneInfo(i).palette != sceneInfo(j).palette);
      const Color a = sceneInfo(i).palette[0], b = sceneInfo(j).palette[0];
      const float d = std::sqrt((a[0]-b[0])*(a[0]-b[0]) +
                                (a[1]-b[1])*(a[1]-b[1]) +
                                (a[2]-b[2])*(a[2]-b[2]));
      assert(d > 0.03f);
    }

  // ---- Recognition: tolerant variants ------------------------------------
  assert(matchSpecial("MOONLIGHT SONATA", "") == 0);              // cover
  assert(matchSpecial("Moonlight Sonata (Official Audio)", "Some Pianist") == 0);
  assert(matchSpecial("Ludwig van Beethoven - Moonlight Sonata", "") == 0);
  assert(matchSpecial("River Flows In You [Lyrics]", "Yiruma - Topic") == 1);
  assert(matchSpecial("Canon in D Major (Remastered 2024)", "") == 2);
  assert(matchSpecial("Interstellar Main Theme (Official Video)", "Hans Zimmer") == 3);
  assert(matchSpecial("He's a Pirate", "Cover Artist") == 4);     // apostrophe
  assert(matchSpecial("He’s a Pirate!", "") == 4);                // curly ’
  assert(matchSpecial("Fly Me To The Moon (feat. Count Basie)", "Frank Sinatra") == 6);
  assert(matchSpecial("David Bowie - Space Oddity (Official Video)", "") == 7);
  assert(matchSpecial("Bohemian Rhapsody (Official Video Remastered)", "Queen Official") == 8);
  assert(matchSpecial("Take On Me (Official 4K Video)", "a-ha") == 9);
  assert(matchSpecial("Blinding Lights", "The Weeknd") == 10);
  assert(matchSpecial("As It Was (Official Video)", "Harry Styles") == 12);
  assert(matchSpecial("Anti-Hero (Official Music Video)", "Taylor Swift") == 13);
  assert(matchSpecial("Someone Like You", "AdeleVEVO") == 16);
  assert(matchSpecial("Viva la Vida (Official Video)", "Coldplay") == 17);
  assert(matchSpecial("Believer", "Random Cover Band") == 20);    // cover
  assert(matchSpecial("Let It Go (From \"Frozen\")", "Idina Menzel") == 24);
  assert(matchSpecial("Under the Sea (From \"The Little Mermaid\")", "") == 25);
  assert(matchSpecial("A Whole New World (Aladdin's Theme)", "Peabo Bryson") == 26);
  assert(matchSpecial("We Don't Talk About Bruno (From \"Encanto\")",
                      "Encanto Cast") == 28);
  assert(matchSpecial("On My Way (Official Music Video)", "Alan Walker, Sabrina Carpenter") == 23);

  // ---- Recognition: generic titles require the artist ---------------------
  assert(matchSpecial("Perfect", "Ed Sheeran") == 15);
  assert(matchSpecial("Ed Sheeran - Perfect (Official Music Video)", "") == 15);
  assert(matchSpecial("Perfect", "Some Cover Singer") == -1);
  assert(matchSpecial("Perfect", "") == -1);
  assert(matchSpecial("Flowers", "Miley Cyrus") == 14);
  assert(matchSpecial("Flowers", "Lauren Spencer Smith") == -1);
  assert(matchSpecial("Golden", "HUNTR/X") == 29);
  assert(matchSpecial("Golden", "Harry Styles") == -1);
  assert(matchSpecial("Demons", "Imagine Dragons") == 19);
  assert(matchSpecial("Demons", "Doja Cat") == -1);
  assert(matchSpecial("Happier", "Marshmello") == 21);
  assert(matchSpecial("Happier", "Bastille") == 21);
  assert(matchSpecial("Happier", "Ed Sheeran") == -1);
  assert(matchSpecial("Faded", "Alan Walker") == 22);
  assert(matchSpecial("Faded", "Zhu") == -1);
  assert(matchSpecial("Experience", "Ludovico Einaudi") == 5);
  assert(matchSpecial("Experience", "Diana Ross") == -1);
  assert(matchSpecial("Remember Me", "Miguel") == 27);
  assert(matchSpecial("Remember Me", "Coco") == 27);
  assert(matchSpecial("Remember Me", "Blue Boy") == -1);

  // ---- Recognition: similar / partial titles never trigger ----------------
  assert(matchSpecial("Moonlight", "Beethoven") == -1);
  assert(matchSpecial("Perfect Day", "Ed Sheeran") == -1);
  assert(matchSpecial("Golden Hour", "HUNTR/X") == -1);
  assert(matchSpecial("Counting Star", "OneRepublic") == -1);
  assert(matchSpecial("River Flows", "Yiruma") == -1);
  assert(matchSpecial("Let It Go Away", "Idina Menzel") == -1);
  assert(matchSpecial("Bohemian Rhapsody Live At Wembley", "Queen") == -1);
  assert(matchSpecial("", "Queen") == -1);
  assert(matchSpecial("Some Other Song", "Queen") == -1);

  // ---- Settings: defaults, clamping, serialize roundtrip ------------------
  Settings s;
  for (int i = 0; i < kCount; ++i) {
    assert(s[i] == defaultSettings(i));
    for (int f = 0; f < kSettingFields; ++f) {
      const int v = getField(s[i], f);
      assert(v >= kSettingLows[size_t(f)] && v <= kSettingHighs[size_t(f)]);
    }
  }
  assert(serializeSettings(s) == "SPENV1");
  s[0].intensity = 150; s[0].color = 3; s[15].particleDensity = 0;
  s[29].speed = 200; s[29].distance = 50; s[7].beat = 0; s[7].size = 200;
  const std::string blob = serializeSettings(s);
  assert(parseSettings(blob) == s);
  // Tolerant parse: garbage / out-of-range / unknown version.
  assert(parseSettings("nonsense") == Settings{});
  assert(parseSettings("SPENV9;0:1,1,1,1,100,100,100") == Settings{});
  const Settings clamped = parseSettings("SPENV1;0:999,99,-5,100,1,999,100;99:1,1,1,1,100,100,100;bad");
  assert(clamped[0].intensity == 200 && clamped[0].color == 5);
  assert(clamped[0].speed == 0 && clamped[0].size == 25);  // Size low = WebUI 25
  assert(clamped[0].distance == 200);
  EnvSettings one;
  setField(one, 1, 42); assert(one.color == 5);
  setField(one, -1, 1); setField(one, 99, 1);  // ignored, no crash

  // ---- Phase --------------------------------------------------------------
  assert(phaseFor(0.02f, 0.2f, true) == Phase::Intro);
  assert(phaseFor(0.5f, 0.3f, true) == Phase::Verse);
  assert(phaseFor(0.5f, 0.9f, true) == Phase::Chorus);
  assert(phaseFor(0.95f, 0.9f, true) == Phase::Outro);
  assert(phaseFor(0.5f, 0.9f, false) == Phase::Intro);
  assert(phaseScale(Phase::Chorus) > phaseScale(Phase::Verse));
  assert(phaseScale(Phase::Verse) > phaseScale(Phase::Intro));

  // ---- State machine: force / restore / toggle / preview ------------------
  Controller ctl;
  assert(ctl.masterEnabled);                    // default ON
  assert(!ctl.forceOffOthers && ctl.shown == -1);
  ctl.onSong(8, true);                          // Bohemian Rhapsody starts
  assert(ctl.shown == 8 && ctl.forceOffOthers);
  auto toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].type == ToastEvent::Type::Activated);
  assert(toasts[0].index == 8 && !toasts[0].preview);
  for (int i = 0; i < 20; ++i) ctl.update(0.1f, 0.5f, 0.9f, true);
  assert(ctl.shownFade == 1.f && ctl.phase == Phase::Chorus);
  assert(ctl.phaseScaleSmooth > 1.f);
  ctl.onSong(8, true);                          // same song: no re-toast
  assert(ctl.takeToasts().empty());
  ctl.onSong(20, true);                         // direct song switch
  assert(ctl.shown == 20 && ctl.leaving == 8 && ctl.forceOffOthers);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].index == 20);
  for (int i = 0; i < 20; ++i) ctl.update(0.1f, 0.5f, 0.5f, true);
  assert(ctl.leaving == -1 && ctl.shownFade == 1.f);
  ctl.onSong(-1, true);                         // non-catalog song: restore
  assert(ctl.shown == -1 && !ctl.forceOffOthers && ctl.leaving == 20);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].type == ToastEvent::Type::Restored);
  assert(toasts[0].index == 20);
  ctl.onSong(-1, true);                         // already restored: silent
  assert(ctl.takeToasts().empty());

  // Master toggle off mid-song restores; back on re-activates the song.
  ctl.onSong(3, true);
  ctl.takeToasts();
  assert(ctl.forceOffOthers);
  ctl.setMaster(false);
  assert(!ctl.forceOffOthers && ctl.shown == -1);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].type == ToastEvent::Type::Restored);
  ctl.setMaster(true);
  assert(ctl.shown == 3 && ctl.forceOffOthers);
  ctl.takeToasts();

  // Preview overrides the song, works with master off, ends back to song.
  ctl.setPreview(24);
  assert(ctl.shown == 24 && ctl.forceOffOthers);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].preview && toasts[0].index == 24);
  ctl.setPreview(-1);
  assert(ctl.shown == 3 && ctl.forceOffOthers);
  ctl.takeToasts();
  ctl.setMaster(false);
  ctl.takeToasts();
  ctl.setPreview(0);
  assert(ctl.shown == 0 && ctl.forceOffOthers);
  ctl.takeToasts();
  ctl.setPreview(-1);
  assert(ctl.shown == -1 && !ctl.forceOffOthers);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].type == ToastEvent::Type::Restored);

  // Paused catalog song keeps its scene; playback stop restores.
  ctl.setMaster(true);
  ctl.onSong(6, false);
  assert(ctl.shown == 6 && ctl.forceOffOthers);
  ctl.takeToasts();
  ctl.onPlaybackStopped();
  assert(ctl.shown == -1 && !ctl.forceOffOthers);
  ctl.takeToasts();
  ctl.setPreview(99);                           // invalid preview ignored
  assert(ctl.preview == -1 && ctl.shown == -1);

  // ---- LowPoly3D primitives ----------------------------------------------
  {
    Builder b(Vec{0, 0, -10}, 1000);
    Transform id;
    b.box(id, {}, {2, 2, 2}, {1, 0, 0}, 1.f);
    const int boxQuads = int(b.quads.size());
    assert(boxQuads >= 1 && boxQuads < 6);      // backfaces culled
    b.clear();
    b.sphere(id, {}, 2.f, 16, 8, {0, 1, 0}, 1.f);
    assert(!b.quads.empty() && b.quads.size() < 16u * 8u);
    b.clear();
    b.ring(id, {}, 1.f, 2.f, 24, {0, 0, 1}, 1.f, true);
    assert(b.quads.size() == 24u);              // double-sided ring
    b.clear();
    b.piano(id, 4.f, {.1f, .1f, .1f}, {1, .8f, .3f}, 1.f, 2, .8f, .5f);
    assert(b.quads.size() > 30u);
    // Budget is a hard cap and sorting is far-to-near.
    Builder capped(Vec{0, 0, -10}, 10);
    capped.sphere(id, {}, 3.f, 36, 10, {1, 1, 1}, 1.f, true);
    assert(capped.quads.size() == 10u && capped.dropped > 0);
    int emitted = 0;
    float prevDepth = 1e30f;
    Builder sorted(Vec{0, 0, -10}, 1000);
    sorted.box(id.translated({0, 0, 8}), {}, {2, 2, 2}, {1, 1, 1}, 1.f, true);
    sorted.box(id.translated({0, 0, -4}), {}, {2, 2, 2}, {1, 1, 1}, 1.f, true);
    sorted.flush([&](const std::array<Vec, 4>& pts, Color,
                     const std::array<float, 4>&) {
      ++emitted;
      Vec centroid{};
      for (const Vec& v : pts) centroid = centroid + v;
      const float d = lp::length2(centroid * .25f - Vec{0, 0, -10});
      assert(d <= prevDepth + 1e-4f);
      prevDepth = d;
    });
    assert(emitted > 0);
    // Every solid primitive shows front faces and culls back faces.
    for (int prim = 0; prim < 4; ++prim) {
      Builder pb(Vec{4, 3, -10}, 1000);
      if (prim == 0) pb.cone(id, {}, 2.f, 4.f, 12, {1, 1, 1}, 1.f);
      if (prim == 1) pb.cylinder(id, {}, 2.f, 4.f, 12, {1, 1, 1}, 1.f);
      if (prim == 2) pb.prism(id, {}, {4, 3, 4}, {1, 1, 1}, 1.f);
      if (prim == 3) pb.disc(id, {}, 2.f, 12, {1, 1, 1}, 1.f);
      assert(pb.quads.size() >= 2u && pb.quads.size() < 40u);
    }
    // Transform: yaw + basis + scale compose.
    Transform tr;
    tr.pos = {10, 0, 0};
    tr.scale = {2, 2, 2};
    tr.yaw = lp::kPi / 2;
    const Vec p = tr.apply({1, 0, 0});
    assert(std::abs(p.x - 10.f) < .01f && std::abs(p.z + 2.f) < .01f);
  }

  // ---- Scenes: budgets for all 30 x tiers, visible at every tier ----------
  int totalLow = 0, totalUltra = 0;
  for (int i = 0; i < kCount; ++i) {
    int prev = -1;
    for (int tier = 0; tier < 4; ++tier) {
      const int n = emittedQuads(i, tier);
      assert(n >= 18);                          // never an empty scene
      assert(n <= lp::sceneQuadBudget(tier));
      assert(n >= prev - 4);                    // detail grows with tier
      prev = n;
      if (tier == 0) totalLow += n;
      if (tier == 3) totalUltra += n;
    }
    std::printf("scene %2d %-16s quads L/M/H/U = %d/%d/%d/%d\n", i,
                std::string(kCatalog[size_t(i)].environment).c_str(),
                emittedQuads(i, 0), emittedQuads(i, 1), emittedQuads(i, 2),
                emittedQuads(i, 3));
  }
  assert(totalUltra > totalLow * 2);

  // Fade 0 emits nothing; chorus phase emits at least intro detail.
  assert(emittedQuads(8, 2, Variant::Normal, 0.f) == 0);
  assert(emittedQuads(8, 2, Variant::Normal, 1.f, phaseScale(Phase::Chorus)) >=
         emittedQuads(8, 2, Variant::Normal, 1.f, phaseScale(Phase::Intro)));

  // Compact cave/underwater variant stays near the player.
  for (int i : {0, 3, 8, 13, 18, 24, 29}) {
    float normalFar = 0, caveFar = 0, waterFar = 0;
    emittedQuads(i, 2, Variant::Normal, 1.f, 1.f, nullptr, &normalFar);
    const int cave = emittedQuads(i, 2, Variant::Cave, 1.f, 1.f, nullptr,
                                  &caveFar);
    const int water = emittedQuads(i, 2, Variant::Underwater, 1.f, 1.f,
                                   nullptr, &waterFar);
    assert(cave >= 18 && water >= 18);
    assert(caveFar < normalFar && waterFar < normalFar);
    assert(caveFar < 16.f && waterFar < 16.f);
  }

  // Extreme settings still respect the budget.
  EnvSettings maxed{200, 5, 200, 200, 200, 200, 200};
  for (int i = 0; i < kCount; ++i)
    for (int tier = 0; tier < 4; ++tier)
      assert(emittedQuads(i, tier, Variant::Normal, 1.f, 1.16f, &maxed) <=
             lp::sceneQuadBudget(tier));
  EnvSettings muted{0, 0, 0, 0, 50, 50, 0};
  assert(emittedQuads(8, 2, Variant::Normal, 1.f, 1.f, &muted) == 0);

  // Crossfade budget override is honoured (parent halves both scenes).
  {
    SceneParams p;
    p.index = 25; p.tier = 3; p.time = 1.f; p.beat = 1.f;
    p.settings = defaultSettings(25);
    p.eye = {0, 1.6f, 0}; p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
    p.budgetOverride = lp::sceneQuadBudget(3) / 2;
    const SceneReport r = renderScene(p, [](const std::array<Vec, 4>&, Color,
                                            const std::array<float, 4>&) {});
    assert(r.emitted <= lp::sceneQuadBudget(3) / 2 && r.emitted > 100);
  }

  // Color variants change the palette but keep it valid.
  for (int c = 0; c <= 5; ++c) {
    const auto pal = paletteFor(8, c);
    for (const Color& col : pal)
      for (float ch : col) assert(ch >= 0.f && ch <= 1.f);
    if (c > 0) assert(pal != paletteFor(8, 0));
  }

  std::printf("special_environment_smoke: ALL PASS "
              "(avg quads low=%d ultra=%d)\n",
              totalLow / kCount, totalUltra / kCount);
  return 0;
}
