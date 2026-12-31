// Aurelis Lyra 1.9.10 Beta4 seamless-worlds smoke: bright-zone
// polarBearing azimuth, smoothed phase + continuous chorus01
// (ordinary only), cycleFade01 wrap floor, compact near fade,
// Incursion golden exact. Beta2 model-detail smoke: detail layer
// ~14% of world (sky22/mega35/detail14/ground17/atmo12, Low
// 30/32/12/14/12) with moving parts >0 for all 30 ordinary
// scenes x tiers x variants, sublayers sum to worldQuads,
// domain off zeroes detail/moving, moving fingerprint changes
// with time, Incursion golden exact. Beta1 "Surrounding World":
// scenes have NO inner floor/stepping/composition (exactly 0), the
// world (sky/horizon/mega/ground/atmosphere) is >=62% of emitted
// with chorus mega angular >=48 degrees, the motif is a far
// elevated monument, compact stays chamber-fit, fade 0 emits
// nothing, and Incursion golden counts/hash stay exact.
// (Beta22 Luxury World Transform sections updated to match.)
// shared world engine + 30-row descriptor table (sky/mega/ground
// sublayers, worldU timeline, world >=38% emitted Ultra / >=35%
// Low, fingerprint distinctness, Incursion golden counts + FNV
// geometry hash exact vs pre-Beta22). Beta10/Beta9 sections kept.
// Beta9: Incursion (song 31, The End Of The World / Sienna Spiro)
// is a sky event (Placement::SkyEvent), not a ground domain: two
// planets (peak radius 28/24) starting tiny/far from two directions,
// with progress, impact peaking at chorus/preview, planetQuads
// the large share of a <=3600 budget on every tier, and the domain
// inner floor / stepping stones / composition bypassed (zero).
// Cave/underwater is a compact scaled sky event. Stored
// distance/size ignored, cover colour excluded, master off blocks
// preview too. Other scenes' domain/budgets are unchanged.
// Beta7 added the pairing + Ultra lock this builds on.
// Beta5 "Pijakan" Special Environment smoke (standalone).
// Beta2: world-locked/follow/orbit anchor, lyric+instrument protection,
// alpha cap, Phase2 staging (intro/verse/chorus/bridge/outro), chorus
// moment, special-to-special transition glide, 9 global settings.
// Beta3: player-centred domain (floor/perimeter/sky/volume, gate/wave/
// footsteps), model pass, 88% budget split hero 40/domain 40/particle 20
// (264/792/1408/3168), and the 5 domain globals' render effect.
// Beta6: composition spread (quadrant occupancy/back share/focus
// gradient), per-quality untouched defaults 100/150/200/250 with
// user-set markers, sliders to 300, soft-compressed scaling, budget
// split hero/domain/particle 40/40/20 (Low 30/50/20).
// Beta5 "Pijakan": eye-offset auto-calibration (feet vs eye position
// both land the domain floor at the feet, third person keeps the last
// good offset), readable inner floor disc + stepping stones, uniform
// SceneInfo::baseY contract for all motifs, fast vertical follow
// in every anchor mode, locked camera bearing.
// Build: g++ -std=c++20 -Wall -Wextra -Werror -O2
//   //   tests/special_environment_smoke.cpp -o /tmp/special_environment_smoke
#include "../src/SpecialScenes.hpp"
#include "../src/AmbientEnvironment.hpp"
#include "../src/LyraCinematic.hpp"
#include <cstdint>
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
  if (isIncursion(index)) {
    // Always full Ultra cap, whatever tier the caller asked for,
    // and always a sky event bypassing the ground domain.
    assert(r.budget == kIncursionBudget && r.budget <= 3600);
    assert(r.qualityTier == 3);
    assert(r.incursion && r.motif == Motif::Incursion);
    assert(r.skyEvent && sceneInfo(index).placement ==
                             Placement::SkyEvent);
    assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0);
    assert(r.compositionQuads == 0);
    if (fade > 0.f) assert(r.planetQuads > 0 && r.planetSeparation > 0.f);
    assert(r.impact >= 0.f && r.impact <= 1.f);
    if (fade <= 0.f)  // 1.9.10 exact fade-0 early out: no build
      assert(r.emitted == 0 && r.planetRadius == 0.f);
    else if (variant == Variant::Normal)
      assert(r.planetRadius >= 27.f && r.planetRadius <= 29.f);
    else  // compact scaled cave/underwater planets
      assert(r.planetRadius > 0.f && r.planetRadius <= 26.f);
  } else {
    assert(!r.skyEvent && r.planetQuads == 0);
    assert(r.budget == lp::sceneQuadBudget(tier));  // 88% of ambient cap
    assert(r.budget == lp::quadCap(tier) * 88 / 100);
    static constexpr int kBeta3Budgets[4] = {264, 792, 1408, 3168};
    assert(r.budget == kBeta3Budgets[tier]);
    assert(r.qualityTier == tier && !r.incursion);
  }
  if (maxDist) *maxDist = far;
  return count;
}

int main() {
  // ---- Catalog shape -----------------------------------------------------
  assert(kCount == 31 && kIncursionIndex == 30);
  assert(isIncursion(30) && !isIncursion(29) && !isIncursion(-1));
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
  assert(titles.size() == 31 && envs.size() == 31 && motifs.size() == 31);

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
  // Beta30: dash form, "theme" decoration must not eat the title segment.
  assert(matchSpecial("Hans Zimmer - Interstellar Main Theme", "") == 3);
  assert(matchSpecial("Interstellar Main Theme - Hans Zimmer", "") == 3);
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
  // Beta7 Incursion: generic title, artist required, Avengers
  // "(From ...)" soundtrack variant handled.
  assert(kCatalog[30].generic);
  assert(matchSpecial("The End Of The World", "Sienna Spiro") == 30);
  assert(matchSpecial("The End of the World (From Avengers: Doomsday)",
                      "Sienna Spiro") == 30);
  assert(matchSpecial("Sienna Spiro - The End Of The World "
                      "(From \"Avengers: Doomsday\")", "") == 30);
  assert(matchSpecial("The End Of The World (Avengers: Doomsday)",
                      "Avengers") == 30);
  assert(matchSpecial("The End Of The World", "Someone Else") == -1);
  assert(matchSpecial("The End Of The World", "") == -1);
  assert(matchSpecial("End Of The World", "Sienna Spiro") == -1);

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
  s[30].intensity = 150; s[30].particleDensity = 200;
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
  // Beta30 crossfade reversal A->B->A keeps both fades (no pop).
  {
    Controller rev;
    rev.onSong(8, true);
    for (int i = 0; i < 20; ++i) rev.update(0.1f, 0.5f, 0.5f, true);
    rev.onSong(20, true);
    rev.update(0.1f, 0.5f, 0.5f, true);        // B fading in, A out
    const float aFade = rev.leavingFade, bFade = rev.shownFade;
    assert(rev.shown == 20 && rev.leaving == 8 && aFade > 0.f);
    rev.onSong(8, true);                       // back to A mid-fade
    assert(rev.shown == 8 && rev.leaving == 20);
    assert(rev.shownFade == aFade && rev.leavingFade == bFade);
  }
  // Beta30: future SPENV header is rejected, not misparsed as v1.
  assert(parseSettings("SPENV10;0:200,0,100,100,100,100,100")
             .env[0].intensity == defaultSettings(0).intensity);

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

  // Preview overrides the song and ends back to the song.
  ctl.setPreview(24);
  assert(ctl.shown == 24 && ctl.forceOffOthers);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].preview && toasts[0].index == 24);
  ctl.setPreview(-1);
  assert(ctl.shown == 3 && ctl.forceOffOthers);
  ctl.takeToasts();
  // Beta7: master off blocks preview too. Turning master off during
  // a preview ends it with one Restored toast naming the preview;
  // setPreview while off is not stored, and master back on returns
  // to the recognised song, never the stale preview.
  ctl.setPreview(30);
  assert(ctl.shown == 30 && ctl.target() == 30);
  ctl.takeToasts();
  ctl.setMaster(false);
  assert(ctl.shown == -1 && ctl.preview == -1 && ctl.target() == -1);
  assert(!ctl.forceOffOthers);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].type == ToastEvent::Type::Restored);
  assert(toasts[0].index == 30 && !toasts[0].preview);
  ctl.setPreview(0);
  assert(ctl.preview == -1 && ctl.shown == -1 && !ctl.forceOffOthers);
  assert(ctl.takeToasts().empty());  // blocked preview: silent
  ctl.setMaster(true);
  assert(ctl.shown == 3 && ctl.forceOffOthers);  // song, not preview
  ctl.takeToasts();
  ctl.setPreview(0);  // preview works again with master on
  assert(ctl.shown == 0 && ctl.forceOffOthers);
  ctl.takeToasts();
  ctl.setPreview(-1);
  assert(ctl.shown == 3 && ctl.forceOffOthers);
  ctl.takeToasts();
  ctl.setMaster(false);
  assert(ctl.shown == -1 && !ctl.forceOffOthers);
  toasts = ctl.takeToasts();
  assert(toasts.size() == 1 && toasts[0].type == ToastEvent::Type::Restored);
  assert(toasts[0].index == 3);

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

  // ---- Scenes: budgets for all 31 x tiers, visible at every tier ----------
  int totalLow = 0, totalUltra = 0;
  for (int i = 0; i < kCount; ++i) {
    int prev = -1;
    for (int tier = 0; tier < 4; ++tier) {
      const int n = emittedQuads(i, tier);
      assert(n >= 18);                          // never an empty scene
      assert(n <= (isIncursion(i) ? kIncursionBudget
                                  : lp::sceneQuadBudget(tier)));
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
  for (int i : {0, 3, 8, 13, 18, 24, 29, 30}) {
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
             (isIncursion(i) ? kIncursionBudget
                             : lp::sceneQuadBudget(tier)));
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

  // ---- Beta2: global settings defaults + clamping -------------------------
  {
    const GlobalSettings g;
    assert(g.anchorMode == 0 && g.followDistance == 18 && g.festivity == 100 &&
           g.glowLuxury == 100 && g.intro == 1 && g.chorusMoment == 1 &&
           g.floorReflection == 1 && g.coverColor == 1 && g.animSpeed == 100);
    // Beta3 domain globals: defaults + clamping (appended fields).
    assert(g.domain == 1 && g.domainRadius == 100 && g.heroDistance == 100 &&
           g.perimeterWave == 1 && g.footsteps == 1);
    assert(g.domainRadiusUserSet == 1 && g.heroDistanceUserSet == 1);
    GlobalSettings dg;
    dg.domain = 7; dg.domainRadius = 999; dg.heroDistance = 999;
    dg.perimeterWave = 3; dg.footsteps = 0;
    const GlobalSettings dhi = clampGlobal(dg);
    assert(dhi.domain == 1 && dhi.domainRadius == 300 &&
           dhi.heroDistance == 300 && dhi.perimeterWave == 1 &&
           dhi.footsteps == 0);
    dg.domain = 0; dg.domainRadius = 0; dg.heroDistance = 0;
    dg.perimeterWave = 0; dg.footsteps = 5;
    const GlobalSettings dlo = clampGlobal(dg);
    assert(dlo.domain == 0 && dlo.domainRadius == 50 &&
           dlo.heroDistance == 50 && dlo.perimeterWave == 0 &&
           dlo.footsteps == 1);
    const GlobalSettings hi = clampGlobal({9, 999, 999, 999, 7, -3, 2, 5, 999});
    assert(hi.anchorMode == 2 && hi.followDistance == 48 &&
           hi.festivity == 200 && hi.glowLuxury == 200 && hi.intro == 1 &&
           hi.chorusMoment == 1 && hi.floorReflection == 1 &&
           hi.coverColor == 1 && hi.animSpeed == 200);
    const GlobalSettings lo = clampGlobal({-1, 0, -5, -5, 0, 0, 0, 0, 0});
    assert(lo.anchorMode == 0 && lo.followDistance == 6 && lo.festivity == 0 &&
           lo.glowLuxury == 0 && lo.intro == 0 && lo.chorusMoment == 0 &&
           lo.floorReflection == 0 && lo.coverColor == 0 && lo.animSpeed == 25);
  }

  // ---- Beta2: Phase2 intro/verse/chorus/bridge/outro ----------------------
  assert(phase2For(0.02f, 0.2f, true) == Phase2::Intro);
  assert(phase2For(0.25f, 0.3f, true) == Phase2::Verse);
  assert(phase2For(0.50f, 0.9f, true) == Phase2::Chorus);
  assert(phase2For(0.50f, 0.5f, true) == Phase2::Chorus);  // preview-like
  assert(phase2For(0.64f, 0.4f, true) == Phase2::Bridge);  // energy dip
  assert(phase2For(0.95f, 0.9f, true) == Phase2::Outro);
  assert(phase2For(0.50f, 0.9f, false) == Phase2::Intro);  // not playing
  assert(phase2Scale(Phase2::Chorus) > phase2Scale(Phase2::Bridge));
  assert(phase2Scale(Phase2::Bridge) > phase2Scale(Phase2::Verse));
  assert(phase2Scale(Phase2::Verse) > phase2Scale(Phase2::Outro));
  assert(phase2Scale(Phase2::Outro) > phase2Scale(Phase2::Intro));
  assert(std::string(phase2Name(Phase2::Bridge)) == "bridge");

  // ---- Beta2: lyric + instrument protection curves ------------------------
  // (WorldLyrics3D feeds lyric AND instrument-panel cues through these.)
  using namespace lyra_ambient;
  assert(std::abs(specialLyricClearance(0.f, 1.f) - 0.18f) < 1e-6f);  // floor
  assert(specialLyricClearance(0.f, 1.f) < lyricClearance(0.f, 1.f));
  assert(specialLyricClearance(10.f, 1.f) == 1.f);
  assert(specialLyricClearance(0.f, 1.f, 0.f) == 1.f);  // no lyric, no dim
  assert(specialLyricClearance(0.7f, 1.f) == specialLyricClearance(0.f, 1.f));
  assert(specialLyricClearance(1.2f, 1.f) > specialLyricClearance(0.f, 1.f));
  assert(specialLyricClearance(2.f, 1.f) > specialLyricClearance(1.2f, 1.f));
  assert(std::abs(specialCenterDim(0.f, 0.f) - 0.22f) < 1e-6f);
  assert(specialCenterDim(2.f, 0.f) == 1.f);
  assert(specialCenterDim(0.3f, 0.f) > specialCenterDim(0.f, 0.f));
  assert(specialNearPlaneFade(0.f, 2.8f, 0.f) == 1.f);   // no overlap
  assert(std::abs(specialNearPlaneFade(0.f, 2.8f, 1.f) - 0.15f) < 1e-6f);
  assert(specialNearPlaneFade(2.8f, 2.8f, 1.f) == 1.f);  // at lyric plane
  assert(specialNearPlaneFade(6.f, 2.8f, 1.f) == 1.f);   // behind lyrics
  const float nearHalf = specialNearPlaneFade(0.f, 2.8f, 0.5f);
  assert(nearHalf > 0.15f && nearHalf < 1.f);

  // ---- Beta2: anchor locked / camera-free / follow / orbit ----------------
  auto anchorInput = [](int index, Vec player, Vec fwd, int mode) {
    AnchorState::Input in;
    in.index = index;
    in.player = player;
    // Feet convention: first-person camera 1.62 above view.position,
    // so the calibrated eye offset is ~0 and player == feet here.
    in.camera = {player.x, player.y + kEyeHeight, player.z};
    in.hasCamera = true;
    in.forward = fwd;
    in.dt = 0.1f;
    in.progress = 0.5f;
    in.energy = 0.9f;
    in.global.anchorMode = mode;
    return in;
  };
  {  // World-locked (default): camera turn/pitch + small move never drag it.
    AnchorState a;
    const auto first = a.update(anchorInput(8, {0, 0, 0}, {0, 0, 1}, 0));
    assert(first.playerDistance > 2.8f + 6.f);  // outside lyric plane
    AnchorState::Output out = first;
    for (int i = 0; i < 30; ++i)  // turn 90 deg, look up, strafe a little
      out = a.update(anchorInput(8, {3, 1, 2}, {1, 5, 0}, 0));
    assert(std::abs(out.pos.x-first.pos.x)<1e-4f && std::abs(out.pos.z-first.pos.z)<1e-4f);  // XZ camera-free lock
    assert(out.pos.y > first.pos.y + 0.5f);  // Beta4: Y follows player feet fast in World too
    assert(std::abs(out.fwd.y) < 1e-6f);              // horizontalised
    // Leaving the 18-block leash glides the lock, never snaps.
    for (int i = 0; i < 5; ++i)
      out = a.update(anchorInput(8, {40, 0, 0}, {0, 0, 1}, 0));
    assert(out.pos.x > first.pos.x + 0.5f && out.pos.x < 40.f);
    assert(out.dip >= 0.55f && out.dip <= 1.f);
  }
  {  // Follow: lagged chase ends ahead of the player's new facing.
    AnchorState a;
    a.update(anchorInput(8, {0, 0, 0}, {0, 0, 1}, 1));
    AnchorState::Output out;
    for (int i = 0; i < 100; ++i)
      out = a.update(anchorInput(8, {10, 0, 10}, {1, 0, 0}, 1));
    assert(out.pos.z > 10.f + 6.f);                    // Beta4: bearing locked, hero stays ahead in original +z
    assert(std::abs(out.pos.x - 10.f) < 4.f);          // lateral only, camera facing not followed
    assert(out.playerDistance > 2.8f + 6.f);
  }
  {  // Orbit: circles the player at a roughly constant ring distance.
    AnchorState a;
    const auto first = a.update(anchorInput(8, {0, 0, 0}, {0, 0, 1}, 2));
    AnchorState::Output out = first;
    for (int i = 0; i < 50; ++i)
      out = a.update(anchorInput(8, {0, 0, 0}, {0, 0, 1}, 2));
    assert(lp::length(out.pos - first.pos) > 1.f);     // actually moved
    assert(std::abs(out.playerDistance - first.playerDistance) < 2.5f);
    assert(std::abs(lp::length(out.fwd) - 1.f) < 1e-3f);
  }
  {  // Paused: anchor, intro and chorus all freeze.
    AnchorState a;
    auto in = anchorInput(8, {0, 0, 0}, {0, 0, 1}, 0);
    in.dt = 0.016f;
    const auto first = a.update(in);
    assert(first.intro < 0.1f);                        // intro reveal starts
    in.playing = false;
    in.player = {20, 5, 20};
    const auto held = a.update(in);
    assert(lp::length(held.pos - first.pos) < 1e-6f);
    assert(held.intro == first.intro && held.chorus == first.chorus);
    // Intro completes; intro setting off means full reveal immediately.
    in.playing = true;
    in.player = {0, 0, 0};
    AnchorState::Output out;
    for (int i = 0; i < 200; ++i) out = a.update(in);  // 3.2 s > 2.6 s reveal
    assert(out.intro == 1.f);
    AnchorState b;
    auto inB = anchorInput(8, {0, 0, 0}, {0, 0, 1}, 0);
    inB.global.intro = 0;
    assert(b.update(inB).intro == 1.f);
  }
  {  // Chorus moment: Beta10 smoothed envelope (tau 0.45s attack
     // toward a decaying target), gated by the setting. First
     // frame at dt=0.1 moves <0.2 (was instant ~0.93), peak ~0.57
     // arrives later, then it settles in chorus.
    auto runChorus = [&](int chorusMoment) {
      AnchorState a;
      auto in = anchorInput(8, {0, 0, 0}, {0, 0, 1}, 0);
      in.global.chorusMoment = chorusMoment;
      in.progress = 0.25f; in.energy = 0.3f;           // verse
      AnchorState::Output out;
      for (int i = 0; i < 25; ++i) out = a.update(in);
      assert(out.phase == Phase2::Verse && out.chorus == 0.f);
      in.progress = 0.5f; in.energy = 0.9f;            // enter chorus
      out = a.update(in);
      assert(out.phase == Phase2::Chorus);
      const float first = out.chorus;
      float peak = first;
      for (int i = 0; i < 30; ++i) {
        out = a.update(in);
        peak = std::max(peak, out.chorus);
      }
      assert(peak == 0.f || out.chorus < peak);  // settles in chorus
      return std::pair<float, float>(first, peak);
    };
    const auto chorusOn = runChorus(1);
    assert(chorusOn.first > 0.f && chorusOn.first < 0.2f);
    assert(chorusOn.second > 0.45f && chorusOn.second < 0.7f);
    assert(runChorus(0).second == 0.f);
  }
  {  // Special-to-special: glide from the old anchor with an alpha dip.
    AnchorState a;
    AnchorState::Output out;
    for (int i = 0; i < 30; ++i)
      out = a.update(anchorInput(8, {0, 0, 0}, {0, 0, 1}, 0));
    const Vec oldPos = out.pos;
    auto in = anchorInput(24, {0, 0, 0}, {0, 0, 1}, 0);
    in.dt = 0.016f;
    out = a.update(in);                                // first transition frame
    assert(out.dip < 0.65f);                           // re-anchor dip
    assert(lp::length(out.pos - oldPos) < 1.5f);       // glides, no snap
    assert(out.intro < 0.1f);                          // intro restarts
    for (int i = 0; i < 120; ++i) out = a.update(in);  // dip tau 1.1 s
    assert(out.dip > 0.95f);                           // dip recovered
    assert(out.playerDistance > 2.8f + 6.f);
  }

  // ---- Beta2: alpha cap + budget per quality, all 31 scenes ---------------
  {
    auto render = [](int index, int tier, GlobalSettings g,
                     EnvSettings set, bool cover = false) {
      SceneParams p;
      p.index = index; p.tier = tier; p.time = 3.7f; p.beat = 0.8f;
      p.energy = 0.9f; p.progress = 0.5f; p.settings = set; p.global = g;
      p.eye = {0, 1.6f, 0}; p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
      p.hasCover = cover; p.coverAccent = {1, 0, 0};
      double sum = 0;
      const SceneReport r = renderScene(
          p, [&](const std::array<Vec, 4>&, Color c,
                 const std::array<float, 4>& alpha) {
            for (float ch : c) sum += ch;
            for (float a : alpha) { sum += a; assert(a <= 1.f); }
          });
      assert(r.emitted <= r.budget);
      assert(r.budget == (isIncursion(index) ? kIncursionBudget
                                             : lp::sceneQuadBudget(tier)));
      assert(r.phase == Phase2::Chorus);
      return std::pair<SceneReport, double>(r, sum);
    };
    // Alpha cap: 0.82 * intensity (stateless: intro fully revealed).
    EnvSettings set = defaultSettings(8);
    set.intensity = 100;
    assert(std::abs(render(8, 2, {}, set).first.sceneAlpha - 0.82f) < 1e-4f);
    set.intensity = 50;
    assert(std::abs(render(8, 2, {}, set).first.sceneAlpha - 0.41f) < 1e-4f);
    set.intensity = 200;
    assert(render(8, 2, {}, set).first.sceneAlpha <= 1.f);
    // Every scene x quality respects budget even with luxury maxed.
    GlobalSettings maxed;
    maxed.festivity = 200; maxed.glowLuxury = 200; maxed.animSpeed = 200;
    for (int i = 0; i < kCount; ++i)
      for (int tier = 0; tier < 4; ++tier) {
        const auto r = render(i, tier, maxed, defaultSettings(i)).first;
        assert(r.emitted >= 18 &&
               r.emitted <= (isIncursion(i) ? kIncursionBudget
                                            : lp::sceneQuadBudget(tier)));
        assert(r.sceneAlpha <=
               std::min(1.f, 0.82f * float(defaultSettings(i).intensity) / 100.f) + 1e-4f);
      }
    // Crossfade sharing: two half budgets never exceed the full budget.
    for (int tier = 0; tier < 4; ++tier)
      assert(2 * (lp::sceneQuadBudget(tier) / 2) <= lp::sceneQuadBudget(tier));
    // Global settings actually change the render (Ultra, Opera Stage).
    const EnvSettings opera = defaultSettings(8);
    GlobalSettings g;
    const int base = render(8, 3, g, opera).first.emitted;
    g.festivity = 0;
    assert(render(8, 3, g, opera).first.emitted < base);
    g = {}; g.floorReflection = 0;
    // 1.9.10: reflection setting = ground-wash sheen strength
    // (alpha), so emitted count is unchanged but alpha sum drops.
    assert(render(8, 3, g, opera).second <
           render(8, 3, GlobalSettings{}, opera).second);
    g = {}; g.glowLuxury = 0;
    assert(render(8, 3, g, opera).first.emitted < base);
    g = {}; g.coverColor = 0;
    const double coverOff = render(8, 3, g, opera, true).second;
    g.coverColor = 1;
    assert(std::abs(render(8, 3, g, opera, true).second - coverOff) > 1.0);
    g = {}; g.animSpeed = 25;
    const double slow = render(8, 3, g, opera).second;
    g.animSpeed = 200;
    assert(std::abs(render(8, 3, g, opera).second - slow) > 0.5);
  }


  // ---- Beta3: Domain centred on the player --------------------------------
  {
    auto renderDomain = [](int index, int tier, GlobalSettings g,
                           Variant variant = Variant::Normal,
                           float progress = 0.5f, float energy = 0.9f) {
      SceneParams p;
      p.index = index; p.tier = tier; p.time = 3.7f; p.beat = 0.8f;
      p.energy = energy; p.progress = progress;
      p.settings = defaultSettings(index); p.global = g;
      p.eye = {10, 65.6f, -5};       // camera at the player
      p.anchor = {10, 64, -5};       // player origin (domain centre)
      p.forward = {0, 0, 1};
      p.variant = variant;
      const SceneReport r = renderScene(
          p, [](const std::array<Vec, 4>& pts, Color,
                const std::array<float, 4>& alpha) {
            for (const Vec& v : pts)
              assert(std::isfinite(v.x) && std::isfinite(v.y) &&
                     std::isfinite(v.z));
            for (float a : alpha) assert(a >= 0.f && a <= 1.f);
          });
      assert(r.emitted <= r.budget);
      static constexpr int kBeta3Budgets[4] = {264, 792, 1408, 3168};
      assert(r.budget == (isIncursion(index) ? kIncursionBudget
                                             : kBeta3Budgets[tier]));
      // 1.9.10 split: monument ~15% (Low 18%), world the rest
      // except particles; no floor/stepping/composition at all.
      assert(r.heroQuads >= 0 && r.domainQuads >= 0 && r.particleQuads >= 0);
      assert(r.heroQuads + r.domainQuads + r.particleQuads <= r.budget);
      if (!isIncursion(index))
        assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0 &&
               r.compositionQuads == 0 && r.compositionClusters == 0);
      if (g.domain && !isIncursion(index)) {
        const lp::BudgetSplit sp = lp::budgetSplit(r.budget);
        assert(r.heroQuads <= r.budget * 18 / 100 + 2);
        assert(r.monumentQuads == r.heroQuads);
        assert(r.worldQuads > r.domainQuads - r.atmosphereQuads - 40);
        assert(float(r.worldQuads) / float(r.emitted) >= .62f);
        assert(r.particleQuads <= sp.particle + 2);
      }
      return r;
    };
    const GlobalSettings on;  // domain on, radius/hero 100, wave+steps on
    // Centre == player origin (within follow tolerance), every tier/scene
    // sample; radius meets the per-tier scaled target and grows with tier.
    const float tierFloor[4] = {30.f, 35.f, 45.f, 60.f};  // world R
    for (int i : {0, 8, 18, 24, 29}) {
      float prevRadius = 0;
      for (int tier = 0; tier < 4; ++tier) {
        const SceneReport r = renderDomain(i, tier, on);
        const float dx = r.domainCenter.x - 10.f;
        const float dz = r.domainCenter.z - (-5.f);
        assert(std::sqrt(dx * dx + dz * dz) <= 1.f);   // centred on player
        assert(std::abs(r.domainCenter.y - 64.f) <= 2.f);
        assert(r.domainRadius >= tierFloor[tier]);     // scaled target
        assert(r.domainRadius >= prevRadius - 0.01f);  // never shrinks w/ tier
        assert(r.domainQuads > 0 && r.heroQuads > 0);  // domain really drawn
        prevRadius = r.domainRadius;
      }
    }
    // Radius setting scales the domain; hero distance moves the hero set.
    GlobalSettings g = on; g.domainRadius = 50;
    const float smallR = renderDomain(8, 2, g).domainRadius;
    g.domainRadius = 200;
    const float bigR = renderDomain(8, 2, g).domainRadius;
    assert(bigR > smallR * 1.35f);  // soft-compressed world scale
    g = on; g.heroDistance = 50;
    const float nearHero = renderDomain(8, 2, g).playerDistance;
    g.heroDistance = 150;
    assert(renderDomain(8, 2, g).playerDistance > nearHero);
    // Phase grow: chorus world is angularly larger than intro
    // (intro mega sits farther/smaller, then swells in).
    const float introAng =
        renderDomain(8, 2, on, Variant::Normal, 0.02f, 0.2f)
            .megaAngularDeg;
    const float chorusAng =
        renderDomain(8, 2, on, Variant::Normal, 0.5f, 0.9f)
            .megaAngularDeg;
    assert(chorusAng > introAng + 5.f);
    // Compact cave domain fits: smaller than normal, still present.
    const SceneReport cave = renderDomain(8, 2, on, Variant::Cave);
    assert(cave.domainQuads > 0);
    assert(cave.domainRadius < renderDomain(8, 2, on).domainRadius);
    assert(cave.domainRadius <= 12.f);
    // World off (domain toggle) = no world quads; the far elevated
    // monument remains, still with no floor/stepping/composition.
    g = on; g.domain = 0;
    const SceneReport off = renderDomain(8, 2, g);
    assert(off.domainQuads == 0 && off.worldQuads == 0 &&
           off.detailQuads == 0 && off.movingQuads == 0 &&
           off.worldRadius == 0.f && off.heroQuads > 0 &&
           off.emitted > 0 && off.innerFloorQuads == 0 &&
           off.monumentDistance > 10.f);
    // Lyric-protection invariant: domain on/off never changes the gains.
    using namespace lyra_ambient;
    assert(renderDomain(8, 2, on).sceneAlpha == off.sceneAlpha);
    assert(std::abs(specialLyricClearance(0.f, 1.f) - 0.18f) < 1e-6f);
    assert(std::abs(specialCenterDim(0.f, 0.f) - 0.22f) < 1e-6f);
    assert(std::abs(specialNearPlaneFade(0.f, 2.8f, 1.f) - 0.15f) < 1e-6f);
    // All 31 scenes x tiers respect the split with domain maxed.
    GlobalSettings maxed = on;
    maxed.domainRadius = 300; maxed.heroDistance = 300;
    maxed.festivity = 200; maxed.glowLuxury = 200;
    for (int i = 0; i < kCount; ++i)
      for (int tier = 0; tier < 4; ++tier) {
        const SceneReport r = renderDomain(i, tier, maxed);
        assert(r.emitted >= 18);
        if (isIncursion(i))  // sky event: no domain dressing at all
          assert(r.skyEvent && r.innerFloorQuads == 0 &&
                 r.steppingStoneQuads == 0 && r.compositionQuads == 0);
        else
          assert(r.domainQuads > 0);
      }
  }


  // ---- Beta5 "Pijakan": eye-offset calibration ---------------------------
  {
    // Unit: feet / eye / centre conventions all resolve to the feet.
    EyeOffsetCalibrator feetCal, eyeCal, centreCal;
    assert(feetCal.observe({0, 64, 0}, {0, 64 + kEyeHeight, 0}, 0.016f));
    assert(std::abs(feetCal.offset) < 1e-4f && feetCal.calibrated);
    assert(std::abs(feetCal.feet({0, 64, 0}).y - 64.f) < 1e-4f);
    assert(eyeCal.observe({0, 64 + kEyeHeight, 0},
                          {0, 64 + kEyeHeight, 0}, 0.016f));
    assert(std::abs(eyeCal.offset - kEyeHeight) < 1e-4f);
    assert(std::abs(eyeCal.feet({0, 64 + kEyeHeight, 0}).y - 64.f) < 1e-4f);
    assert(centreCal.observe({0, 64.9f, 0}, {0, 64 + kEyeHeight, 0},
                             0.016f));
    assert(std::abs(centreCal.feet({0, 64.9f, 0}).y - 64.f) < 1e-3f);
    // Clamp: camera below position / far above never leaves 0..1.62.
    EyeOffsetCalibrator clampCal;
    clampCal.observe({0, 64, 0}, {0, 63.5f, 0}, 0.016f);
    assert(clampCal.offset == kEyeHeight);
    EyeOffsetCalibrator clampCal2;
    clampCal2.observe({0, 64, 0}, {0, 66.1f, 0}, 0.016f);
    assert(clampCal2.offset == 0.f);
    // Third person (camera blocks away) never calibrates and keeps
    // the last good offset; uncalibrated default is the eye offset.
    EyeOffsetCalibrator tpCal;
    assert(tpCal.offset == kEyeHeight && !tpCal.calibrated);
    assert(!tpCal.observe({0, 65.62f, 0}, {0, 67.f, -4.f}, 0.016f));
    assert(tpCal.offset == kEyeHeight && !tpCal.calibrated);
    assert(!eyeCal.observe({0, 65.62f, 0}, {3.f, 66.f, -3.f}, 0.016f));
    assert(std::abs(eyeCal.offset - kEyeHeight) < 1e-4f);
    // Smoothing: after the first snap, a convention change glides
    // (tau 0.35) instead of snapping the floor.
    const float before = eyeCal.offset;
    assert(eyeCal.observe({0, 64, 0}, {0, 64 + kEyeHeight, 0}, 0.016f));
    assert(eyeCal.offset < before && eyeCal.offset > 1.4f);
    for (int i = 0; i < 200; ++i)
      eyeCal.observe({0, 64, 0}, {0, 64 + kEyeHeight, 0}, 0.016f);
    assert(eyeCal.offset < 0.01f);
    // Instant (stateless) offset follows the same rules.
    assert(std::abs(EyeOffsetCalibrator::instantOffset(
                        {0, 64, 0}, {0, 64 + kEyeHeight, 0})) < 1e-4f);
    assert(EyeOffsetCalibrator::instantOffset({0, 65.62f, 0},
                                              {0, 67.f, -4.f}) ==
           kEyeHeight);
  }
  {
    // Anchor: feet-convention and eye-convention players standing on
    // the same block (feet y=64) land the domain floor at y=64 in
    // every anchor mode; vertical follow is fast in every mode and
    // the bearing never follows the camera.
    for (int mode = 0; mode < 3; ++mode) {
      for (int convention = 0; convention < 2; ++convention) {
        const float posY = convention ? 64.f + kEyeHeight : 64.f;
        AnchorState a;
        auto in = anchorInput(8, {10, posY, -5}, {0, 0, 1}, mode);
        in.camera = {10, 64 + kEyeHeight, -5};  // first-person eye
        AnchorState::Output out;
        for (int i = 0; i < 30; ++i) out = a.update(in);
        assert(std::abs(out.domainCenter.y - 64.f) < 0.02f);
        assert(out.eyeCalibrated);
        assert(std::abs(out.eyeOffset -
                        (convention ? kEyeHeight : 0.f)) < 0.02f);
        // Jump/fly +3 blocks: floor follows fast (tau 0.15) in all
        // modes, camera now third-person (offset must be kept).
        in.player.y += 3.f;
        in.camera = {10, 64 + kEyeHeight + 3.f, -9.f};  // TP: ignored
        in.forward = {1, 0, 0};  // camera turns 90 degrees
        for (int i = 0; i < 30; ++i) out = a.update(in);
        assert(std::abs(out.domainCenter.y - 67.f) < 0.05f);
        assert(std::abs(out.eyeOffset -
                        (convention ? kEyeHeight : 0.f)) < 0.02f);
        if (mode != 2) {  // bearing locked: hero stays ahead in +z
          assert(out.pos.z > out.domainCenter.z + 5.f);
          assert(std::abs(out.fwd.x) < 0.05f && out.fwd.z > 0.95f);
        }
      }
    }
    // Stateless render: both conventions place the world centre on
    // the same feet plane; the monument floats far/elevated and
    // there is no footing at all.
    for (int convention = 0; convention < 2; ++convention) {
      SceneParams p;
      p.index = 23;  // Desert Road (Beta4 sank -0.32*scale)
      p.tier = 2; p.time = 3.7f; p.beat = 0.8f; p.energy = 0.9f;
      p.progress = 0.5f; p.settings = defaultSettings(23);
      p.eye = {10, 64 + kEyeHeight, -5};
      p.camera = p.eye; p.hasCamera = true;
      p.anchor = {10, convention ? 64.f + kEyeHeight : 64.f, -5};
      p.forward = {0, 0, 1};
      const SceneReport r = renderScene(
          p, [](const std::array<Vec, 4>&, Color,
                const std::array<float, 4>&) {});
      assert(std::abs(r.domainCenter.y - 64.f) < 0.02f);
      assert(r.heroBaseY > 65.f);  // elevated monument, no floor
      assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0 &&
             r.compositionQuads == 0);
      assert(r.worldQuads > 0 && r.atmosphereQuads > 0);
      assert(r.emitted <= r.budget);
    }
  }

  // ---- Beta5: baseY contract, all 31 motifs ------------------------------
  for (int i = 0; i < kCount; ++i) {
    const SceneInfo& info = sceneInfo(i);
    assert(info.baseY <= 0.f && info.baseY > -4.5f);
    const float above = heroBaseAboveFloor(i);
    if (heroGrounded(i))
      assert(std::abs(above) < 0.01f);   // base exactly on the floor
    else
      assert(above > 1.f);               // sky heroes hover, never sink
    // Rendered monument base floats above the feet plane at Low
    // and Ultra (authored baseY contract above stays as authored
    // geometry data; nothing stands on a floor any more).
    if (heroGrounded(i)) {
      for (int tier : {0, 3}) {
        SceneParams p;
        p.index = i; p.tier = tier; p.time = 3.7f; p.beat = 0.8f;
        p.energy = 0.9f; p.progress = 0.5f;
        p.settings = defaultSettings(i);
        p.eye = {0, kEyeHeight, 0}; p.camera = p.eye; p.hasCamera = true;
        p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
        const SceneReport r = renderScene(
            p, [](const std::array<Vec, 4>&, Color,
                  const std::array<float, 4>&) {});
        if (isIncursion(i)) {
          assert(r.skyEvent && r.innerFloorQuads == 0 &&
                 r.steppingStoneQuads == 0);
        } else {
          assert(std::abs(r.domainCenter.y) < 0.02f);
          assert(r.heroBaseY > r.domainCenter.y + 0.5f);
          assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0);
          assert(r.monumentDistance > 8.f);
        }
        assert(r.emitted <= (isIncursion(i) ? kIncursionBudget
                                            : lp::sceneQuadBudget(tier)));
        if (!isIncursion(i)) {
          const lp::BudgetSplit split = lp::budgetSplit(r.budget);
          assert(r.heroQuads <= r.budget * 18 / 100 + 2);
          assert(float(r.worldQuads) / float(r.emitted) >= .62f);
          assert(r.particleQuads <= split.particle + 2);
        }
      }
    }
  }
  // Surrounding-world layers present at every tier (stage +
  // surround): sky/mega/ground/atmosphere all drawn, world share
  // dominant, footing/composition exactly zero.
  for (int i : {8, 13, 14, 18, 25}) {
    for (int tier = 0; tier < 4; ++tier) {
      SceneParams p;
      p.index = i; p.tier = tier; p.time = 3.7f; p.beat = 0.8f;
      p.energy = 0.9f; p.progress = 0.5f;
      p.settings = defaultSettings(i);
      p.eye = {0, kEyeHeight, 0}; p.camera = p.eye; p.hasCamera = true;
      p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
      const SceneReport r = renderScene(
          p, [](const std::array<Vec, 4>&, Color,
                const std::array<float, 4>&) {});
      assert(r.skyQuads > 0 && r.megaQuads > 0 && r.groundQuads > 0 &&
             r.atmosphereQuads > 0);
      assert(r.detailQuads > 0 && r.movingQuads > 0 &&
             r.movingQuads <= r.detailQuads);
      assert(r.worldQuads == r.skyQuads + r.megaQuads +
                                 r.detailQuads + r.groundQuads +
                                 r.atmosphereQuads);
      assert(float(r.worldQuads) / float(r.emitted) >= .62f);
      assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0 &&
             r.compositionQuads == 0);
      assert(r.megaAngularDeg >= 48.f);
      if (tier == 3)
        std::printf("1.9.10 scene %2d world=%d (sky=%d mega=%d "
                    "detail=%d moving=%d ground=%d atmo=%d) "
                    "monument=%d particle=%d "
                    "total=%d/%d ang=%.1f R=%.1f\n",
                    i, r.worldQuads, r.skyQuads, r.megaQuads,
                    r.detailQuads, r.movingQuads, r.groundQuads,
                    r.atmosphereQuads, r.heroQuads,
                    r.particleQuads, r.emitted, r.budget,
                    r.megaAngularDeg, r.worldRadius);
    }
  }

  // ---- Beta6: per-quality defaults, markers, scaling, composition ----
  {
    // Untouched defaults step 50 per tier; explicit always wins.
    assert(qualityDefaultPct(0) == 100 && qualityDefaultPct(1) == 150 &&
           qualityDefaultPct(2) == 200 && qualityDefaultPct(3) == 250);
    GlobalSettings untouched;
    untouched.domainRadiusUserSet = 0;
    untouched.heroDistanceUserSet = 0;
    for (int tier = 0; tier < 4; ++tier) {
      assert(effectiveDomainRadiusPct(untouched, tier) ==
             100 + 50 * tier);
      assert(effectiveHeroDistancePct(untouched, tier) == 100 + 50 * tier);
    }
    GlobalSettings explicit100 = untouched;
    explicit100.domainRadius = 100;
    explicit100.domainRadiusUserSet = 1;
    assert(effectiveDomainRadiusPct(explicit100, 3) == 100);
    // Soft compression: monotonic, 300 still moves past 250, caps sane.
    assert(domainScaleForPct(50) < domainScaleForPct(100));
    assert(domainScaleForPct(250) < domainScaleForPct(300));
    assert(heroScaleForPct(250) < heroScaleForPct(300));
    assert(std::abs(domainScaleForPct(100) - 1.f) < 1e-6f);
    assert(heroOffset(8, Variant::Normal, 2.8f, 100, 300).z <=
           kHeroDistanceCap + 1e-4f);
    assert(heroOffset(8, Variant::Normal, 2.8f, 100, 300).z >
           heroOffset(8, Variant::Normal, 2.8f, 100, 150).z);
    assert(heroOffset(8, Variant::Normal, 2.8f, 100, 50).z >= 2.8f + 3.5f);

    auto renderB6 = [](int index, int tier, GlobalSettings g,
                       Variant variant = Variant::Normal) {
      SceneParams p;
      p.index = index; p.tier = tier; p.time = 3.7f; p.beat = 0.8f;
      p.energy = 0.9f; p.progress = 0.5f;
      p.settings = defaultSettings(index); p.global = g;
      p.eye = {0, kEyeHeight, 0}; p.camera = p.eye; p.hasCamera = true;
      p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
      p.variant = variant;
      const SceneReport r = renderScene(
          p, [](const std::array<Vec, 4>&, Color,
                const std::array<float, 4>&) {});
      assert(r.emitted <= r.budget &&
             r.qualityTier == (isIncursion(index) ? 3 : tier));
      return r;
    };
    // Untouched radius/hero grow with tier; report carries effective.
    float prevR = 0, prevHero = 0;
    for (int tier = 0; tier < 4; ++tier) {
      const SceneReport r = renderB6(8, tier, untouched);
      assert(r.effectiveDomainRadiusPct == 100 + 50 * tier);
      assert(r.effectiveHeroDistancePct == 100 + 50 * tier);
      // World sky radius grows with tier then saturates at the
      // fog-safe cap (~81.4, Incursion-class); monument keeps
      // moving out with the hero-distance default.
      assert(r.domainRadius >= prevR - 0.01f &&
             r.playerDistance > prevHero);
      assert(r.domainRadius <= 82.f);
      prevR = r.domainRadius; prevHero = r.playerDistance;
    }
    // Explicit 100 at Ultra stays the old Ultra size (user wins).
    const SceneReport expUltra = renderB6(8, 3, explicit100);
    assert(expUltra.effectiveDomainRadiusPct == 100);
    assert(expUltra.domainRadius < renderB6(8, 3, untouched).domainRadius);
    // 300 > 250 at Ultra for both radius and hero; cave stays compact.
    GlobalSettings max300;
    max300.domainRadius = 300; max300.heroDistance = 300;
    GlobalSettings at250;
    at250.domainRadius = 250; at250.heroDistance = 250;
    assert(renderB6(8, 3, max300).domainRadius >=
           renderB6(8, 3, at250).domainRadius - 0.01f);
    assert(renderB6(8, 3, max300).megaAngularDeg >
           renderB6(8, 3, at250).megaAngularDeg);
    assert(renderB6(8, 3, max300).playerDistance >
           renderB6(8, 3, at250).playerDistance);
    assert(renderB6(8, 3, max300, Variant::Cave).domainRadius <= 12.f);
    // No composition clusters any more: every ordinary scene x
    // tier is a surrounding world (world share dominant, mega
    // angular past the old 45-degree cap, monument elevated).
    for (int i = 0; i < kCount; ++i) {
      for (int tier = 0; tier < 4; ++tier) {
        const SceneReport r = renderB6(i, tier, untouched);
        if (isIncursion(i)) {
          assert(r.skyEvent && r.compositionQuads == 0 &&
                 r.compositionClusters == 0 &&
                 r.innerFloorQuads == 0 && r.steppingStoneQuads == 0);
          continue;
        }
        assert(r.compositionQuads == 0 && r.compositionClusters == 0 &&
               r.innerFloorQuads == 0 && r.steppingStoneQuads == 0);
        assert(float(r.worldQuads) / float(r.emitted) >= .62f);
        assert(r.megaAngularDeg >= 48.f);
        assert(std::abs(r.domainCenter.y) < 0.02f);
        assert(r.heroBaseY > r.domainCenter.y + 0.5f);
      }
    }
    std::printf("beta6 untouched R/hero by tier:");
    for (int tier = 0; tier < 4; ++tier) {
      const SceneReport r = renderB6(8, tier, untouched);
      std::printf(" t%d=%.1f/%.1f", tier, r.domainRadius,
                  r.playerDistance);
    }
    std::printf("\n");
  }


  // ---- Beta8: Incursion sky event, two planets ---------------------------
  {
    auto renderInc = [](int tier, Variant variant = Variant::Normal,
                        float progress = 0.5f, float energy = 0.9f,
                        GlobalSettings g = GlobalSettings{},
                        const EnvSettings* set = nullptr,
                        int budgetOverride = -1, bool preview = false,
                        bool cover = false, double* sumOut = nullptr,
                        float durationSec = 0.f) {
      SceneParams p;
      p.index = kIncursionIndex; p.tier = tier; p.time = 3.7f;
      p.beat = 0.8f; p.energy = energy; p.progress = progress;
      p.durationSec = durationSec;
      p.settings = set ? *set : defaultSettings(kIncursionIndex);
      p.global = g; p.variant = variant;
      p.budgetOverride = budgetOverride; p.preview = preview;
      p.hasCover = cover; p.coverAccent = {1, 0, 0};
      p.eye = {0, kEyeHeight, 0}; p.camera = p.eye; p.hasCamera = true;
      p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
      double sum = 0;
      const SceneReport r = renderScene(
          p, [&](const std::array<Vec, 4>& pts, Color c,
                 const std::array<float, 4>& alpha) {
            for (const Vec& v : pts)
              assert(std::isfinite(v.x) && std::isfinite(v.y) &&
                     std::isfinite(v.z));
            for (float ch : c) { sum += ch; assert(ch >= 0.f && ch <= 1.f); }
            for (float a : alpha) { sum += a; assert(a >= 0.f && a <= 1.f); }
          });
      if (sumOut) *sumOut = sum;
      assert(r.incursion && r.motif == Motif::Incursion);
      assert(r.skyEvent);  // Beta8: sky event, never a ground domain
      assert(sceneInfo(kIncursionIndex).placement ==
             Placement::SkyEvent);
      assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0);
      assert(r.compositionQuads == 0 && r.compositionClusters == 0);
      assert(r.qualityTier == 3);  // effective tier, any caller tier
      assert(r.budget <= 3600 && r.emitted <= r.budget);
      assert(r.planetQuads > 0 && r.skyQuads >= 0 &&
             r.impactQuads >= 0 && r.surroundingsQuads >= 0);
      assert(r.planetQuads + r.skyQuads + r.impactQuads +
                 r.surroundingsQuads <=
             r.budget);
      assert(r.planetSeparation > 0.f);
      assert(r.impact >= 0.f && r.impact <= 1.f);
      return r;
    };
    // Every caller tier gets the same locked sky event: budget 3600,
    // planet radius 18-26, planets the large share of the quads.
    for (int tier = 0; tier < 4; ++tier) {
      const SceneReport r = renderInc(tier);
      assert(r.budget == 3600 && r.emitted > 2000 && r.emitted <= 3600);
      assert(r.planetRadius >= 27.f && r.planetRadius <= 29.f);
      assert(r.planetQuads * 20 >= r.emitted * 7);  // >=35% planets
      assert(r.planetQuads > r.skyQuads &&
             r.planetQuads > r.impactQuads &&
             r.planetQuads > r.surroundingsQuads);
      assert(r.phase == Phase2::Chorus);
      // Lyric-protection alpha cap preserved (0.82 * intensity).
      assert(std::abs(r.sceneAlpha -
                      0.82f * float(defaultSettings(30).intensity) /
                          100.f) < 1e-4f);
    }
    // Preview shows the collision at peak impact, full-size planets.
    const SceneReport chorus = renderInc(0, Variant::Normal, 0.5f, 0.9f);
    const SceneReport preview = renderInc(0, Variant::Normal, 0.5f, 0.9f,
                                          {}, nullptr, -1, true);
    assert(preview.budget == 3600 && preview.skyEvent);
    assert(preview.planetRadius >= 27.f && preview.planetRadius <= 29.f);
    assert(preview.impact >= chorus.impact - 1e-4f);
    assert(preview.planetQuads > 0);
    // Crossfade budgetOverride respected, capped at 3600.
    const SceneReport half = renderInc(0, Variant::Normal, 0.5f, 0.9f,
                                       {}, nullptr, 1800);
    assert(half.budget == 1800 && half.emitted <= 1800 &&
           half.emitted > 500 && half.qualityTier == 3 &&
           half.planetQuads > 0);
    assert(renderInc(0, Variant::Normal, 0.5f, 0.9f, {}, nullptr, 9999)
               .budget == 3600);
    // Stored distance/size ignored (not mutated): planet geometry is
    // identical with tiny stored values, never thin/domain-scaled.
    GlobalSettings tiny;
    tiny.domainRadius = 50; tiny.heroDistance = 50; tiny.festivity = 0;
    EnvSettings shrunk = defaultSettings(30);
    shrunk.size = 25; shrunk.distance = 50; shrunk.particleDensity = 0;
    const SceneReport locked = renderInc(0, Variant::Normal, 0.5f, 0.9f,
                                         tiny, &shrunk);
    assert(std::abs(locked.planetRadius - chorus.planetRadius) < 1e-4f);
    assert(std::abs(locked.planetSeparation -
                    chorus.planetSeparation) < 1e-4f);
    assert(std::abs(locked.impact - chorus.impact) < 1e-4f);
    assert(locked.emitted > 2000);
    assert(tiny.domainRadius == 50 && tiny.heroDistance == 50 &&
           tiny.festivity == 0);
    assert(shrunk.size == 25 && shrunk.distance == 50 &&
           shrunk.particleDensity == 0);
    // Domain toggle/radius globals cannot resurrect a ground domain.
    GlobalSettings domOff;
    domOff.domain = 0; domOff.domainRadius = 300;
    const SceneReport noDom = renderInc(0, Variant::Normal, 0.5f, 0.9f,
                                        domOff);
    assert(noDom.skyEvent && noDom.innerFloorQuads == 0 &&
           noDom.steppingStoneQuads == 0 && noDom.compositionQuads == 0);
    // Cover colour excluded: identical render with/without cover.
    double sumPlain = 0, sumCover = 0;
    renderInc(0, Variant::Normal, 0.5f, 0.9f, {}, nullptr, -1, false,
              false, &sumPlain);
    renderInc(0, Variant::Normal, 0.5f, 0.9f, {}, nullptr, -1, false,
              true, &sumCover);
    assert(std::abs(sumPlain - sumCover) < 1e-6);
    // Intensity respected through the alpha cap.
    EnvSettings half2 = defaultSettings(30);
    half2.intensity = 50;
    assert(std::abs(renderInc(0, Variant::Normal, 0.5f, 0.9f, {}, &half2)
                        .sceneAlpha -
                    0.41f) < 1e-4f);
    // Compact cave/underwater: same tier/budget, scaled-down planets.
    const SceneReport normal = renderInc(0);
    for (Variant v : {Variant::Cave, Variant::Underwater}) {
      const SceneReport r = renderInc(0, v);
      assert(r.budget == 3600 && r.qualityTier == 3 && r.skyEvent);
      assert(r.emitted <= 3600 && r.planetQuads > 0);
      assert(r.planetRadius > 0.f &&
             r.planetRadius < normal.planetRadius);
      assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0 &&
             r.compositionQuads == 0);
    }
    // Approach: separation strictly decreases with song progress.
    const SceneReport intro = renderInc(0, Variant::Normal, 0.02f, 0.2f);
    const SceneReport verse = renderInc(0, Variant::Normal, 0.25f, 0.3f);
    const SceneReport bridge = renderInc(0, Variant::Normal, 0.64f, 0.4f);
    const SceneReport outro = renderInc(0, Variant::Normal, 0.95f, 0.9f);
    assert(intro.phase == Phase2::Intro && verse.phase == Phase2::Verse);
    assert(chorus.phase == Phase2::Chorus);
    assert(bridge.phase == Phase2::Bridge && outro.phase == Phase2::Outro);
    assert(intro.planetSeparation > verse.planetSeparation);
    assert(verse.planetSeparation > chorus.planetSeparation);
    assert(chorus.planetSeparation > bridge.planetSeparation);
    assert(bridge.planetSeparation > outro.planetSeparation);
    for (const SceneReport* r :
         {&intro, &verse, &chorus, &bridge, &outro})
      assert(r->planetRadius >= 27.f && r->planetRadius <= 29.f);
    // Beta9 timeline: tiny/far intro growing exponentially to a
    // huge chorus, from two asymmetric directions.
    const SceneReport start = renderInc(0, Variant::Normal, 0.f, 0.2f);
    const SceneReport early = renderInc(0, Variant::Normal, 0.10f, 0.3f);
    assert(start.angularDiameter > 2.f && start.angularDiameter < 8.f);
    assert(early.angularDiameter > start.angularDiameter);
    assert(verse.angularDiameter > early.angularDiameter);
    assert(chorus.angularDiameter > 48.f);
    assert(start.approach < 0.05f && chorus.approach > 0.95f);
    // A arrives left-top descending, B right-bottom rising.
    assert(start.planetCentreA.x < 0.f && start.planetCentreB.x > 0.f);
    assert(start.planetCentreA.y > start.planetCentreB.y);
    assert(chorus.planetCentreA.y < start.planetCentreA.y);
    assert(chorus.planetCentreB.y > start.planetCentreB.y);
    assert(start.flash == 0.f && chorus.flash == 0.f);
    assert(start.fracture == 0.f && chorus.fracture < 0.05f);
    // Ending: wreck approaches the player, fracture high, flashbang
    // only at the very end, clean at p=1.
    const SceneReport ending = renderInc(0, Variant::Normal, 0.96f, 0.9f);
    const SceneReport flashR = renderInc(0, Variant::Normal, 0.990f, 0.9f);
    const SceneReport done = renderInc(0, Variant::Normal, 1.f, 0.9f);
    assert(ending.ending > 0.5f && ending.fracture > 0.55f);
    assert(ending.endingDistance < chorus.endingDistance);
    assert(ending.angularDiameter > chorus.angularDiameter);
    assert(flashR.flash > 0.8f && flashR.endingDistance < 45.f);
    assert(done.flash < 0.05f);
    // Fixed-duration flash: 170 s song, peak ~0.35 s before end,
    // nothing 3 s before end (no strobe, short envelope).
    assert(renderInc(0, Variant::Normal, 1.f - 3.f / 170.f, 0.9f,
                     {}, nullptr, -1, false, false, nullptr, 170.f)
               .flash == 0.f);
    assert(renderInc(0, Variant::Normal, 1.f - 0.35f / 170.f, 0.9f,
                     {}, nullptr, -1, false, false, nullptr, 170.f)
               .flash > 0.8f);
    // Impact peaks at chorus (preview asserted above), not intro/outro.
    assert(chorus.impact > intro.impact);
    assert(chorus.impact > verse.impact);
    assert(chorus.impact >= bridge.impact - 1e-4f);
    assert(chorus.impact > outro.impact);
    assert(chorus.impactQuads > 0);
    std::printf("beta9 incursion impact planetR=%.1f sep "
                "intro/verse/chorus/bridge/outro = %.1f/%.1f/%.1f/%.1f/"
                "%.1f impact chorus=%.2f planetQuads=%d emitted=%d/%d\n",
                chorus.planetRadius, intro.planetSeparation,
                verse.planetSeparation, chorus.planetSeparation,
                bridge.planetSeparation, outro.planetSeparation,
                chorus.impact, chorus.planetQuads, chorus.emitted,
                chorus.budget);
    // Other scenes unchanged: tier/budget/domain still follow caller.
    assert(emittedQuads(8, 0) <= 264 && emittedQuads(29, 0) <= 264);
    assert(emittedQuads(8, 3) <= 3168);
    // Fade 0 still emits nothing for Incursion.
    assert(emittedQuads(30, 0, Variant::Normal, 0.f) == 0);
  }

  // ---- Beta10: signature worlds + Incursion without lines ----
  {
    GlobalSettings g;
    auto render10 = [&](int index, int tier) {
      SceneParams p;
      p.index = index; p.tier = tier; p.time = 3.7f; p.beat = 0.8f;
      p.energy = 0.9f; p.progress = 0.5f;
      p.settings = defaultSettings(index); p.global = g;
      p.eye = {0, kEyeHeight, 0}; p.camera = p.eye; p.hasCamera = true;
      p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
      return renderScene(p, [](const std::array<Vec, 4>&, Color,
                                const std::array<float, 4>&) {});
    };
    // Every ordinary scene: own signature kind, real world quads
    // at every tier, inside budget, no composition clusters.
    bool seenKind[30] = {};
    int sigUltraMin = 1 << 30, sigUltraMax = 0;
    for (int i = 0; i < 30; ++i) {
      for (int tier = 0; tier < 4; ++tier) {
        const SceneReport r = render10(i, tier);
        assert(r.signatureKind == i);
        assert(r.signatureQuads > 0);
        assert(r.emitted <= r.budget);
        assert(r.compositionClusters == 0 && r.compositionQuads == 0);
        if (tier == 3) {
          sigUltraMin = std::min(sigUltraMin, r.signatureQuads);
          sigUltraMax = std::max(sigUltraMax, r.signatureQuads);
        }
      }
      seenKind[i] = true;
    }
    for (int i = 0; i < 30; ++i) assert(seenKind[i]);
    assert(sigUltraMin >= 40);  // substantial unique structure
    // Incursion: zero line quads at intro/chorus/ending/preview,
    // plume/impact still substantial, budget intact.
    for (float prog : {0.f, 0.25f, 0.5f, 0.85f, 0.99f}) {
      SceneParams p;
      p.index = kIncursionIndex; p.tier = 0; p.time = 3.7f;
      p.beat = 0.8f; p.energy = 0.9f; p.progress = prog;
      p.settings = defaultSettings(kIncursionIndex); p.global = g;
      p.eye = {0, kEyeHeight, 0}; p.camera = p.eye; p.hasCamera = true;
      p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
      const SceneReport r = renderScene(
          p, [](const std::array<Vec, 4>&, Color,
                const std::array<float, 4>&) {});
      assert(r.incursionLineQuads == 0);
      assert(r.signatureQuads == 0 && r.skyEvent);
      assert(r.emitted <= 3600 && r.impactQuads > 0);
    }
    std::printf("beta10 signature ultra quads min=%d max=%d, "
                "incursion lineQuads=0\n", sigUltraMin, sigUltraMax);
  }


  // ---- Beta22: Luxury World Transform + Incursion golden ----
  {
    // Budget split hero/domain/particle 34/50/16 (Low 30/58/12).
    const auto sp0 = lp::budgetSplit(264);
    assert(sp0.hero == 80 && sp0.domain == 153 && sp0.particle == 31);
    const auto sp1 = lp::budgetSplit(792);
    assert(sp1.hero == 270 && sp1.domain == 396 && sp1.particle == 126);
    const auto sp2 = lp::budgetSplit(1408);
    assert(sp2.hero == 479 && sp2.domain == 704 && sp2.particle == 225);
    const auto sp3 = lp::budgetSplit(3168);
    assert(sp3.hero == 1078 && sp3.domain == 1584 && sp3.particle == 506);
    // Descriptor table: 30 distinct mega kinds; AFK azimuthOffset
    // aligned to the mega bearing, aimPitch .20-.24 (sky/mega).
    {
      std::set<int> megaKinds;
      for (int i = 0; i < 30; ++i) {
        megaKinds.insert(int(worldDescriptor(i).mega));
        const auto* shot = lyra_camera::specialSceneShot(i);
        assert(shot);
        assert(std::abs(shot->azimuthOffset -
                        worldDescriptor(i).bearing) < 1e-4f);
        assert(shot->aimPitch >= .20f && shot->aimPitch <= .24f);
      }
      assert(megaKinds.size() == 30);
    }
    // worldU keyframes (smoothstep): intro present, chorus full,
    // bridge eased, outro settled but never gone.
    assert(std::abs(worldUForProgress(0.f) - .25f) < 1e-4f);
    assert(std::abs(worldUForProgress(.10f) - .45f) < 1e-4f);
    assert(std::abs(worldUForProgress(.32f) - .75f) < 1e-4f);
    assert(std::abs(worldUForProgress(.50f) - 1.f) < 1e-4f);
    assert(std::abs(worldUForProgress(.68f) - .92f) < 1e-4f);
    assert(std::abs(worldUForProgress(.85f) - .80f) < 1e-4f);
    assert(std::abs(worldUForProgress(1.f) - .55f) < 1e-4f);

    auto render22 = [](int index, int tier, Variant variant,
                       float progress = .5f, bool preview = false,
                       int budgetOverride = -1, bool domain = true,
                       float* maxEdge = nullptr) {
      SceneParams p;
      p.index = index; p.tier = tier; p.time = 3.7f; p.beat = .8f;
      p.energy = .9f; p.progress = progress; p.preview = preview;
      p.budgetOverride = budgetOverride;
      p.settings = defaultSettings(index);
      p.global.domain = domain ? 1 : 0;
      p.eye = {0, kEyeHeight, 0}; p.camera = p.eye; p.hasCamera = true;
      p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
      p.variant = variant;
      return renderScene(
          p, [&](const std::array<Vec, 4>& pts, Color,
                 const std::array<float, 4>& alpha) {
            for (const Vec& v : pts)
              assert(std::isfinite(v.x) && std::isfinite(v.y) &&
                     std::isfinite(v.z));
            for (float a : alpha) assert(a >= 0.f && a <= 1.f);
            if (maxEdge)
              for (int k = 0; k < 4; ++k)
                *maxEdge = std::max(
                    *maxEdge, lp::length(pts[size_t(k)] -
                                         pts[size_t((k + 1) % 4)]));
          });
    };
    // All 30 x tiers x variants: surrounding world dominates
    // (>=62% emitted), sublayers sum incl. atmosphere, no
    // footing/composition, monument far/elevated, budget kept.
    // Compact variants keep chorus angular size at chamber R.
    float minRatioUltra = 9.f, minRatioLow = 9.f, maxEdge = 0;
    float minDetailShare = 9.f, maxDetailShare = 0;
    int minMoving = 1 << 30;
    for (int i = 0; i < 30; ++i)
      for (int tier = 0; tier < 4; ++tier)
        for (Variant variant :
             {Variant::Normal, Variant::Cave, Variant::Underwater}) {
          const SceneReport r = render22(
              i, tier, variant, .5f, false, -1, true,
              tier == 3 && variant == Variant::Normal ? &maxEdge
                                                      : nullptr);
          assert(r.emitted <= r.budget);
          assert(r.worldQuads > 0 && r.signatureQuads == r.worldQuads);
          assert(r.signatureKind == i);
          assert(r.worldQuads ==
                 r.skyQuads + r.megaQuads + r.detailQuads +
                     r.groundQuads + r.atmosphereQuads);
          assert(r.skyQuads > 0 && r.megaQuads > 0 &&
                 r.groundQuads > 0 && r.atmosphereQuads > 0);
          // Beta2 detail guaranteed: present with moving parts
          // at every tier/variant, moving a proper subset.
          assert(r.detailQuads > 0 && r.movingQuads > 0 &&
                 r.movingQuads <= r.detailQuads);
          // Sublayer shares sky22/mega35/detail14/ground17/
          // atmo12 (Low 30/32/12/14/12, remainder to atmo).
          const float skyShare = float(r.skyQuads) / r.worldQuads;
          const float megaShare = float(r.megaQuads) / r.worldQuads;
          const float detailShare =
              float(r.detailQuads) / r.worldQuads;
          const float groundShare =
              float(r.groundQuads) / r.worldQuads;
          const float atmoShare =
              float(r.atmosphereQuads) / r.worldQuads;
          assert(skyShare >= .19f && skyShare <= .34f);
          assert(megaShare >= .29f && megaShare <= .39f);
          assert(detailShare >= .10f && detailShare <= .16f);
          assert(groundShare >= .12f && groundShare <= .20f);
          assert(atmoShare >= .09f && atmoShare <= .16f);
          minDetailShare = std::min(minDetailShare, detailShare);
          maxDetailShare = std::max(maxDetailShare, detailShare);
          minMoving = std::min(minMoving, r.movingQuads);
          const float ratio = float(r.worldQuads) / float(r.emitted);
          assert(ratio >= .62f);
          if (tier == 3) minRatioUltra = std::min(minRatioUltra, ratio);
          if (tier == 0) minRatioLow = std::min(minRatioLow, ratio);
          assert(r.innerFloorQuads == 0 &&
                 r.steppingStoneQuads == 0 &&
                 r.compositionQuads == 0);
          assert(r.heroBaseY > r.domainCenter.y + .5f);
          assert(r.monumentQuads == r.heroQuads &&
                 r.monumentQuads <= r.budget * 18 / 100 + 2);
          if (variant == Variant::Normal)
            assert(r.monumentDistance > 10.f && r.worldRadius > 35.f);
          else
            assert(r.worldRadius <= 12.f &&
                   r.monumentDistance < 10.f);
          assert(r.megaAngularDeg >= 48.f &&
                 r.megaAngularDeg <= 62.f);  // chorus angular size
          assert(std::abs(r.worldU - 1.f) < 1e-4f);
        }
    assert(maxEdge <= 60.f);  // segmented large geometry, no fullscreen
    // World off (domain toggle): world off, monument-only, zero
    // world report, still no floor/stepping/composition.
    for (int i : {0, 8, 18, 29}) {
      const SceneReport r = render22(i, 3, Variant::Normal, .5f,
                                     false, -1, false);
      assert(r.worldQuads == 0 && r.domainQuads == 0);
      assert(r.skyQuads == 0 && r.megaQuads == 0 &&
             r.detailQuads == 0 && r.movingQuads == 0 &&
             r.groundQuads == 0 && r.atmosphereQuads == 0);
      assert(r.innerFloorQuads == 0 && r.steppingStoneQuads == 0 &&
             r.compositionQuads == 0);
      assert(r.emitted > 0 && r.emitted <= r.budget);
    }
    // Crossfade override (half budget): world still dominates.
    for (int tier : {0, 3})
      for (int i = 0; i < 30; ++i) {
        const SceneReport r = render22(
            i, tier, Variant::Normal, .5f, false,
            lp::sceneQuadBudget(tier) / 2);
        assert(r.emitted <= r.budget && r.worldQuads > 0);
        assert(r.detailQuads > 0 && r.movingQuads > 0);
        assert(float(r.worldQuads) / float(r.emitted) >= .58f);
      }
    // Timeline: worldU + mega angular intro < verse < chorus,
    // bridge < chorus, preview = chorus, outro world still present.
    for (int i : {0, 3, 8, 12, 18, 25, 29}) {
      const auto intro = render22(i, 3, Variant::Normal, 0.f);
      const auto verse = render22(i, 3, Variant::Normal, .25f);
      const auto chorus = render22(i, 3, Variant::Normal, .5f);
      const auto bridge = render22(i, 3, Variant::Normal, .68f);
      const auto outro = render22(i, 3, Variant::Normal, 1.f);
      const auto preview = render22(i, 3, Variant::Normal, 0.f, true);
      assert(intro.worldU < verse.worldU &&
             verse.worldU < chorus.worldU);
      assert(bridge.worldU < chorus.worldU);
      assert(intro.megaAngularDeg < verse.megaAngularDeg &&
             verse.megaAngularDeg < chorus.megaAngularDeg);
      assert(bridge.megaAngularDeg < chorus.megaAngularDeg);
      assert(chorus.megaAngularDeg >= 48.f &&
             chorus.megaAngularDeg <= 62.f);
      assert(intro.megaAngularDeg >= 28.f);  // present from intro
      assert(std::abs(preview.worldU - chorus.worldU) < 1e-4f);
      assert(std::abs(preview.megaAngularDeg -
                      chorus.megaAngularDeg) < .01f);
      assert(outro.worldQuads > 0 && outro.worldU > .4f);
      assert(intro.detailQuads > 0 && chorus.detailQuads > 0 &&
             outro.detailQuads > 0 && chorus.movingQuads > 0);
    }
    // Pairwise distinctness fingerprint: alpha-weighted histogram
    // (8 azimuth x 4 elevation x 3 radius) + bbox, min L1 distance
    // calibrated at Ultra/Low (measured ~0.33, threshold 0.25).
    for (int tier : {0, 3}) {
      using Hist = std::array<double, 8 * 4 * 3 + 6>;
      std::array<Hist, 30> hists;
      for (int i = 0; i < 30; ++i) {
        Hist h{}; h.fill(0);
        double tot = 0;
        float nearEye = 1e9f;
        Vec mn{1e9f, 1e9f, 1e9f}, mx{-1e9f, -1e9f, -1e9f};
        SceneParams p;
        p.index = i; p.tier = tier; p.time = 3.7f; p.beat = .8f;
        p.energy = .9f; p.progress = .5f;
        p.settings = defaultSettings(i);
        p.eye = {0, kEyeHeight, 0}; p.anchor = {0, 0, 0};
        p.forward = {0, 0, 1};
        renderScene(p, [&](const std::array<Vec, 4>& pts, Color,
                           const std::array<float, 4>& alpha) {
          Vec c{}; double a = 0;
          for (int k = 0; k < 4; ++k) {
            c = c + pts[size_t(k)] * .25f;
            a += alpha[size_t(k)] / 4;
            const Vec& v = pts[size_t(k)];
            nearEye = std::min(
                nearEye, lp::length(v - Vec{0, kEyeHeight, 0}));
            mn.x = std::min(mn.x, v.x); mn.y = std::min(mn.y, v.y);
            mn.z = std::min(mn.z, v.z); mx.x = std::max(mx.x, v.x);
            mx.y = std::max(mx.y, v.y); mx.z = std::max(mx.z, v.z);
          }
          const float az = std::atan2(c.x, c.z);
          const int azb = int((az + 3.14159f) / 6.28318f * 8) % 8;
          const float el = std::atan2(
              c.y - kEyeHeight,
              std::max(.1f, std::hypot(c.x, c.z)));
          const int elb = el < -.1f ? 0 : el < .1f ? 1
                          : el < .35f ? 2 : 3;
          const float rr = lp::length(c);
          const int rb = rr < 12.f ? 0 : rr < 40.f ? 1 : 2;
          h[size_t((azb * 4 + elb) * 3 + rb)] += a;
          tot += a;
        });
        // Tidy/non-intrusive: no world geometry at the face or
        // lyric plane (ground wash has an inner hole, particles
        // are face-clear, monument/mega are far).
        assert(nearEye >= 5.5f);  // measured min 5.8 (Storm Deck)
        for (int k = 0; k < 96; ++k) h[size_t(k)] /= tot;
        h[96] = (mx.x - mn.x) / 120; h[97] = (mx.y - mn.y) / 120;
        h[98] = (mx.z - mn.z) / 120; h[99] = mn.y / 60;
        h[100] = mx.y / 60; h[101] = std::hypot(mx.x, mx.z) / 120;
        hists[size_t(i)] = h;
      }
      double minL1 = 9;
      for (int i = 0; i < 30; ++i)
        for (int j = i + 1; j < 30; ++j) {
          double d = 0;
          for (int k = 0; k < 102; ++k)
            d += std::abs(hists[size_t(i)][size_t(k)] -
                          hists[size_t(j)][size_t(k)]);
          minL1 = std::min(minL1, d);
        }
      assert(minL1 >= .25);
      std::printf("beta22 fingerprint tier%d minL1=%.3f\n", tier,
                  minL1);
    }
    // Beta2 moving fingerprint: for all 30 at Low and Ultra the
    // detail layer carries moving parts, detail count is stable
    // across time, and the quantized geometry fingerprint changes
    // between two times (moving parts actually move).
    for (int tier : {0, 3}) {
      for (int i = 0; i < 30; ++i) {
        uint64_t hashes[2] = {0, 0};
        int details[2] = {0, 0}, movings[2] = {0, 0};
        for (int k = 0; k < 2; ++k) {
          SceneParams p;
          p.index = i; p.tier = tier;
          p.time = k ? 5.1f : 3.7f;
          p.beat = .8f; p.energy = .9f; p.progress = .5f;
          p.settings = defaultSettings(i);
          p.eye = {0, kEyeHeight, 0}; p.camera = p.eye;
          p.hasCamera = true;
          p.anchor = {0, 0, 0}; p.forward = {0, 0, 1};
          uint64_t hash = 1469598103934665603ULL;
          const SceneReport r = renderScene(
              p, [&](const std::array<Vec, 4>& pts, Color,
                     const std::array<float, 4>&) {
                for (const Vec& v : pts) {
                  hash ^= uint64_t(int64_t(std::llround(v.x * 100)));
                  hash *= 1099511628211ULL;
                  hash ^= uint64_t(int64_t(std::llround(v.y * 100)));
                  hash *= 1099511628211ULL;
                  hash ^= uint64_t(int64_t(std::llround(v.z * 100)));
                  hash *= 1099511628211ULL;
                }
              });
          hashes[k] = hash;
          details[k] = r.detailQuads;
          movings[k] = r.movingQuads;
        }
        assert(details[0] > 0 && movings[0] > 0 && movings[1] > 0);
        assert(details[0] == details[1]);
        assert(hashes[0] != hashes[1]);
      }
    }
    // Incursion golden: exact counts + FNV-1a quantized geometry
    // hash captured from the pre-Beta22 code (time 10, beat .6,
    // energy .8, duration 240). Any Incursion change breaks this.
    {
      struct Golden { float progress; int emitted, planet, sky,
                      impact, surroundings; uint64_t hash; };
      static constexpr Golden kGolden[6] = {
          {0.f, 1961, 538, 550, 523, 350, 0x796aca25c4e4dd38ULL},
          {.25f, 2223, 761, 550, 562, 350, 0xbdf6a3efa05accecULL},
          {.5f, 2960, 1290, 550, 770, 350, 0xb2f34fce24a13fb8ULL},
          {.68f, 2922, 1224, 550, 798, 350, 0x6e2ca102c0e76247ULL},
          {.85f, 2867, 1169, 550, 798, 350, 0x0d9acbb618294979ULL},
          {.985f, 2658, 960, 550, 798, 350, 0x49aac25926e099f3ULL}};
      for (const Golden& g : kGolden) {
        SceneParams p;
        p.index = kIncursionIndex; p.time = 10.f; p.beat = .6f;
        p.energy = .8f; p.progress = g.progress;
        p.durationSec = 240.f;
        p.settings = defaultSettings(kIncursionIndex);
        p.eye = {0, 1.6f, 0}; p.anchor = {0, 0, 0};  // golden capture eye
        p.forward = {0, 0, 1};
        uint64_t hash = 1469598103934665603ULL;
        auto mix = [&](uint64_t v) {
          for (int b = 0; b < 8; ++b) {
            hash ^= (v >> (b * 8)) & 0xff;
            hash *= 1099511628211ULL;
          }
        };
        const SceneReport r = renderScene(
            p, [&](const std::array<Vec, 4>& pts, Color rgb,
                   const std::array<float, 4>& alpha) {
              for (const Vec& v : pts) {
                mix(uint64_t(int64_t(std::llround(v.x * 1000))));
                mix(uint64_t(int64_t(std::llround(v.y * 1000))));
                mix(uint64_t(int64_t(std::llround(v.z * 1000))));
              }
              for (float ch : rgb)
                mix(uint64_t(int64_t(std::llround(ch * 1000))));
              for (float a : alpha)
                mix(uint64_t(int64_t(std::llround(a * 1000))));
            });
        assert(r.emitted == g.emitted && r.planetQuads == g.planet);
        assert(r.skyQuads == g.sky && r.impactQuads == g.impact);
        assert(r.surroundingsQuads == g.surroundings);
        assert(r.incursionLineQuads == 0);
        assert(r.worldQuads == 0 && r.megaQuads == 0 &&
               r.detailQuads == 0 && r.movingQuads == 0 &&
               r.groundQuads == 0);
        assert(hash == g.hash);
      }
    }
    std::printf("1.9.10 world ratio min ultra=%.3f low=%.3f "
                "detailShare=%.3f-%.3f minMoving=%d "
                "maxEdge=%.1f incursion golden+hash exact\n",
                minRatioUltra, minRatioLow, minDetailShare,
                maxDetailShare, minMoving, maxEdge);
  }


  {  // Beta4 seamless: azimuth / phase / cycle / compact helpers.
    // Bright-zone azimuth: positions are (cos a, sin a) in XZ, so
    // the mega direction (dx,dz) peaks at a = atan2(dz,dx).
    for (float bearing : {-2.4f, -0.7f, 0.f, 0.35f, 1.2f, 2.9f}) {
      const float dx = std::sin(bearing), dz = std::cos(bearing);
      const float a = polarBearing(dx, dz);
      assert(std::abs(std::cos(a) - dx) < 1e-5f);
      assert(std::abs(std::sin(a) - dz) < 1e-5f);
      // Zone factor cos(am - polarBearing) peaks exactly at the mega.
      assert(std::cos(a - polarBearing(dx, dz)) > 0.99999f);
    }
    // Phase smoothing: init at target, tau ~0.9s approach, no step.
    assert(phaseSmoothStep(0.88f, 1.16f, 0.f) == 0.88f);
    float smooth = 0.88f;
    for (int i = 0; i < 9; ++i)  // 0.9s in 0.1s steps
      smooth = phaseSmoothStep(smooth, 1.16f, 0.1f);
    assert(smooth > 1.05f && smooth < 1.16f);
    for (int i = 0; i < 60; ++i)
      smooth = phaseSmoothStep(smooth, 1.16f, 0.1f);
    assert(std::abs(smooth - 1.16f) < 0.001f);
    // chorus01: 0 at Verse, 1 at Chorus, monotonic between.
    assert(chorus01ForPhaseSmooth(0.65f) == 0.f);
    assert(chorus01ForPhaseSmooth(0.88f) == 0.f);
    assert(chorus01ForPhaseSmooth(1.16f) == 1.f);
    float prevChorus = 0.f;
    for (float v = 0.88f; v <= 1.16f; v += 0.02f) {
      const float c01 = chorus01ForPhaseSmooth(v);
      assert(c01 >= prevChorus && c01 <= 1.f);
      prevChorus = c01;
    }
    // Cycle wrap fade: floor at wrap, peak mid-cycle, continuous.
    assert(std::abs(cycleFade01(0.f) - 0.15f) < 1e-6f);
    assert(std::abs(cycleFade01(1.f) - 0.15f) < 1e-6f);
    assert(std::abs(cycleFade01(0.5f) - 1.f) < 1e-6f);
    assert(std::abs(cycleFade01(0.999f) - cycleFade01(0.001f)) < 0.01f);
    // Compact near fade: normal exactly 1, compact floor -> full.
    assert(compactNearFade01(0.f, false) == 1.f);
    assert(compactNearFade01(100.f, false) == 1.f);
    assert(std::abs(compactNearFade01(0.f, true) - 0.15f) < 1e-6f);
    assert(std::abs(compactNearFade01(2.2f, true) - 0.15f) < 1e-6f);
    assert(std::abs(compactNearFade01(4.f, true) - 1.f) < 1e-6f);
    assert(compactNearFade01(3.1f, true) > 0.15f &&
           compactNearFade01(3.1f, true) < 1.f);
    // Anchor: ordinary phaseSmooth inits at target (chorus input
    // starts at chorus scale, no intro ramp), then eases on change;
    // Incursion output chorus01 stays 0 (never read there).
    AnchorState a;
    auto in = anchorInput(8, {0, 0, 0}, {0, 0, 1}, 0);
    auto out = a.update(in);  // progress .5 energy .9 = Chorus
    assert(std::abs(out.phaseSmooth - 1.16f) < 1e-6f);
    assert(out.chorus01 == 1.f);
    in.progress = 0.2f; in.energy = 0.2f;  // Verse target 0.88
    out = a.update(in);
    assert(out.phaseSmooth < 1.16f && out.phaseSmooth > 1.05f);
    assert(out.chorus01 > 0.f && out.chorus01 < 1.f);
    const float frozen = out.phaseSmooth;
    in.playing = false;  // pause freezes phase smoothing
    out = a.update(in);
    assert(out.phaseSmooth == frozen);
    AnchorState inc;
    auto incIn = anchorInput(30, {0, 0, 0}, {0, 0, 1}, 0);
    const auto incOut = inc.update(incIn);
    assert(incOut.chorus01 == 0.f);
    std::printf("beta4 seamless azimuth/phase/cycle/compact OK\n");
  }

  {  // ---- Beta10 seamless Special Environment (ordinary only) ----
    using namespace lyra_ambient;
    auto in10 = [](int index, float prog, float energy) {
      AnchorState::Input in;
      in.index = index;
      in.player = {0, 0, 0};
      in.camera = {0, kEyeHeight, 0};
      in.hasCamera = true;
      in.forward = {0, 0, 1};
      in.dt = 1.f / 60.f;
      in.progress = prog;
      in.energy = energy;
      return in;
    };
    // Chorus entry per-frame step under threshold at 60fps:
    // pulse step <=0.04 (mega swell step <=0.4%, pulse-term step
    // <=0.018), peak ~0.57 at ~0.7s, never the instant 1.0.
    {
      AnchorState a;
      auto in = in10(8, .25f, .3f);
      AnchorState::Output out;
      for (int i = 0; i < 180; ++i) out = a.update(in);
      assert(out.phase == Phase2::Verse && out.chorus == 0.f);
      in = in10(8, .5f, .9f);
      float prev = out.chorus, maxStep = 0, peak = 0;
      for (int i = 0; i < 180; ++i) {
        out = a.update(in);
        maxStep = std::max(maxStep, std::abs(out.chorus - prev));
        prev = out.chorus;
        peak = std::max(peak, out.chorus);
      }
      assert(maxStep <= .04f);
      assert(maxStep * .10f <= .004f);   // mega swell step
      assert(maxStep * .45f <= .018f);   // pulse term step
      assert(peak > .45f && peak < .7f);
      assert(out.chorus < peak);         // settled
      std::printf("beta10 chorus maxStep=%.4f peak=%.3f\n",
                  maxStep, peak);
    }
    // Hysteresis: energy oscillating 0.58-0.66 (outside the
    // mid-song window) enters chorus exactly once, never
    // retriggers; exit only below 0.54.
    {
      assert(phase2ForHysteresis(.85f, .62f, true, false) ==
             Phase2::Chorus);
      assert(phase2ForHysteresis(.85f, .58f, true, false) ==
             Phase2::Verse);
      assert(phase2ForHysteresis(.85f, .58f, true, true) ==
             Phase2::Chorus);
      assert(phase2ForHysteresis(.85f, .53f, true, true) ==
             Phase2::Verse);
      AnchorState a;
      auto in = in10(8, .85f, .3f);
      AnchorState::Output out;
      for (int i = 0; i < 180; ++i) out = a.update(in);
      int entries = 0;
      Phase2 prevPhase = out.phase;
      for (int i = 0; i < 600; ++i) {
        in = in10(8, .85f, (i / 30) % 2 ? .58f : .66f);
        out = a.update(in);
        if (out.phase == Phase2::Chorus &&
            prevPhase != Phase2::Chorus) ++entries;
        prevPhase = out.phase;
      }
      assert(entries == 1);
      in = in10(8, .85f, .50f);
      for (int i = 0; i < 60; ++i) out = a.update(in);
      assert(out.phase == Phase2::Verse);
    }
    // Seek worldU gradual (tau 0.6s); new song immediate.
    {
      AnchorState a;
      auto in = in10(8, .10f, .3f);
      AnchorState::Output out;
      for (int i = 0; i < 180; ++i) out = a.update(in);
      const float before = out.worldU;
      assert(std::abs(before - worldUForProgress(.10f)) < .01f);
      in = in10(8, .50f, .9f);  // seek
      out = a.update(in);
      assert(std::abs(out.worldU - before) <= .02f);
      assert(out.worldU < worldUForProgress(.50f) - .3f);
      for (int i = 0; i < 240; ++i) out = a.update(in);
      assert(std::abs(out.worldU - 1.f) < .02f);
      assert(std::abs(out.progressSmooth - .5f) < .02f);
      in = in10(9, .10f, .3f);  // new song: immediate target
      out = a.update(in);
      assert(std::abs(out.worldU - worldUForProgress(.10f)) < 1e-4f);
      assert(std::abs(out.progressSmooth - .10f) < 1e-4f);
    }
    // Unified outro from 86%: every OutroKind alpha-settles
    // (exposure at progress 1.0 well under progress 0.80).
    assert(outroUForProgress(.85f) == 0.f);
    assert(outroUForProgress(.86f) == 0.f);
    assert(outroUForProgress(.88f) > 0.f &&
           outroUForProgress(.88f) < .1f);
    assert(outroUForProgress(1.f) == 1.f);
    {
      bool seenKind[4] = {false, false, false, false};
      for (int i = 0; i < 30; ++i) {
        const int kind = int(worldDescriptor(i).outro);
        if (seenKind[kind]) continue;
        seenKind[kind] = true;
        auto exposure = [&](float prog) {
          SceneParams p;
          p.index = i; p.tier = 3; p.time = 3.7f; p.beat = .8f;
          p.energy = .5f; p.progress = prog;
          p.settings = defaultSettings(i);
          p.eye = {0, kEyeHeight, 0}; p.camera = p.eye;
          p.hasCamera = true; p.anchor = {0, 0, 0};
          p.forward = {0, 0, 1};
          double tot = 0;
          renderScene(p, [&](const std::array<Vec, 4>&, Color,
                             const std::array<float, 4>& al) {
            for (float a : al) tot += a / 4;
          });
          return tot;
        };
        assert(exposure(1.f) < exposure(.80f) * .88);
      }
      for (bool seen : seenKind) assert(seen);
    }
    // Lyric-protection floors: ordinary ~0.06-0.08, legacy
    // Incursion curves exact; HUD/hotbar zone dim.
    assert(std::abs(specialLyricClearanceOrdinary(0.f, 1.f) -
                    .07f) < 1e-6f);
    assert(std::abs(specialCenterDimOrdinary(0.f, 0.f) -
                    .07f) < 1e-6f);
    assert(std::abs(specialNearPlaneFadeOrdinary(0.f, 2.8f, 1.f) -
                    .06f) < 1e-6f);
    assert(specialLyricClearanceOrdinary(10.f, 1.f) == 1.f);
    assert(std::abs(specialLyricClearance(0.f, 1.f) - .18f) < 1e-6f);
    assert(std::abs(specialCenterDim(0.f, 0.f) - .22f) < 1e-6f);
    assert(std::abs(specialNearPlaneFade(0.f, 2.8f, 1.f) -
                    .15f) < 1e-6f);
    assert(std::abs(specialHudZoneDim(-.8f) - .35f) < 1e-6f);
    assert(specialHudZoneDim(0.f) == 1.f);
    assert(specialHudZoneDim(-.4f) > .35f &&
           specialHudZoneDim(-.4f) < 1.f);
    assert(hudNearDim01(0.f, 60.f) == .45f);
    assert(hudNearDim01(60.f, 60.f) == 1.f);
    // Compact blend 0.8-1.2s + variant hysteresis + kind crossfade.
    {
      AnchorState a;
      auto in = in10(8, .5f, .9f);
      AnchorState::Output out;
      for (int i = 0; i < 60; ++i) out = a.update(in);
      assert(out.compact01 == 0.f);
      in.variant = Variant::Cave;
      float t95 = -1;
      for (int i = 0; i < 180; ++i) {
        out = a.update(in);
        if (t95 < 0 && out.compact01 >= .95f) t95 = i / 60.f;
      }
      assert(t95 >= .8f && t95 <= 1.25f);
      assert(out.compact01 == 1.f &&
             out.variantKind == Variant::Cave);
      // Flicker to normal for 0.2s: latch holds, no flap.
      in.variant = Variant::Normal;
      for (int i = 0; i < 12; ++i) out = a.update(in);
      assert(out.compact01 > .95f);
      // Kind switch crossfades instead of stepping.
      in.variant = Variant::Underwater;
      for (int i = 0; i < 30; ++i) out = a.update(in);
      assert(out.variantKind == Variant::Underwater);
      assert(out.variantPrevKind == Variant::Cave);
      assert(out.variantKindBlend > .3f &&
             out.variantKindBlend < .8f);
      for (int i = 0; i < 180; ++i) out = a.update(in);
      assert(out.variantKindBlend == 1.f);
      // Exit blends back out.
      in.variant = Variant::Normal;
      for (int i = 0; i < 240; ++i) out = a.update(in);
      assert(out.compact01 == 0.f);
      std::printf("beta10 compact t95=%.2fs\n", t95);
    }
    // Crossfade curve/density + per-unit reveal helpers.
    assert(crossfadeCurve01(0.f) == 0.f);
    assert(std::abs(crossfadeCurve01(.5f) - .5f) < 1e-6f);
    assert(crossfadeCurve01(1.f) == 1.f);
    assert(crossfadeDensity01(1.f) == 1.f);
    assert(crossfadeDensity01(.5f) > .6f &&
           crossfadeDensity01(.5f) < .75f);
    assert(crossfadeDensity01(.25f) < crossfadeDensity01(.5f));
    assert(unitReveal01(.9f, 1.f) == 1.f);
    assert(unitReveal01(.5f, .8f) == 1.f);
    assert(unitReveal01(.95f, .8f) < .2f);
    // Render measures: verse calmer than chorus (alpha + angular),
    // alpha exposure near player / lower zone tiny, domain-off
    // monument cap, crossfade density follows fade, preview
    // verse/chorus representative.
    auto render10 = [](int index, float prog, float energy,
                       float fade = 1.f, bool domain = true,
                       bool preview = false, bool previewVerse = false,
                       double* nearExp = nullptr,
                       double* lowerFrac = nullptr) {
      SceneParams p;
      p.index = index; p.tier = 3; p.time = 3.7f; p.beat = .8f;
      p.energy = energy; p.progress = prog; p.fade = fade;
      p.preview = preview; p.previewVerse = previewVerse;
      p.phaseScale = energy < .5f ? .88f : 1.16f;
      p.settings = defaultSettings(index);
      p.global.domain = domain ? 1 : 0;
      p.eye = {0, kEyeHeight, 0}; p.camera = p.eye;
      p.hasCamera = true; p.anchor = {0, 0, 0};
      p.forward = {0, 0, 1};
      double nearE = 0, lowerE = 0, totE = 0;
      const SceneReport r = renderScene(
          p, [&](const std::array<Vec, 4>& pts, Color,
                 const std::array<float, 4>& al) {
            Vec c{}; double a = 0;
            for (int k = 0; k < 4; ++k) {
              c = c + pts[size_t(k)] * .25f;
              a += al[size_t(k)] / 4;
            }
            totE += a;
            if (lp::length(c - Vec{0, kEyeHeight, 0}) < 12.f)
              nearE += a;
            if (c.z > 1.f && (c.y - kEyeHeight) / c.z < -.28f)
              lowerE += a;
          });
      if (nearExp) *nearExp = nearE;
      if (lowerFrac) *lowerFrac = totE > 0 ? lowerE / totE : 0;
      return r;
    };
    {
      double nearV = 0, lowerV = 0, nearC = 0, lowerC = 0;
      const auto verse = render10(8, .25f, .3f, 1.f, true, false,
                                  false, &nearV, &lowerV);
      const auto chorus = render10(8, .5f, .9f, 1.f, true, false,
                                   false, &nearC, &lowerC);
      // Quiet verse measured: alpha ratio ~0.86, angular smaller.
      assert(verse.sceneAlpha < chorus.sceneAlpha * .90f);
      assert(verse.sceneAlpha > chorus.sceneAlpha * .80f);
      assert(verse.megaAngularDeg < chorus.megaAngularDeg - 5.f);
      assert(verse.chorus01 == 0.f && chorus.chorus01 == 1.f);
      // Alpha exposure near player / HUD band stays tiny.
      assert(nearV < 1.0 && nearC < 1.0);
      assert(lowerV < .02 && lowerC < .02);
      std::printf("beta10 verse alpha=%.3f ang=%.1f chorus "
                  "alpha=%.3f ang=%.1f near=%.2f/%.2f lower=%.3f\n",
                  verse.sceneAlpha, verse.megaAngularDeg,
                  chorus.sceneAlpha, chorus.megaAngularDeg,
                  nearV, nearC, lowerC);
    }
    for (int i : {0, 3, 8, 18, 29}) {
      const auto off = render10(i, .5f, .9f, 1.f, false);
      assert(off.worldQuads == 0 && off.domainQuads == 0);
      // Domain-off monument cap ~38% of budget (emitted below cap).
      assert(off.heroQuads <= off.budget * 38 / 100 + 2);
      assert(off.heroQuads > off.budget * 25 / 100);
      assert(off.emitted <= off.budget);
    }
    {
      const auto full = render10(8, .5f, .9f, 1.f);
      const auto half = render10(8, .5f, .9f, .5f);
      const auto quarter = render10(8, .5f, .9f, .25f);
      // Alpha-first: density follows fade, alpha on single curve.
      assert(std::abs(half.sceneAlpha - full.sceneAlpha * .5f) <
             .01f);
      assert(quarter.sceneAlpha < full.sceneAlpha * .25f);
      assert(half.emitted < full.emitted * .85f);
      assert(half.emitted > full.emitted * .55f);
      assert(quarter.emitted < half.emitted);
      std::printf("beta10 crossfade emitted full=%d half=%d "
                  "quarter=%d\n", full.emitted, half.emitted,
                  quarter.emitted);
    }
    {
      const auto pv = render10(8, 0.f, .9f, 1.f, true, true, true);
      const auto pc = render10(8, 0.f, .9f, 1.f, true, true, false);
      assert(pv.previewVerse && !pc.previewVerse);
      assert(pv.phase == Phase2::Verse);
      assert(pc.phase == Phase2::Chorus);
      assert(pv.worldU < pc.worldU - .2f);
      assert(pv.megaAngularDeg < pc.megaAngularDeg);
      assert(pv.sceneAlpha < pc.sceneAlpha);
      // Incursion preview ignores previewVerse (impact moment).
      const auto incPv = render10(30, 0.f, .9f, 1.f, true, true,
                                  true);
      assert(incPv.skyEvent && incPv.phase == Phase2::Chorus);
    }
    std::printf("beta10 seamless special OK\n");
  }

  std::printf("special_environment_smoke: ALL PASS "
              "(avg quads low=%d ultra=%d)\n",
              totalLow / kCount, totalUltra / kCount);
  return 0;
}
