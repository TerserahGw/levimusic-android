#pragma once
// Aurelis Lyra 1.9.10 Beta10 seamless Special Environment (ordinary
// scenes only; Incursion legacy-exact everywhere: discrete phase,
// instant chorus pulse, raw fade, legacy lyric floors, golden
// counts/hash unchanged). Chorus pulse attacks tau 0.45s toward a
// decaying target (no instant +10% mega / +0.45 pulse step), chorus
// hysteresis enter .62 / exit <.54, worldU+progress seek smoothing
// tau 0.6s (new song/preview immediate), unified outro alpha settle
// from 86% for every OutroKind, HUD/hotbar ground dim + thinner
// footstep ripple, cave/underwater compact blend ~1s with variant
// hysteresis + kind crossfade + near fade, budget underfill
// reallocated to detail/atmosphere (16% caps), per-unit fill
// fade-in, domain-off monument cap 38% of budget, single crossfade
// curve with alpha-first density, quiet verse (alpha .86x / mega
// .94x) opening gradually to chorus, verse/chorus preview
// representative (SceneParams.previewVerse).
// Aurelis Lyra 1.9.10 Beta4 seamless worlds: ordinary scenes only.
// Bright-zone azimuth fixed to polarBearing=atan2(dz,dx) (positions
// are (cos a, sin a) in XZ, so the mega direction's polar angle is
// atan2(dz,dx), not atan2(dx,dz)) in sky/ground/atmosphere, cached
// once in WorldFrame. Phase is smoothed (tau 0.9s, init at target)
// and chorus01 replaces the discrete Chorus terms in worldFrame /
// worldAtmosphere / companions / domainParticles, so chorus entry
// swells instead of stepping. Particle wrap uses cycleFade01 with
// a 0.15 floor; compact cave/water adds a near fade
// clamp((r-2.2)/1.8) with the same floor (normal unchanged).
// Exact optimisation only: cached polarBearing/trig/materialMat,
// hoisted classifiers, dead Incursion branch in domainParticles
// removed, heroOffset computed only for Incursion. Incursion
// golden counts/hash, budgets, shares, descriptors and settings
// are unchanged; Incursion never reads phaseSmooth/chorus01.
// Aurelis Lyra 1.9.10 Beta2 model detail: within the SAME world
// budget the ordinary sublayers reallocate to sky 22 / mega 35 /
// detail 14 / ground 17 / atmosphere 12 (Low 30/32/12/14/12).
// The new Ctx::worldDetail layer is per-MegaKind authored trim in
// the descriptor material, animated moving parts, and a far detail
// ring, filled with kind-shaped units to its target; the mega
// authored core is capped inside its share so ornament + detail
// are guaranteed, never starved. Atmosphere keeps its 12% but a
// shaped share replaces plain motes. Ordinary scenes only (built
// after the Incursion return); Incursion golden counts/hash and
// the shared primitives/materialMat/Builder/bearing/palette are
// unchanged. Detail sits on the far mega / far ring only, so the
// lyric plane and HUD stay clean at Ultra and Low alike.
// Aurelis Lyra 1.9.10 Beta1 "Surrounding World": the 30 ordinary
// Special Environments are no longer a hero on a floor in front of
// the player. There is NO inner floor, stepping-stone path, plinth,
// gate, composition clusters or perimeter ring. Each song instead
// transforms the whole surrounding world at Incursion class scale:
// a segmented sky + horizon silhouette in every azimuth, a giant
// unique mega structure (angular size well past the old 45 degree
// cap at chorus), a low-alpha ground wash / terrain horizon, a
// surrounding atmosphere volume, and the authored motif retained
// only as a far, elevated monument on the mega bearing (never a
// stage hero at the lyric plane). Budget share moves from the
// monument (~15%) to the world (~70% of emitted). The domain
// toggle now means exactly "surrounding world on/off": off leaves
// the distant monument + particles, still with no floor. Compact
// cave/underwater keeps the same angular size at chamber distance.
// Incursion (index 30) is unchanged exactly (golden counts/hash)
// and bypasses all of this, as before.
// Aurelis Lyra 1.9.9 Beta22 "Luxury World Transform": the 30 ordinary
// Special Environments are reworked as a transformed world around the
// player (segmented sky dome + horizon silhouette + zenith motif, a
// giant mega structure 38-58 blocks across, and a ground wash/terrain
// ring), driven by song progress (worldU). Honest architecture: this
// is ONE shared Luxury World Transform engine plus a 30-row descriptor
// table (mega/profile/outro/atmosphere kinds, bearing, scale, count,
// symmetry, rotation, material accent) with a per-scene mega builder
// switch -- NOT 30 bespoke renderers. Incursion (index 30) is
// unchanged exactly and bypasses the world engine entirely.
// Aurelis Lyra 1.9.9 Beta10 "Rework Unik": every ordinary scene
// has a signature world structure (signatureWorld, own geometry/
// layout/motion per song) inside the domain share; Incursion has
// NO line geometry between the planets (atmosphere plume motes
// instead, lineQuads==0). Beta9 "Incursion Impact": the 31 Special
// Environment scenes. Song 31 (index 30, Placement::SkyEvent) bypasses
// the stage/domain entirely -- no hero, plinth, stepping stones, gate,
// perimeter, composition, inner floor or floor disc. It is a
// player-centred sky event: a strong two-zone sky dome, a horizon /
// zenith crack, a segmented ground light wash (not a floor disc),
// debris in every azimuth, two-colour particles, and two huge
// detailed planets (radius 22 / 18.5, ~46 / ~38 degrees across at
// contact) colliding continuously with song progress (approach ->
// contact at progress .5 -> chorus impact shockwave + ballistic
// debris -> quiet bridge debris -> outro merge/shatter fade; preview
// forces progress .5, the impact moment). Always Ultra tier with the
// full 3600-quad budget (explicit crossfade budgetOverride respected,
// capped at 3600, allocations degrade proportionally); stored
// size/distance/domain settings are ignored for it (never mutated,
// domain off cannot suppress the sky event), cover colour excluded,
// festivity/density floored. The bearing-locked anchor still supplies
// direction + vertical follow. Cave/underwater keep the Ultra budget
// at compact scale (planets smaller and nearer, same angular size).
// Other scenes are unchanged.
// Beta5 "Pijakan": the original 30 Special Environment scenes.
// Beta3 split every scene into a hero model 10-14 blocks ahead and a
// Beta6: composition spread (stratified motif clusters in every
// quadrant, hero kept as focus by gate/stones/floor light lines and a
// front size/brightness gradient) + per-quality domain/hero defaults
// (untouched: Low 100 / Medium 150 / High 200 / Ultra 250 percent,
// sliders to 300, soft-compressed block scaling, see below).
// player-centred domain (floor disc, 360-degree perimeter props, sky
// dome, particle volume, gate arch). Beta4 grounded it on the wrong
// origin: view.position is not feet (device screenshot: floor at head
// height, so it is eye/centre). Beta5 "Pijakan" auto-calibrates the
// eye offset for the special domain anchor ONLY (first-person camera
// Y vs view.position Y; see EyeOffsetCalibrator) and subtracts it so
// the domain floor lands at the player's feet under either position
// convention; the global view.position is never changed. The floor
// follows height fast (tau 0.15) in every anchor mode, separate from
// horizontal anchoring; the domain bearing is locked at activation
// and never follows camera direction. A readable inner floor disc
// (r~3, higher alpha/contrast) sits under the player and stepping
// stones connect the feet to the hero plinth. Every motif declares
// SceneInfo::baseY (authored local base); grounded heroes are rooted
// at -baseY*scale so no hero sinks into or floats above the domain
// floor (sky heroes stay sky).
// The domain widens per quality tier (radius 11/16/21/27) with an
// Ultra double perimeter ring, big gradient dome, dense stars/nebula,
// companion moon/planet, shooting stars and a concentric/radial floor
// motif with reflection + footsteps. Budget split hero/domain/
// particle = 40/40/20 of the 88% scene budget, each share filled to
// ~92% with layered detail (see LowPoly3D.hpp).
// Each catalog song gets a visually distinct low-poly scene (own palette,
// geometry and motif) built from LowPoly3D primitives into the existing
// quad-soup pipeline via the emit callback (see LowPoly3D.hpp header for
// the renderAmbient adapter). Shared systems: deterministic particles,
// beat pulse, song-phase scaling, quality-tier tessellation + hard quad
// budget, and a compact near-player variant for caves / underwater.
//
// Local scene space: +X right, +Y up, +Z away from the player (forward).
// Stage scenes sit ahead of the player; Surround scenes ring the player;
// Overhead scenes float ahead and above. Cave/Underwater variants shrink
// the whole scene to a compact near-player anchor (scale x0.38, distance
// capped) so it fits inside a cave chamber / reads through water fog,
// with variant dressing (crystals / bubbles) and a palette tint.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "LowPoly3D.hpp"
#include "SpecialEnvironment.hpp"

namespace lyra_special {

namespace lp = lyra_lowpoly;
using lp::Builder;
using lp::Color;
using lp::Transform;
using lp::Vec;

enum class Motif {
  MoonlightPiano, SakuraPiano, WeddingAisle, EventHorizon, StormDeck,
  RisingTide, LunarOrbit, PlanetDrift, OperaStage, SketchWorld,
  NeonHighway, DiscoOrbit, GoldenCarousel, MidnightMirror, BloomField,
  StarlightDance, RainyPiano, FallenKingdom, StarVault, EmberHeart,
  PainForge, PaperSky, LostCity, DesertRoad, IcePalace, CoralStage,
  MagicCarpet, MarigoldBridge, CasitaRooms, GoldenStage, Incursion
};
enum class Placement { Stage, Surround, Overhead, SkyEvent };
enum class Variant { Normal, Cave, Underwater };

struct SceneInfo {
  Motif motif;
  std::array<Color, 4> palette;  // primary, secondary, accent, deep
  Placement placement;
  float distance;  // base anchor distance ahead (Stage/Overhead)
  float height;    // base anchor height above player feet (sky/hover)
  float scale;     // base scene scale
  // Beta5 baseY contract: authored local Y of the hero model's lowest
  // structural base (stage floor, piano ring, road plane, mirror
  // frame, palace foot, ...), including the luxury/detail pass.
  // Grounded heroes root at -baseY*scale (heroOffset), so the base
  // lands exactly on the domain floor at any size/phase/breathing
  // scale (renderScene compensates the root by the same factor).
  // Sky heroes declare their lowest point too and stay above it.
  float baseY;
};

// Palettes are signature looks (color setting 0); every primary differs.
inline constexpr std::array<SceneInfo, kCount> kScenes{{
    {Motif::MoonlightPiano, {{{.62f,.72f,1.f},{.92f,.95f,1.f},{.35f,.45f,.85f},{.10f,.12f,.28f}}}, Placement::Stage, 16, 3.2f, 1.0f, -1.78f},
    {Motif::SakuraPiano, {{{1.f,.62f,.78f},{1.f,.88f,.92f},{.55f,.85f,.55f},{.30f,.16f,.22f}}}, Placement::Stage, 15, 3.0f, 1.0f, -1.78f},
    {Motif::WeddingAisle, {{{1.f,.90f,.72f},{1.f,.98f,.94f},{.95f,.55f,.60f},{.42f,.30f,.22f}}}, Placement::Stage, 17, 2.6f, 1.05f, -2.11f},
    {Motif::EventHorizon, {{{1.f,.58f,.18f},{1.f,.85f,.45f},{.65f,.35f,1.f},{.02f,.02f,.05f}}}, Placement::Overhead, 20, 8.0f, 1.25f, -1.87f},
    {Motif::StormDeck, {{{.25f,.55f,.75f},{.85f,.92f,.95f},{.55f,.38f,.22f},{.08f,.14f,.22f}}}, Placement::Stage, 18, 2.4f, 1.15f, -2.3f},
    {Motif::RisingTide, {{{.20f,.75f,.80f},{.65f,.95f,.95f},{.15f,.45f,.85f},{.04f,.18f,.30f}}}, Placement::Stage, 17, 2.2f, 1.1f, -3.8f},
    {Motif::LunarOrbit, {{{.85f,.88f,.95f},{1.f,.80f,.45f},{.45f,.60f,1.f},{.08f,.10f,.24f}}}, Placement::Overhead, 18, 7.0f, 1.1f, -2.5f},
    {Motif::PlanetDrift, {{{.95f,.55f,.35f},{.55f,.75f,1.f},{.90f,.85f,.65f},{.10f,.08f,.20f}}}, Placement::Overhead, 19, 7.5f, 1.15f, -3.35f},
    {Motif::OperaStage, {{{.72f,.12f,.22f},{.95f,.75f,.35f},{.98f,.92f,.85f},{.20f,.05f,.10f}}}, Placement::Stage, 17, 3.4f, 1.1f, -2.45f},
    {Motif::SketchWorld, {{{.96f,.96f,.94f},{.25f,.25f,.30f},{.85f,.30f,.35f},{.55f,.58f,.62f}}}, Placement::Stage, 15, 3.0f, 1.0f, -2.f},
    {Motif::NeonHighway, {{{1.f,.20f,.65f},{.15f,.85f,1.f},{.55f,.25f,1.f},{.05f,.04f,.16f}}}, Placement::Stage, 16, 2.2f, 1.1f, -2.39f},
    {Motif::DiscoOrbit, {{{.80f,.85f,1.f},{1.f,.45f,.85f},{.40f,.95f,.90f},{.16f,.10f,.30f}}}, Placement::Overhead, 15, 6.5f, 1.05f, -2.7f},
    {Motif::GoldenCarousel, {{{.98f,.72f,.25f},{.85f,.25f,.35f},{1.f,.92f,.70f},{.35f,.18f,.10f}}}, Placement::Stage, 16, 2.8f, 1.05f, -2.35f},
    {Motif::MidnightMirror, {{{.45f,.55f,.95f},{.85f,.90f,1.f},{.65f,.40f,.95f},{.06f,.07f,.18f}}}, Placement::Surround, 0, 0.6f, 1.0f, -1.4f},
    {Motif::BloomField, {{{.95f,.45f,.75f},{1.f,.80f,.35f},{.45f,.85f,.40f},{.16f,.32f,.14f}}}, Placement::Surround, 0, 0.4f, 1.05f, -0.40f},
    {Motif::StarlightDance, {{{.55f,.70f,1.f},{1.f,.85f,.55f},{.95f,.65f,.85f},{.10f,.12f,.30f}}}, Placement::Stage, 15, 1.8f, 1.0f, -2.38f},
    {Motif::RainyPiano, {{{.45f,.60f,.85f},{.80f,.88f,.98f},{.30f,.35f,.55f},{.12f,.15f,.26f}}}, Placement::Stage, 15, 2.8f, 1.0f, -1.85f},
    {Motif::FallenKingdom, {{{.75f,.68f,.55f},{.95f,.80f,.35f},{.55f,.20f,.25f},{.22f,.20f,.18f}}}, Placement::Stage, 19, 3.0f, 1.2f, -2.3f},
    {Motif::StarVault, {{{.70f,.60f,1.f},{1.f,.95f,.75f},{.35f,.65f,1.f},{.05f,.05f,.18f}}}, Placement::Surround, 0, 0.4f, 1.15f, 0.0f},
    {Motif::EmberHeart, {{{.95f,.30f,.18f},{1.f,.60f,.20f},{.65f,.12f,.20f},{.16f,.04f,.06f}}}, Placement::Stage, 15, 3.6f, 1.0f, -2.98f},
    {Motif::PainForge, {{{1.f,.45f,.10f},{.95f,.75f,.30f},{.45f,.45f,.52f},{.10f,.09f,.10f}}}, Placement::Stage, 15, 2.6f, 1.05f, -2.29f},
    {Motif::PaperSky, {{{.98f,.95f,.88f},{.65f,.82f,1.f},{1.f,.65f,.55f},{.35f,.45f,.65f}}}, Placement::Overhead, 16, 6.0f, 1.05f, -3.2f},
    {Motif::LostCity, {{{.35f,.80f,.85f},{.85f,.90f,.95f},{.25f,.35f,.55f},{.08f,.12f,.20f}}}, Placement::Stage, 18, 2.8f, 1.15f, -2.5f},
    {Motif::DesertRoad, {{{.98f,.62f,.30f},{.95f,.82f,.55f},{.35f,.65f,.40f},{.40f,.22f,.14f}}}, Placement::Stage, 17, 2.2f, 1.1f, -2.575f},
    {Motif::IcePalace, {{{.65f,.90f,1.f},{.92f,.98f,1.f},{.45f,.70f,1.f},{.14f,.28f,.48f}}}, Placement::Stage, 17, 3.0f, 1.15f, -2.5f},
    {Motif::CoralStage, {{{1.f,.50f,.45f},{.30f,.90f,.80f},{1.f,.80f,.35f},{.05f,.25f,.35f}}}, Placement::Surround, 0, 1.6f, 1.05f, -1.65f},
    {Motif::MagicCarpet, {{{.55f,.30f,.85f},{.95f,.75f,.30f},{.85f,.25f,.40f},{.16f,.10f,.34f}}}, Placement::Stage, 16, 3.4f, 1.1f, -3.9f},
    {Motif::MarigoldBridge, {{{1.f,.55f,.08f},{1.f,.78f,.20f},{.85f,.25f,.45f},{.28f,.10f,.16f}}}, Placement::Stage, 17, 2.6f, 1.1f, -2.9f},
    {Motif::CasitaRooms, {{{.95f,.55f,.30f},{.30f,.80f,.65f},{.95f,.80f,.35f},{.35f,.20f,.14f}}}, Placement::Stage, 16, 3.0f, 1.1f, -2.35f},
    {Motif::GoldenStage, {{{1.f,.78f,.22f},{1.f,.95f,.65f},{.90f,.55f,.15f},{.32f,.20f,.06f}}}, Placement::Stage, 16, 3.2f, 1.1f, -2.56f},
    // Incursion (Beta9 sky event): distance/height are the nominal
    // chorus collision point (46 ahead, 30 up, ~55 blocks away);
    // scale/baseY are nominal only -- no hero model or grounded base.
    {Motif::Incursion, {{{.42f,.28f,1.f},{.25f,.90f,1.f},{1.f,.38f,.62f},{.03f,.02f,.10f}}}, Placement::SkyEvent, 54.9f, 30.f, 1.0f, -2.6f},
}};

// Beta9 Incursion sky-event constants (renderScene only; stored
// settings are never rewritten to these). Peak planet radii 28 / 24;
// the timeline starts them tiny/far (angular diameter ~4 degrees,
// perspective-scaled, centres ~85 blocks out so fog cannot eat a
// literal hundreds-of-blocks approach) and grows them exponentially
// to ~51 / ~43 degrees at the chorus collision (46 ahead / 30 up).
inline constexpr int kIncursionTier = 3;
inline constexpr int kIncursionBudget = 3600;      // full Ultra cap
inline constexpr float kIncursionSkyRadius = 78.f;  // sky dome radius
inline constexpr float kIncursionPlanetRadius = 28.f;   // primary peak
inline constexpr float kIncursionPlanetRadiusB = 24.f;  // secondary peak
inline constexpr float kIncursionCollisionAhead = 46.f;
inline constexpr float kIncursionCollisionUp = 30.f;
inline constexpr float kIncursionCompactScale = 0.15f;  // cave/water:
// sky radius ~11.7, planet radius ~3.3, collision ~8 blocks away
// (same angular size, chamber-fit distances, Ultra budget kept)
inline constexpr int kIncursionLockedPct = 300;  // reported eff. pct
inline constexpr int kIncursionFestivityFloor = 100;
inline constexpr int kIncursionDensityFloor = 100;

inline const SceneInfo& sceneInfo(int index) {
  return kScenes[size_t(std::clamp(index, 0, kCount - 1))];
}

// Color setting 0 = signature palette; 1..5 blend toward a hue family and
// rotate roles, keeping the scene readable at every setting.
inline std::array<Color, 4> paletteFor(int index, int colorSetting,
                                       Variant variant = Variant::Normal) {
  auto pal = sceneInfo(index).palette;
  static constexpr std::array<Color, 5> kFamilies{{
      {1.f, .55f, .30f}, {.30f, .65f, 1.f}, {.70f, .40f, 1.f},
      {.35f, .95f, .55f}, {.92f, .94f, .98f}}};
  const int c = std::clamp(colorSetting, 0, 5);
  if (c > 0) {
    for (int i = 0; i < 3; ++i)
      pal[size_t(i)] = lp::blendColor(pal[size_t((i + c) % 3)],
                                      kFamilies[size_t(c - 1)], .38f);
  }
  if (variant == Variant::Underwater)
    for (auto& col : pal) col = lp::blendColor(col, {.10f, .45f, .55f}, .30f);
  if (variant == Variant::Cave)
    for (auto& col : pal) col = lp::blendColor(col, {.30f, .22f, .16f}, .22f);
  return pal;
}


// ---------------------------------------------------------------------------
// 1.9.9 Beta2 global special settings (internal contract; defaults match
// DefaultSettings specialGlobalProfile / SettingsReset ordinary profile).
struct GlobalSettings {
  int anchorMode = 0;       // 0 world-locked, 1 follow, 2 orbit
  int followDistance = 18;  // blocks before a world-locked scene glides
  int festivity = 100;      // 0..200 companions / chorus burst density
  int glowLuxury = 100;     // 0..200 luxury glow strength
  int intro = 1;            // cinematic intro reveal + floating title
  int chorusMoment = 1;     // distinct burst on entering chorus
  int floorReflection = 1;  // mirrored floor sheen (stage scenes)
  int coverColor = 1;       // blend cover-art palette into accent
  int animSpeed = 100;      // 25..200 global animation speed
  // Beta3 "Domain" (settings wiring uses these exact names).
  int domain = 1;           // player-centred domain layers on/off
  int domainRadius = 100;   // 50..300 percent domain radius scale
  int heroDistance = 100;   // 50..300 percent hero offset scale
  int perimeterWave = 1;    // light wave travelling the perimeter
  int footsteps = 1;        // footstep ripples at the player's feet
  // Beta6 user-set markers. 1 (default for direct callers) = the value
  // above is explicit and always wins. 0 = untouched: renderScene
  // resolves the per-quality default for the scene tier instead.
  int domainRadiusUserSet = 1;
  int heroDistanceUserSet = 1;
  bool operator==(const GlobalSettings&) const = default;
};
inline GlobalSettings clampGlobal(GlobalSettings g) {
  g.anchorMode = std::clamp(g.anchorMode, 0, 2);
  g.followDistance = std::clamp(g.followDistance, 6, 48);
  g.festivity = std::clamp(g.festivity, 0, 200);
  g.glowLuxury = std::clamp(g.glowLuxury, 0, 200);
  g.intro = g.intro ? 1 : 0;
  g.chorusMoment = g.chorusMoment ? 1 : 0;
  g.floorReflection = g.floorReflection ? 1 : 0;
  g.coverColor = g.coverColor ? 1 : 0;
  g.animSpeed = std::clamp(g.animSpeed, 25, 200);
  g.domain = g.domain ? 1 : 0;
  g.domainRadius = std::clamp(g.domainRadius, 50, 300);
  g.heroDistance = std::clamp(g.heroDistance, 50, 300);
  g.perimeterWave = g.perimeterWave ? 1 : 0;
  g.footsteps = g.footsteps ? 1 : 0;
  g.domainRadiusUserSet = g.domainRadiusUserSet ? 1 : 0;
  g.heroDistanceUserSet = g.heroDistanceUserSet ? 1 : 0;
  return g;
}

// Beta6 per-quality defaults: untouched domain radius / hero distance
// follow the scene tier (0 Low .. 3 Ultra) in 50-point steps; the old
// flat 100 default becomes the Low default. The scene tier already
// encodes globalVisualQuality (presets write lyricQualityProfile /
// lyricFxQuality; Custom=3 resolves through those sub-settings, Ultra
// =4 maps to tier 3), and adaptive pressure may lower the tier -- an
// untouched domain then shrinks with the budget, which is intended.
inline constexpr std::array<int, 4> kQualityDefaultPct{100, 150, 200, 250};
inline int qualityDefaultPct(int tier) {
  return kQualityDefaultPct[size_t(std::clamp(tier, 0, 3))];
}
inline int effectiveDomainRadiusPct(const GlobalSettings& g, int tier) {
  return g.domainRadiusUserSet ? std::clamp(g.domainRadius, 50, 300)
                                : qualityDefaultPct(tier);
}
inline int effectiveHeroDistancePct(const GlobalSettings& g, int tier) {
  return g.heroDistanceUserSet ? std::clamp(g.heroDistance, 50, 300)
                                : qualityDefaultPct(tier);
}
// Soft-compressed block scaling: percent stays monotonic and every
// 50-point step is felt, but 250/300 do not push the perimeter/hero
// past readable range (linear Ultra 250 would be a 67-block radius
// and a ~30-block hero). Factors: domain 100/150/200/250/300 ->
// 1.00/1.34/1.65/1.93/2.20; hero -> 1.00/1.29/1.54/1.76/1.98.
inline float domainScaleForPct(int pct) {
  return std::pow(float(std::clamp(pct, 50, 300)) / 100.f, 0.72f);
}
inline float heroScaleForPct(int pct) {
  return std::pow(float(std::clamp(pct, 50, 300)) / 100.f, 0.62f);
}
inline constexpr float kDomainRadiusCap = 58.f;  // was 38 (Beta5)
inline constexpr float kHeroDistanceCap = 30.f;  // was 22 (Beta5)

// Song phase with a bridge estimate (Beta2): progress + energy only, like
// the Beta1 Phase in SpecialEnvironment.hpp, plus a mid-song energy dip
// window read as bridge. Preview (progress .5, energy floored) = chorus.
enum class Phase2 { Intro, Verse, Chorus, Bridge, Outro };
inline Phase2 phase2For(float progress01, float energy01, bool playing) {
  if (!playing) return Phase2::Intro;
  const float p = std::clamp(progress01, 0.f, 1.f);
  const float e = std::clamp(energy01, 0.f, 1.f);
  if (p >= 0.88f) return Phase2::Outro;
  if (p < 0.10f && e < 0.75f) return Phase2::Intro;
  if (p >= 0.56f && p <= 0.72f && e < 0.55f) return Phase2::Bridge;
  if (e >= 0.62f) return Phase2::Chorus;
  if (p >= 0.32f && p <= 0.78f && e >= 0.45f) return Phase2::Chorus;
  return p < 0.16f ? Phase2::Intro : Phase2::Verse;
}
inline float phase2Scale(Phase2 p) {
  switch (p) {
    case Phase2::Intro: return 0.65f;
    case Phase2::Verse: return 0.88f;
    case Phase2::Chorus: return 1.16f;
    case Phase2::Bridge: return 0.95f;
    case Phase2::Outro: return 0.72f;
  }
  return 1.f;
}
// Beta11 preview scrub energy: representative song energy for a
// scrubbed preview progress, so phase/energy both read from the
// scrub position (intro calm, verse low, chorus peak, bridge dip,
// outro settle). Smoothstep between keys; .25 -> verse energy,
// .5/.75 -> chorus energy, matching the Verse/Chorus toggle.
inline float previewEnergyForProgress(float progress01) {
  static constexpr std::array<std::array<float, 2>, 9> kKeys{{
      {{0.f, .35f}}, {{.10f, .38f}}, {{.25f, .38f}}, {{.40f, .62f}},
      {{.50f, .80f}}, {{.65f, .85f}}, {{.72f, .55f}}, {{.80f, .75f}},
      {{1.f, .35f}}}};
  const float p = std::clamp(progress01, 0.f, 1.f);
  for (size_t i = 1; i < kKeys.size(); ++i) {
    if (p <= kKeys[i][0]) {
      const float u = (p - kKeys[i - 1][0]) /
                      std::max(1e-5f, kKeys[i][0] - kKeys[i - 1][0]);
      const float sm = u * u * (3.f - 2.f * u);
      return kKeys[i - 1][1] + (kKeys[i][1] - kKeys[i - 1][1]) * sm;
    }
  }
  return kKeys.back()[1];
}
// Beta4 seamless helpers (ordinary scenes only; Incursion never
// reads phaseSmooth/chorus01 and its golden output is unchanged).
inline float polarBearing(float dx, float dz) {
  return std::atan2(dz, dx);
}
inline float phaseSmoothStep(float current, float target, float dt) {
  const float k = dt <= 0.f ? 0.f
      : 1.f - std::exp(-std::clamp(dt, 0.f, 0.2f) / 0.9f);
  return current + (target - current) * k;
}
// Beta11: preview phase follows the Verse/Chorus toggle / scrub
// with a short tau (explicit user action must feel immediate, not
// glide for ~2 s at the song tau); song phase keeps 0.9 s.
inline float phaseSmoothStepTau(float current, float target, float dt,
                                float tau) {
  const float k = dt <= 0.f ? 0.f
      : 1.f - std::exp(-std::clamp(dt, 0.f, 0.2f) / tau);
  return current + (target - current) * k;
}
// Continuous chorus amount from the smoothed phase scale: 0 at or
// below Verse (0.88), 1 at Chorus (1.16), smoothstep between.
inline float chorus01ForPhaseSmooth(float phaseSmooth) {
  const float u = std::clamp((phaseSmooth - 0.88f) / 0.28f, 0.f, 1.f);
  return u * u * (3.f - 2.f * u);
}
// Particle cycle wrap fade with a floor: a wrapping particle never
// pops from full alpha to zero (or the reverse) in one frame.
inline float cycleFade01(float cycle) {
  const float c = cycle - std::floor(cycle);
  return 0.15f + 0.85f * std::sin(c * 3.14159265f);
}
// Compact cave/water near fade: particles close to the player fade
// toward the same floor instead of filling the chamber face-on.
// Normal variant is exactly 1 (unchanged).
inline float compactNearFade01(float r, bool compact) {
  if (!compact) return 1.f;
  return 0.15f + 0.85f *
      std::clamp((r - 2.2f) / 1.8f, 0.f, 1.f);
}
// Beta10 seamless helpers (ordinary scenes only; Incursion keeps the
// exact legacy phase/pulse/fade behaviour and never reads these).
// Chorus hysteresis: enter at energy >= 0.62, exit only below 0.54,
// so energy oscillating 0.58-0.66 cannot retrigger the chorus
// moment. The mid-song chorus estimate (progress .32-.78, energy
// >= .45) is retained; bridge/outro/intro precedence is unchanged
// except a latched chorus at >= .54 is not stolen by the bridge dip
// window (which needs energy < .55).
inline Phase2 phase2ForHysteresis(float progress01, float energy01,
                                  bool playing, bool wasChorus) {
  if (!playing) return Phase2::Intro;
  const float p = std::clamp(progress01, 0.f, 1.f);
  const float e = std::clamp(energy01, 0.f, 1.f);
  if (p >= 0.88f) return Phase2::Outro;
  if (p < 0.10f && e < 0.75f) return Phase2::Intro;
  if (wasChorus && e >= 0.54f) return Phase2::Chorus;
  if (p >= 0.56f && p <= 0.72f && e < 0.55f) return Phase2::Bridge;
  if (e >= 0.62f) return Phase2::Chorus;
  if (p >= 0.32f && p <= 0.78f && e >= 0.45f) return Phase2::Chorus;
  return p < 0.16f ? Phase2::Intro : Phase2::Verse;
}
// Chorus pulse envelope step: the target is set to 1 on chorus
// entry and decays with the legacy 1.35s tau; the pulse itself
// attacks toward it with tau 0.45s, so at 60fps the first frame
// moves ~0.036 (mega swell step ~0.36%, pulse step ~0.016) instead
// of the old instant +10% mega scale / +0.45 pulse step. Peak is
// ~0.58 at ~0.65s, then it settles with the target.
inline float chorusPulseStep(float pulse, float target, float dt) {
  const float k = dt <= 0.f ? 0.f
      : 1.f - std::exp(-std::clamp(dt, 0.f, 0.2f) / 0.45f);
  return pulse + (target - pulse) * k;
}
// Seek smoothing for the world envelope / progress (tau 0.6s): a
// seek glides the world instead of snapping mega scale/alpha; a new
// song / preview inits at the target immediately (caller-owned
// AnchorState handles the init, this is only the step).
inline float worldSmoothStep(float current, float target, float dt) {
  const float k = dt <= 0.f ? 0.f
      : 1.f - std::exp(-std::clamp(dt, 0.f, 0.2f) / 0.6f);
  return current + (target - current) * k;
}
// Unified outro amount: every OutroKind settles from 86% progress
// (alpha settle in worldFrame; geometry kind retained), full at
// 100%. Smoothstep, so the 86-88% onset is gentle.
inline float outroUForProgress(float progress01) {
  const float ou = std::clamp((progress01 - .86f) / .14f, 0.f, 1.f);
  return ou * ou * (3.f - 2.f * ou);
}
// Compact blend near fade: compact01 0 (normal, exactly 1) .. 1
// (full compact floor), so cave/underwater entry/exit fades near
// geometry in step with the 0.8-1.2s compact blend instead of
// stepping when the variant flips.
inline float compactNearFade01(float r, float compact01) {
  const float c = std::clamp(compact01, 0.f, 1.f);
  if (c <= 0.f) return 1.f;
  const float full = 0.15f + 0.85f *
      std::clamp((r - 2.2f) / 1.8f, 0.f, 1.f);
  return 1.f - c * (1.f - full);
}
// Single crossfade curve (ordinary): smoothstep of the controller's
// linear fade progress, used for scene alpha so shown-in, leaving-
// out and (via the parent snippet) ambient return share one curve.
// fade 0 -> 0, .5 -> .5, 1 -> 1 exactly.
inline float crossfadeCurve01(float fade) {
  const float f = std::clamp(fade, 0.f, 1.f);
  return f * f * (3.f - 2.f * f);
}
// Alpha-first density: fill density follows the curved fade but
// lags alpha (density = .45 + .55 * curve^1.3), so a crossfading
// scene is present-but-thin early and only reaches full density as
// its alpha completes; a leaving scene thins as it fades. Exactly
// 1 at fade 1 (steady state counts unchanged).
inline float crossfadeDensity01(float fade) {
  const float c = crossfadeCurve01(fade);
  return .45f + .55f * std::pow(c, 1.3f);
}
// Per-unit fade-in when a fill target rises: units are emitted in
// deterministic order; a unit at layer-fraction `frac` fades over a
// 0.25-wide band behind the smoothed reveal fraction, floor 0.10,
// instead of popping in at full alpha the frame the target grows.
// reveal >= 1 (steady state) is exactly 1 for every unit.
inline float unitReveal01(float frac, float reveal01) {
  if (reveal01 >= 1.f) return 1.f;
  const float u = std::clamp((reveal01 + .12f - frac) / .25f,
                             0.f, 1.f);
  return .10f + .90f * (u * u * (3.f - 2.f * u));
}
// Lower-zone / near-ground dim inside the world build (ordinary):
// ground detail close to the player sits in the HUD/hotbar band, so
// it is pulled toward 0.45x at the centre, easing to 1x by 55% of
// the ground radius. Far terrain is exactly 1.
inline float hudNearDim01(float r, float groundR) {
  if (groundR <= 0.f) return 1.f;
  const float u = std::clamp(r / (.55f * groundR), 0.f, 1.f);
  return .45f + .55f * (u * u * (3.f - 2.f * u));
}
// Quiet verse / chorus reveal factors (ordinary, chorus01 0 verse
// .. 1 chorus, already smoothed): verse world alpha sits at 0.86x
// and mega scale at 0.94x, opening gradually to exactly 1x in the
// chorus. Measured in smoke (verse vs chorus exposure/angular).
inline float verseAlpha01(float chorus01) {
  return .86f + .14f * std::clamp(chorus01, 0.f, 1.f);
}
inline float verseScale01(float chorus01) {
  return .94f + .06f * std::clamp(chorus01, 0.f, 1.f);
}
inline const char* phase2Name(Phase2 p) {
  switch (p) {
    case Phase2::Intro: return "intro";
    case Phase2::Verse: return "verse";
    case Phase2::Chorus: return "chorus";
    case Phase2::Bridge: return "bridge";
    case Phase2::Outro: return "outro";
  }
  return "?";
}

enum class MotifGroup { Piano, Sky, Stage, Surround, Journey, Incursion };
inline MotifGroup motifGroup(int index) {
  if (isIncursion(index)) return MotifGroup::Incursion;
  switch (std::clamp(index, 0, kCount - 1)) {
    case 0: case 1: case 16: return MotifGroup::Piano;
    case 3: case 6: case 7: case 11: case 18: case 21:
      return MotifGroup::Sky;
    case 13: case 14: case 25: return MotifGroup::Surround;
    case 10: case 23: case 26: return MotifGroup::Journey;
    default: return MotifGroup::Stage;
  }
}

// Hero offset in the domain frame (x lateral, y height, z ahead).
// Beta3: the domain centre is the player origin; the hero sits 10-14
// blocks ahead (scaled by heroDistance% and the per-song distance
// setting), lateral offset reduced to ~0.6x of Beta2 so the hero reads
// as part of the domain, never inside the lyric/instrument plane.
inline Vec heroOffset(int index, Variant variant, float lyricDistance,
                      int envDistancePct, int heroDistancePct) {
  const SceneInfo& info = sceneInfo(index);
  const bool compact = variant != Variant::Normal;
  if (isIncursion(index)) {
    // Beta9 sky event: there is no hero, so this does NOT place
    // anything -- renderScene builds the event around the player
    // from the locked bearing. The offset returned is the nominal
    // collision point (46 ahead / 30 up, compact-scaled in
    // cave/underwater) so anchor diagnostics stay sane; stored
    // env/global distance is ignored (not mutated).
    (void)lyricDistance; (void)envDistancePct; (void)heroDistancePct;
    const float k = compact ? kIncursionCompactScale : 1.f;
    return {0.f, kIncursionCollisionUp * k, kIncursionCollisionAhead * k};
  }
  const MotifGroup group = motifGroup(index);
  if (info.placement == Placement::Surround) {
    // Beta5 baseY contract: surround heroes ring the player from the
    // domain floor (mirror frame / bloom stems / coral roots / Star
    // Vault arc feet + centre crystal all land on the floor).
    float height = -info.baseY * info.scale;
    if (compact) height = std::min(height * 0.5f, 1.4f);
    return {0, height, 0};
  }
  float dist = std::clamp(info.distance * 0.72f, 10.f, 14.f) *
               heroScaleForPct(heroDistancePct) *
               float(envDistancePct) / 100.f;
  // Lyric plane protection unchanged (lower bound); cap raised so
  // 250/300 percent (and env distance) still move the hero.
  dist = std::clamp(dist, lyricDistance + 3.5f, kHeroDistanceCap);
  // Beta5 baseY contract: every grounded hero roots at -baseY*scale
  // so its authored base (piano ring, stage floor, road plane, ship
  // hull, wave wall, bridge candles, carpet palace foot, ember halo
  // ring, ...) lands exactly on the domain floor (y=0 at the player's
  // feet) -- no per-motif height table to drift (Beta4 Desert Road
  // sank -0.32*scale, Rising Tide far more). Sky heroes keep their
  // altitude; the carpet still flies above its grounded palaces and
  // the ember heart floats inside its floor-standing halo ring.
  float height = -info.baseY * info.scale;
  float lateral = 0.96f;  // Beta2 1.6 * 0.6
  switch (group) {
    case MotifGroup::Piano: lateral = 0.72f; break;
    case MotifGroup::Sky: height = info.height + 2.0f; lateral = 1.32f; break;
    case MotifGroup::Journey: lateral = 0.f; break;
    default: break;
  }
  if (compact) {  // cave/underwater: domain shrinks to fit, not tiny
    dist = std::min(dist, 6.5f);
    // Hero scale is x0.38 compact, so the grounded height shrinks with
    // it; sky heroes come down to chamber height instead of clipping.
    height = group == MotifGroup::Sky ? std::min(height * 0.18f, 1.4f)
                                      : height * 0.42f;
    lateral *= 0.4f;
  }
  return {lateral, height, dist};
}
// Grounded heroes stand on the domain floor (plinth + contact shadow,
// near-zero idle float, baseY root compensation). Sky heroes keep a
// visible hover; the Star Vault dome is grounded (arc feet + crystal
// on the floor) even though it is a sky motif.
inline bool heroGrounded(int index) {
  // Beta9: the Incursion sky event has no grounded hero/base at all.
  if (isIncursion(index)) return false;
  return motifGroup(index) != MotifGroup::Sky || index == 18;
}
// World Y of a hero's authored base relative to the domain floor at
// nominal scale (0 = exactly on the floor, >0 = hovering above it).
inline float heroBaseAboveFloor(int index) {
  const SceneInfo& info = sceneInfo(index);
  return heroOffset(index, Variant::Normal, 2.8f, 100, 100).y +
         info.baseY * info.scale;
}

// Beta5 eye-offset auto-calibration (domain anchor ONLY; the global
// view.position is never modified). Beta4 assumed view.position =
// feet and the domain floor rendered at head height on device, so the
// position is eye/centre. In first person the camera sits at the eye:
//   view.position = feet  -> cameraY - positionY ~= +1.62 (eye height)
//   view.position = eye   -> cameraY - positionY ~= 0
//   view.position = centre-> in between
// The offset to SUBTRACT from view.position.y to reach the feet is
// clamp(1.62 - (cameraY - positionY), 0, 1.62), which lands the floor
// at the feet under every convention. Only first-person-ish samples
// calibrate (camera within 0.75 blocks horizontally of the player and
// within 2.2 vertically); third-person / cinematic cameras are
// ignored and the last good offset is kept. The first good sample
// snaps (no floor glide on activation); later samples smooth with
// tau 0.35 s so crouch/swim transients cannot yank the floor. Before
// any sample the offset defaults to the full eye height, matching the
// device evidence (position = eye), so a third-person start is still
// grounded; a first-person frame corrects it immediately if the
// convention ever differs.
inline constexpr float kEyeHeight = 1.62f;
struct EyeOffsetCalibrator {
  float offset = kEyeHeight;  // subtract from view.position.y -> feet
  bool calibrated = false;
  static bool firstPersonish(Vec player, Vec camera) {
    if (!std::isfinite(player.x + player.y + player.z + camera.x +
                       camera.y + camera.z))
      return false;
    const float dx = camera.x - player.x, dz = camera.z - player.z;
    return dx * dx + dz * dz <= 0.75f * 0.75f &&
           std::abs(camera.y - player.y) <= 2.2f;
  }
  static float targetFor(Vec player, Vec camera) {
    return std::clamp(kEyeHeight - (camera.y - player.y), 0.f, kEyeHeight);
  }
  // Instant offset for stateless callers (preview/smoke): calibrated
  // from this frame when first-person-ish, else the eye default.
  static float instantOffset(Vec player, Vec camera) {
    return firstPersonish(player, camera) ? targetFor(player, camera)
                                          : kEyeHeight;
  }
  bool observe(Vec player, Vec camera, float dt) {
    if (!firstPersonish(player, camera)) return false;
    const float target = targetFor(player, camera);
    if (!calibrated) {
      offset = target;
      calibrated = true;
    } else if (dt > 0.f) {
      const float k = 1.f - std::exp(-std::clamp(dt, 0.f, 0.2f) / 0.35f);
      offset = std::clamp(offset + (target - offset) * k, 0.f, kEyeHeight);
    }
    return true;
  }
  Vec feet(Vec player) const { return {player.x, player.y - offset, player.z}; }
};

inline float worldUForProgress(float progress);  // defined below

// Domain-centred anchor state, owned by the caller (one per shown/leaving
// slot). Beta5 splits vertical from horizontal: the domain floor is at
// the player's feet (Input::player is view.position, corrected by the
// eye-offset calibration above) and its
// height follows the player fast (tau kVerticalTau) in EVERY mode,
// world-locked included, so jumping/flying/stairs keep the floor under
// the player. Horizontally per mode: world = XZ locked at activation
// + leash glide; follow = XZ lagged chase of the player; orbit = XZ
// player-centred with the hero circling. The domain bearing is locked
// at activation (re-locked only on teleport) and NEVER follows camera
// direction: turning the camera does not swing the domain, in follow
// mode too. Special-to-special keeps the shared domain centre and
// glides only the hero; teleport glides the whole domain with an alpha
// dip; pause freezes anchor, intro, chorus and footstep ripples.
struct AnchorState {
  struct Ripple { Vec pos{}; float age = 0; };
  bool ready = false;
  int index = -1;
  Vec origin{};       // domain-centre target (lock / leash point)
  Vec center{};       // smoothed domain centre (player origin)
  Vec lockedFwd{0, 0, 1};  // domain bearing (hero direction)
  Vec pos{};          // smoothed hero root (world)
  Vec fwd{0, 0, 1};   // smoothed hero forward (horizontal)
  Vec prevPlayer{};   // previous feet position (calibrated)
  Vec lastFeet{};     // latest calibrated feet position
  bool hasPrev = false;
  EyeOffsetCalibrator eyeCal;  // Beta5: view.position -> feet offset
  float introAge = 0;
  float chorusPulse = 0;
  float reanchor = 0;
  float orbitAngle = 0;
  float stepAccum = 0;
  std::array<Ripple, 6> ripples{};
  int rippleCount = 0;
  Phase2 phase = Phase2::Intro;
  float phaseSmooth = 0.65f;  // Beta4 ordinary-only, init at target
  bool phaseSmoothInit = false;
  // Beta10 seamless (ordinary only; Incursion keeps legacy exact):
  float chorusTarget = 0;     // pulse envelope target (decay 1.35s)
  bool chorusLatch = false;   // hysteresis state (enter .62/exit .54)
  float worldUSmooth = 1.f;   // seek-smoothed world envelope
  float progressSmooth = 0.f; // seek-smoothed progress (outro)
  bool worldSmoothInit = false;
  float compact01 = 0.f;      // cave/underwater blend 0..1
  bool compactLatch = false;  // variant hysteresis latch
  float variantDwell = 0.f;   // sustained raw-variant time
  Variant variantKind = Variant::Normal;      // dressing shown
  Variant variantPrevKind = Variant::Normal;  // dressing leaving
  float variantKindBlend = 1.f;               // kind crossfade
  float fillSmooth01 = 1.f;   // smoothed fill fraction (unit fade)
  bool fillInit = false;
  bool wasPreview = false;    // Beta11 preview->real re-lock edge

  // World/scene reset keeps the calibration: the view.position
  // convention does not change across worlds or songs.
  void reset() {
    const EyeOffsetCalibrator keep = eyeCal;
    *this = AnchorState{};
    eyeCal = keep;
  }

  struct Input {
    int index = 0;
    Vec player{};              // view.position (eye/centre, calibrated)
    Vec camera{};              // raw camera position (calibration only)
    bool hasCamera = false;
    Vec forward{0, 0, 1};
    float dt = 0;
    bool playing = true;
    bool preview = false;
    bool previewVerse = false;  // Beta10: verse-representative preview
    float previewProgress = -1.f;  // Beta11 scrub 0..1, -1 = legacy
    bool worldReset = false;
    Variant variant = Variant::Normal;
    float lyricDistance = 2.8f;
    int envDistancePct = 100;
    float progress = 0, energy = 0;
    GlobalSettings global{};
  };
  struct Output {
    Vec pos{}, fwd{0, 0, 1};       // hero root + forward
    Vec domainCenter{};            // player-centred domain origin
    float intro = 1;
    float chorus = 0;
    float dip = 1;
    float playerDistance = 0;      // hero distance from player feet
    float eyeOffset = kEyeHeight;  // Beta5 calibrated offset (diag)
    bool eyeCalibrated = false;
    Phase2 phase = Phase2::Intro;
    float phaseSmooth = 0.65f;  // ordinary only; Incursion ignores
    float chorus01 = 0.f;       // ordinary only; Incursion ignores
    // Beta10 seamless (ordinary only; Incursion ignores all):
    float worldU = 1.f;         // seek-smoothed world envelope
    float progressSmooth = 0.f; // seek-smoothed progress
    float compact01 = 0.f;      // cave/underwater blend 0..1
    Variant variantKind = Variant::Normal;
    Variant variantPrevKind = Variant::Normal;
    float variantKindBlend = 1.f;
    float fillSmooth01 = 1.f;   // smoothed fill fraction
    std::array<Ripple, 6> ripples{};
    int rippleCount = 0;
  };

  Vec desiredHero(const Input& in, const GlobalSettings& g, Vec base,
                  Vec dir, float journeyAngle) const {
    const Vec off = heroOffset(in.index, in.variant, in.lyricDistance,
                               in.envDistancePct, g.heroDistance);
    const Vec up{0, 1, 0};
    const Vec right = lp::normalized(lp::cross(dir, up), {1, 0, 0});
    float ox = off.x, oz = off.z;
    if (motifGroup(in.index) == MotifGroup::Journey &&
        in.variant == Variant::Normal && g.anchorMode != 2) {
      // Journey heroes slowly circle the domain centre.
      const float ca = std::cos(journeyAngle), sa = std::sin(journeyAngle);
      ox = off.x * ca + off.z * sa * 0.9f;
      oz = -off.x * sa + off.z * ca * 0.9f;
    }
    return base + right * ox + up * off.y + dir * oz;
  }

  Output update(const Input& in) {
    const GlobalSettings g = clampGlobal(in.global);
    const float dt = std::clamp(in.dt, 0.f, 0.2f);
    const Vec playerFwd = lp::normalized(
        Vec{in.forward.x, 0, in.forward.z}, {0, 0, 1});
    const bool paused = !in.playing && !in.preview;
    if (in.worldReset) reset();
    // Beta5: calibrate the eye offset from first-person samples only
    // (third person keeps the last good offset), then anchor the
    // whole domain on the calibrated feet. Paused frames freeze the
    // calibration with everything else.
    if (!paused && in.hasCamera) eyeCal.observe(in.player, in.camera, dt);
    const Vec feet = eyeCal.feet(in.player);
    lastFeet = feet;
    if (!ready || index != in.index) {
      const bool transition = ready && index != in.index;
      index = in.index;
      orbitAngle = std::atan2(playerFwd.x, playerFwd.z);
      introAge = 0;
      chorusPulse = 0;
      chorusTarget = 0;
      chorusLatch = false;
      phase = Phase2::Intro;
      phaseSmoothInit = false;
      // Beta10: a new song (or preview) starts at its world target
      // immediately -- seek smoothing only glides within a song.
      // Preview representative: chorus progress .5 / verse .25.
      {
        const float effP = in.preview && !isIncursion(in.index) &&
                in.previewProgress >= 0.f
            ? std::clamp(in.previewProgress, 0.f, 1.f)
            : in.preview
            ? (in.previewVerse && !isIncursion(in.index) ? .25f : .5f)
            : std::clamp(in.progress, 0.f, 1.f);
        progressSmooth = effP;
        worldUSmooth = worldUForProgress(effP);
        worldSmoothInit = true;
      }
      fillInit = false;
      if (!isIncursion(in.index)) {
        const float effP = in.preview && in.previewProgress >= 0.f
            ? std::clamp(in.previewProgress, 0.f, 1.f)
            : in.preview
            ? (in.previewVerse ? .25f : .5f) : in.progress;
        const float effE = in.preview && in.previewProgress >= 0.f
            ? previewEnergyForProgress(effP)
            : in.preview && in.previewVerse ? .3f : in.energy;
        phaseSmooth = phase2Scale(phase2ForHysteresis(
            effP, effE, in.playing || in.preview, false));
        phaseSmoothInit = true;
        chorusLatch = phaseSmooth >= phase2Scale(Phase2::Chorus);
      }
      if (!transition) {  // scene start: domain locks on the player
        origin = feet;
        center = feet;
        lockedFwd = playerFwd;
        pos = desiredHero(in, g, center, lockedFwd, 0.f);
        fwd = lockedFwd;
        reanchor = 0;
        rippleCount = 0;
        stepAccum = 0;
      } else {  // special-to-special: shared domain, hero glides
        reanchor = 1;
        // Beta11: preview -> real song must glide to the PLAYER,
        // not stay centred where the studio preview was opened
        // (the player may have moved since). Ordinary only;
        // Incursion keeps its exact legacy anchor behaviour.
        if (wasPreview && !in.preview && !isIncursion(in.index))
          origin = feet;
      }
      ready = true;
      prevPlayer = feet;
      hasPrev = true;
    }
    // Beta11 preview -> real song, same scene: the preview
    // representative (progress/phase/intro, domain centred where
    // the preview opened) must not glide into the song. Re-lock
    // the domain target on the player (centre/hero glide there
    // under the reanchor dip), restart the intro, and init
    // phase/world at the real song position. Ordinary only.
    if (wasPreview && !in.preview && ready && index == in.index &&
        !isIncursion(in.index)) {
      origin = feet;
      reanchor = 1.f;
      introAge = 0.f;
      chorusPulse = 0.f;
      chorusTarget = 0.f;
      chorusLatch = false;
      const float p = std::clamp(in.progress, 0.f, 1.f);
      phaseSmooth = phase2Scale(phase2ForHysteresis(
          p, in.energy, in.playing, false));
      phaseSmoothInit = true;
      progressSmooth = p;
      worldUSmooth = worldUForProgress(p);
      worldSmoothInit = true;
      fillInit = false;
    }
    wasPreview = in.preview;
    if (paused) {  // pause/resume: everything freezes
      prevPlayer = feet;
      return output(in, g);
    }
    introAge += dt;
    const float jump = hasPrev ? lp::length(feet - prevPlayer) : 0.f;
    if (jump > 24.f) {  // teleport/respawn: domain glides, never snaps
      origin = feet;
      lockedFwd = playerFwd;
      reanchor = 1;
      stepAccum = 0;
    } else if (g.footsteps && hasPrev) {
      const float moved = lp::length(Vec{feet.x - prevPlayer.x, 0,
                                         feet.z - prevPlayer.z});
      stepAccum += moved;
      while (stepAccum >= 2.3f) {  // one ripple per stride
        stepAccum -= 2.3f;
        if (rippleCount < int(ripples.size()))
          ripples[size_t(rippleCount++)] = {feet, 0.0f};
        else {
          for (int i = 1; i < rippleCount; ++i)
            ripples[size_t(i - 1)] = ripples[size_t(i)];
          ripples[size_t(rippleCount - 1)] = {feet, 0.0f};
        }
      }
    }
    if (!g.footsteps) { rippleCount = 0; stepAccum = 0; }
    for (int i = 0; i < rippleCount;) {
      ripples[size_t(i)].age += dt;
      if (ripples[size_t(i)].age > 1.6f) {
        for (int j = i + 1; j < rippleCount; ++j)
          ripples[size_t(j - 1)] = ripples[size_t(j)];
        --rippleCount;
      } else ++i;
    }
    prevPlayer = feet;
    hasPrev = true;

    const float anim = float(g.animSpeed) / 100.f;
    Vec targetCenter = origin;
    float tau = 0.9f;
    if (g.anchorMode == 1) {  // follow: XZ chases the player, bearing locked
      origin = feet;
      targetCenter = feet;
      tau = 0.75f;
    } else if (g.anchorMode == 2) {  // orbit: hero circles the player
      orbitAngle += dt * 0.07f * anim;
      lockedFwd = Vec{std::sin(orbitAngle), 0, std::cos(orbitAngle)};
      origin = feet;
      targetCenter = feet;
      tau = 0.55f;
    } else {  // world-locked domain: XZ glides only past the leash
      const Vec flat{feet.x - origin.x, 0, feet.z - origin.z};
      const float away = lp::length(flat);
      const float leash = float(g.followDistance);
      if (away > leash) {
        const Vec wantOrigin =
            feet - flat * (leash / std::max(away, 0.001f));
        const float k = 1.f - std::exp(-dt / 1.1f);
        origin.x += (wantOrigin.x - origin.x) * k;
        origin.z += (wantOrigin.z - origin.z) * k;
      }
      targetCenter = origin;
      tau = reanchor > 0.01f ? 0.38f : 0.9f;
    }
    // Horizontal smoothing per mode; vertical is separate and fast in
    // every mode (floor at the player's feet, hero standing on it).
    const float kC = dt <= 0 ? 0.f : 1.f - std::exp(-dt / tau);
    const float kY = dt <= 0 ? 0.f : 1.f - std::exp(-dt / lp::kVerticalTau);
    center.x += (targetCenter.x - center.x) * kC;
    center.z += (targetCenter.z - center.z) * kC;
    center.y += (feet.y - center.y) * kY;
    origin.y = feet.y;
    const Vec heroTarget = desiredHero(in, g, center, lockedFwd,
                                       introAge * 0.045f * anim);
    const float heroTau = reanchor > 0.01f ? 0.38f : tau;
    const float kH = dt <= 0 ? 0.f : 1.f - std::exp(-dt / heroTau);
    pos.x += (heroTarget.x - pos.x) * kH;
    pos.z += (heroTarget.z - pos.z) * kH;
    pos.y += (heroTarget.y - pos.y) * kY;
    Vec targetFwd = lockedFwd;
    if (motifGroup(in.index) == MotifGroup::Journey && g.anchorMode != 2) {
      const Vec flat{pos.x - center.x, 0, pos.z - center.z};
      if (lp::length(flat) > 0.1f) targetFwd = lp::normalized(flat, fwd);
    }
    fwd = lp::normalized(fwd + (targetFwd - fwd) * std::min(1.f, kH * 1.4f),
                         fwd);
    reanchor = std::max(0.f, reanchor - dt / 1.1f);
    const bool incursion = isIncursion(in.index);
    // Beta10 preview representative (ordinary): verse preview reads
    // progress .25 / energy .3, chorus preview .5 / floored energy,
    // whatever the caller passed; Incursion preview is unchanged.
    const float effProgress = in.preview && !incursion &&
            in.previewProgress >= 0.f
        ? std::clamp(in.previewProgress, 0.f, 1.f)
        : in.preview && !incursion
        ? (in.previewVerse ? .25f : .5f)
        : std::clamp(in.progress, 0.f, 1.f);
    const float effEnergy = in.preview && !incursion &&
            in.previewProgress >= 0.f
        ? previewEnergyForProgress(effProgress)
        : in.preview && !incursion
        ? (in.previewVerse ? .3f : std::max(in.energy, .55f))
        : in.energy;
    // Incursion keeps the exact legacy discrete phase; ordinary
    // scenes use chorus hysteresis (enter .62, exit <.54).
    const Phase2 next = incursion
        ? phase2For(in.progress, in.energy, in.playing || in.preview)
        : phase2ForHysteresis(effProgress, effEnergy,
                              in.playing || in.preview, chorusLatch);
    if (!incursion) chorusLatch = next == Phase2::Chorus;
    if (next == Phase2::Chorus && phase != Phase2::Chorus &&
        g.chorusMoment &&
        (introAge > 1.f || (in.preview && !incursion))) {
      // Ordinary: arm the envelope target only -- the pulse attacks
      // with tau 0.45s (no instant mega/pulse step). Incursion:
      // legacy instant set, exactly as before.
      if (incursion) chorusPulse = 1.f;
      else chorusTarget = 1.f;
    }
    phase = next;
    if (!incursion) {
      const float target = phase2Scale(next);
      phaseSmooth = phaseSmoothInit
          ? (in.preview
                 ? phaseSmoothStepTau(phaseSmooth, target, dt, .22f)
                 : phaseSmoothStep(phaseSmooth, target, dt))
          : target;
      phaseSmoothInit = true;
      // Seek smoothing (tau 0.6s); preview snaps to representative.
      if (in.preview || !worldSmoothInit) {
        progressSmooth = effProgress;
        worldUSmooth = worldUForProgress(effProgress);
        worldSmoothInit = true;
      } else {
        progressSmooth =
            worldSmoothStep(progressSmooth, effProgress, dt);
        worldUSmooth = worldSmoothStep(
            worldUSmooth, worldUForProgress(effProgress), dt);
      }
      // Compact cave/underwater blend with variant hysteresis:
      // raw compact must sustain 0.20s to latch on, raw normal
      // 0.50s to latch off (water-surface / cave-mouth flicker
      // cannot flap the world scale), then compact01 blends with
      // tau 0.32s (95% at ~1.13s incl. dwell, 0.8-1.2s band).
      const bool rawCompact = in.variant != Variant::Normal;
      if (rawCompact != compactLatch) {
        variantDwell += dt;
        if (variantDwell >= (rawCompact ? .20f : .50f)) {
          compactLatch = rawCompact;
          variantDwell = 0.f;
        }
      } else variantDwell = 0.f;
      {
        const float k = dt <= 0.f ? 0.f
            : 1.f - std::exp(-dt / .32f);
        compact01 += ((compactLatch ? 1.f : 0.f) - compact01) * k;
        if (compact01 < .001f) compact01 = 0.f;
        if (compact01 > .999f) compact01 = 1.f;
      }
      // Variant dressing kind crossfade (cave <-> underwater):
      // new kind fades in over ~0.9s while the old fades out.
      if (rawCompact && in.variant != variantKind) {
        if (in.variant == variantPrevKind &&
            variantPrevKind != Variant::Normal) {
          // Beta11 flip-back (cave -> underwater -> cave inside
          // the crossfade): swap kinds and mirror the blend so
          // both dressing weights are exactly continuous instead
          // of restarting the fade and popping.
          std::swap(variantKind, variantPrevKind);
          variantKindBlend = 1.f - variantKindBlend;
        } else {
          variantPrevKind = variantKind;
          variantKind = in.variant;
          variantKindBlend = variantPrevKind == Variant::Normal
              ? 1.f : 0.f;
        }
      }
      variantKindBlend =
          std::min(1.f, variantKindBlend + dt / .9f);
      // Smoothed fill fraction for per-unit fade-in: same fillF
      // proxy renderScene uses (festivity/phase/intro), smoothed
      // tau 0.5s rising, 0.25s falling; init at target.
      {
        const float festF =
            .50f + .50f * std::min(1.f, float(g.festivity) / 100.f);
        const float phaseF = .80f + .20f * std::clamp(
            phaseSmooth / 1.16f, 0.f, 1.f);
        const float introF = .72f + .28f * std::clamp(
            g.intro ? introAge / 2.6f : 1.f, 0.f, 1.f);
        const float fillTarget = std::min(
            .96f, .92f * festF * phaseF * introF + .04f);
        if (!fillInit) {
          fillSmooth01 = fillTarget;
          fillInit = true;
        } else {
          const float tau =
              fillTarget > fillSmooth01 ? .5f : .25f;
          const float k = dt <= 0.f ? 0.f
              : 1.f - std::exp(-dt / tau);
          fillSmooth01 += (fillTarget - fillSmooth01) * k;
        }
      }
    }
    if (incursion) {
      chorusPulse *= std::exp(-dt / 1.35f);  // legacy exact
      if (!g.chorusMoment) { chorusPulse = 0; chorusTarget = 0; }
    } else {
      // Beta11: chorusMoment off mid-pulse decays through the
      // envelope (target 0, attack tau) instead of zeroing the
      // pulse in one frame and popping the mega scale.
      if (!g.chorusMoment) chorusTarget = 0;
      chorusTarget *= std::exp(-dt / 1.35f);
      chorusPulse = chorusPulseStep(chorusPulse, chorusTarget, dt);
    }
    return output(in, g);
  }

  Output output(const Input& in, const GlobalSettings& g) const {
    Output o;
    o.pos = pos;
    o.fwd = fwd;
    o.domainCenter = center;
    o.phase = phase;
    o.phaseSmooth = phaseSmooth;
    o.chorus01 = isIncursion(in.index)
        ? 0.f : chorus01ForPhaseSmooth(phaseSmooth);
    o.worldU = worldUSmooth;
    o.progressSmooth = progressSmooth;
    o.compact01 = compact01;
    o.variantKind = variantKind;
    o.variantPrevKind = variantPrevKind;
    o.variantKindBlend = variantKindBlend;
    o.fillSmooth01 = fillSmooth01;
    o.chorus = chorusPulse;
    o.dip = 0.55f + 0.45f * (1.f - reanchor);
    o.playerDistance = lp::length(pos - lastFeet);
    o.eyeOffset = eyeCal.offset;
    o.eyeCalibrated = eyeCal.calibrated;
    (void)in;
    o.ripples = ripples;
    o.rippleCount = rippleCount;
    if (!g.intro) o.intro = 1.f;
    else {
      const float u = std::clamp(introAge / 2.6f, 0.f, 1.f);
      o.intro = u * u * (3.f - 2.f * u);
    }
    return o;
  }
};

struct SceneParams {
  int index = 0;
  float time = 0;        // seconds, monotonic (speed setting applied inside)
  float beat = 0;        // 0..1 beat envelope
  float energy = 0;      // 0..1 smoothed song energy
  float fade = 1;        // controller crossfade 0..1
  float phaseScale = 1;  // Controller::phaseScaleSmooth
  int tier = 2;          // quality tier 0..3
  EnvSettings settings{};
  Vec eye{};             // visual camera (culling/sorting/billboards)
  Vec anchor{};          // player position (view.position, uncalibrated)
  // Beta5: raw camera position for eye-offset calibration. Callers
  // with a cinematic/visual camera pass the real camera here so the
  // calibration never samples a moved camera; unset = use `eye`.
  Vec camera{};
  bool hasCamera = false;
  Vec forward{0, 0, 1};  // player facing (horizontalised inside)
  Variant variant = Variant::Normal;
  int budgetOverride = -1;  // >=0: explicit quad budget (crossfade sharing)
  // Beta2 luxury / anchor contract. anchorState is caller-owned (one per
  // shown/leaving slot); nullptr keeps the Beta1 stateless placement.
  GlobalSettings global{};
  AnchorState* anchorState = nullptr;
  float dt = 0;             // render dt for anchor/intro/chorus advance
  bool playing = true;
  bool preview = false;
  // Beta10: verse-representative studio preview (ordinary only;
  // Incursion preview stays the impact moment). Default false =
  // chorus representative, exactly the legacy preview.
  bool previewVerse = false;
  float previewProgress = -1.f;  // Beta11 scrub 0..1, -1 = legacy
  bool worldReset = false;
  float progress = 0;       // song progress 0..1 (phase estimate)
  float durationSec = 0;    // Beta9: total song seconds (0 unknown);
                            // Incursion ending flash uses a fixed
                            // short envelope when known
  float bass = 0, mid = 0, treble = 0;  // band layers 0..1
  float beatPhase = -1;     // 0..1 toward next beat, -1 unknown
  float lyricDistance = 2.8f;
  Color coverAccent{1, 1, 1};
  bool hasCover = false;
  // Beta3: caller may suppress this scene's domain layers during a
  // special-to-special crossfade so the shared domain is drawn once
  // (the leaving scene keeps it, the shown scene fades its hero in).
  bool suppressDomain = false;
};

struct SceneReport {
  int emitted = 0;
  int dropped = 0;  // refused by budget (particles are dropped first)
  int budget = 0;
  Motif motif = Motif::MoonlightPiano;
  // Beta2 diagnostics.
  Vec anchorPos{};
  float playerDistance = 0;
  float sceneAlpha = 0;   // capped scene alpha actually used
  float intro = 1;
  float chorus = 0;
  Phase2 phase = Phase2::Intro;
  // Beta3 domain diagnostics.
  Vec domainCenter{};
  float domainRadius = 0;
  int heroQuads = 0, domainQuads = 0, particleQuads = 0;
  // Beta5 "Pijakan" diagnostics.
  float eyeOffset = kEyeHeight;  // calibrated offset subtracted
  bool eyeCalibrated = false;    // a first-person sample was seen
  float heroBaseY = 0;           // world Y of the hero authored base
  int innerFloorQuads = 0;       // readable r~3 disc under the player
  int steppingStoneQuads = 0;    // feet -> hero plinth stones
  // Beta6 diagnostics: resolved defaults + composition spread.
  int qualityTier = 0;                  // scene tier actually used
  int effectiveDomainRadiusPct = 100;   // after user-set/default resolve
  int effectiveHeroDistancePct = 100;
  int compositionClusters = 0;          // motif clusters emitted
  int compositionQuads = 0;
  std::array<int, 4> compositionQuadrants{0, 0, 0, 0};  // FL,FR,BL,BR
  float compositionSpread = 0;    // mean cluster radius / domain R
  float compositionBackShare = 0; // clusters behind player / total
  float compositionFocus = 0;     // front/back mean cluster scale (>1)
  // Beta7 diagnostics.
  float heroScale = 0;   // actual hero root scale used (sky event:
                         // primary planet radius in blocks)
  bool incursion = false;  // locked Ultra presentation used
  // Beta8 sky-event diagnostics (Incursion only; zero/false else).
  // Old fields stay sane for the sky event: domainRadius = sky dome
  // radius, playerDistance = collision-point distance from the
  // player's feet, anchorPos = collision point, heroQuads =
  // planetQuads, domainQuads = skyQuads + surroundingsQuads,
  // particleQuads = impactQuads, heroBaseY = lowest planet limb Y,
  // innerFloor/stepping/composition quads are exactly 0.
  bool skyEvent = false;
  float planetRadius = 0;      // primary (larger) planet radius
  float planetSeparation = 0;  // centre-to-centre distance
  float impact = 0;            // 0..1 collision envelope (peak .5)
  int planetQuads = 0;         // surfaces + clouds/atmo/rings/moon
  int skyQuads = 0;            // dome + crack + ground light wash
  int impactQuads = 0;         // shockwave/debris/streams/flash
  int surroundingsQuads = 0;   // all-azimuth debris + particles
  // Beta9 Incursion Impact diagnostics (zero else).
  float angularDiameter = 0;  // primary planet, degrees (intro ~4,
                              // chorus ~51, ending wreck larger)
  float approach = 0;         // 0 far/tiny .. 1 chorus size
  float ending = 0;           // 0 .. 1 wreck-approaches-player
  float flash = 0;            // 0..1 ending flashbang envelope
  float fracture = 0;         // 0 intact .. ~.85 shattered wreck
  float endingDistance = 0;   // nearest planet centre, blocks
  Vec planetCentreA{}, planetCentreB{};  // player-frame centres
  // Beta10 diagnostics.
  int signatureQuads = 0;  // Beta22: = worldQuads (diag compat)
  int signatureKind = -1;  // scene index of signature structure
  int incursionLineQuads = 0;  // line quads in sky event (Beta10: 0)
  // Beta22 Luxury World Transform diagnostics (ordinary scenes;
  // zero for Incursion / domain off). skyQuads above doubles as the
  // sky-transform count for ordinary scenes.
  int worldQuads = 0;   // sky+mega+detail+ground+atmosphere
  int megaQuads = 0;    // giant mega-structure quads
  int groundQuads = 0;  // ground wash / terrain-ring quads
  float worldU = 0;     // song-progress world envelope 0..1
  float megaAngularDeg = 0;  // mega silhouette angular size, degrees
  // 1.9.10 Beta10 seamless diagnostics (ordinary; 0/false Incursion).
  float compact01 = 0;       // cave/underwater blend actually used
  bool previewVerse = false; // verse-representative preview shown
  float chorus01 = 0;        // continuous chorus amount used
  // 1.9.10 Beta1 Surrounding World diagnostics (ordinary scenes;
  // zero for Incursion / world off). heroQuads is kept as the
  // monument count for existing diagnostics consumers.
  int atmosphereQuads = 0;  // surrounding atmosphere volume quads
  // 1.9.10 Beta2 model-detail diagnostics (ordinary scenes; zero
  // for Incursion / world off). worldQuads = sky + mega + detail +
  // ground + atmosphere; movingQuads is the animated subset of
  // detailQuads (orbiting/bobbing/running parts), never additive.
  int detailQuads = 0;      // per-kind trim + moving + far ring
  int movingQuads = 0;      // animated subset of detailQuads
  int monumentQuads = 0;    // far elevated motif monument (= hero)
  float worldRadius = 0;    // sky-dome radius of the world event
  float monumentDistance = 0;  // monument centre from player feet
};

// ---------------------------------------------------------------------------
// Beta22 Luxury World Transform descriptor table (30 ordinary scenes).
// Shared engine + descriptor rows, NOT 30 bespoke renderers: the sky
// transform, ground transform, atmosphere and budget/fill machinery
// are shared; each row selects the mega-structure kind (built by the
// per-scene switch in detail::Ctx::megaStructure, elevating the old
// Beta10 signature geometry to mega scale), the horizon-silhouette
// profile, the outro behaviour, the atmosphere kind, the mega bearing
// (radians from the hero direction; the AFK shot azimuthOffset in
// LyraCinematic.hpp aligns to it), mega scale/count, layout symmetry
// (0 ring, 1 mirror pair, 2 rows, 3 spiral), rotation rate, the hero
// tessellation scale (0.8, Coral 0.62, for the five authored-large heroes so they
// fit the smaller Beta22 hero share untruncated) and a material
// accent kind for detail trim.
enum class MegaKind {
  GiantMoon, MotherSakura, CathedralAisle, BlackHole, WaveWalls,
  WaterWall, MoonPhaseArc, RingedPlanet, Proscenium, WireframeCity,
  HighwaySun, MirrorBall, CarouselRing, MirrorShards, FlowerRows,
  ConstellationDome, RainCurtain, RuinedTowers, DomeArcs,
  BeatingHeart, Forge, PaperFlock, SkylineRing, DuneSun, IceSpires,
  GiantCoral, DomedCity, MarigoldArch, CasitaStack, Sunburst
};
enum class ProfileKind {
  Tide, Grove, Arches, Disk, Waves, Wall, Arc, Belt, Curtain, Sketch,
  Skyline, Checker, Canopy, Shards, Field, Stars, Rain, Ruins, Web,
  Embers, Lava, Clouds, Fog, Dunes, Aurora, Reef, Domes, River,
  Rooms, Rays
};
enum class OutroKind { Sink, Rise, Dissolve, Close };
enum class AtmosphereKind {
  MoonMotes, Petals, Bells, Infall, StormRain, Bubbles, OrbitDust,
  AsteroidDust, SpotDust, PencilDust, NeonStreaks, Glitter,
  CarouselSparkle, ShardGlints, Pollen, StarDust, Rain, Ash, Nebula,
  Embers, Sparks, PaperBits, FogMotes, Sand, Snow, Plankton,
  StarLanterns, MarigoldPetals, DoorSparkles, Confetti
};
struct WorldDescriptor {
  MegaKind mega;
  ProfileKind profile;
  OutroKind outro;
  AtmosphereKind atmosphere;
  float bearing;       // mega centre bearing offset from hero dir
  float scale;         // mega silhouette scale
  int count;           // authored repeat count multiplier
  int symmetry;        // 0 ring, 1 mirror, 2 rows, 3 spiral
  float rotation;      // slow rotation rate factor
  float heroSegScale;  // hero tessellation scale (authored-large)
  int accent;          // materialMat kind for trim
  int zenith;          // zenith motif: 0 ring, 1 disc, 2 star, 3 crown
};
inline constexpr std::array<WorldDescriptor, 30> kWorldDescriptors{{
    {MegaKind::GiantMoon, ProfileKind::Tide, OutroKind::Sink,
     AtmosphereKind::MoonMotes, -.35f, 1.05f, 9, 1, .04f, 1.f, 1, 1},
    {MegaKind::MotherSakura, ProfileKind::Grove, OutroKind::Dissolve,
     AtmosphereKind::Petals, .30f, 1.10f, 11, 0, .03f, .8f, 4, 0},
    {MegaKind::CathedralAisle, ProfileKind::Arches, OutroKind::Close,
     AtmosphereKind::Bells, 0.f, 1.08f, 10, 2, 0.f, .8f, 0, 3},
    {MegaKind::BlackHole, ProfileKind::Disk, OutroKind::Dissolve,
     AtmosphereKind::Infall, -.12f, 1.15f, 12, 3, .16f, 1.f, 7, 0},
    {MegaKind::WaveWalls, ProfileKind::Waves, OutroKind::Sink,
     AtmosphereKind::StormRain, .22f, 1.06f, 12, 0, .05f, 1.f, 2, 0},
    {MegaKind::WaterWall, ProfileKind::Wall, OutroKind::Sink,
     AtmosphereKind::Bubbles, -.28f, 1.12f, 12, 0, .02f, 1.f, 2, 1},
    {MegaKind::MoonPhaseArc, ProfileKind::Arc, OutroKind::Rise,
     AtmosphereKind::OrbitDust, .45f, 1.04f, 9, 1, .06f, 1.f, 1, 1},
    {MegaKind::RingedPlanet, ProfileKind::Belt, OutroKind::Rise,
     AtmosphereKind::AsteroidDust, -.48f, 1.14f, 11, 3, .05f, 1.f, 5, 0},
    {MegaKind::Proscenium, ProfileKind::Curtain, OutroKind::Close,
     AtmosphereKind::SpotDust, .10f, 1.10f, 10, 1, 0.f, 1.f, 0, 3},
    {MegaKind::WireframeCity, ProfileKind::Sketch, OutroKind::Dissolve,
     AtmosphereKind::PencilDust, -.40f, 1.02f, 12, 0, .02f, 1.f, 1, 2},
    {MegaKind::HighwaySun, ProfileKind::Skyline, OutroKind::Rise,
     AtmosphereKind::NeonStreaks, .06f, 1.08f, 11, 2, 0.f, 1.f, 6, 1},
    {MegaKind::MirrorBall, ProfileKind::Checker, OutroKind::Rise,
     AtmosphereKind::Glitter, .38f, 1.06f, 12, 0, .20f, 1.f, 1, 0},
    {MegaKind::CarouselRing, ProfileKind::Canopy, OutroKind::Rise,
     AtmosphereKind::CarouselSparkle, -.32f, 1.12f, 12, 0, .22f, .8f, 0, 3},
    {MegaKind::MirrorShards, ProfileKind::Shards, OutroKind::Dissolve,
     AtmosphereKind::ShardGlints, .18f, 1.04f, 12, 0, .07f, 1.f, 2, 2},
    {MegaKind::FlowerRows, ProfileKind::Field, OutroKind::Sink,
     AtmosphereKind::Pollen, -.20f, 1.08f, 12, 2, .02f, 1.f, 6, 1},
    {MegaKind::ConstellationDome, ProfileKind::Stars, OutroKind::Rise,
     AtmosphereKind::StarDust, .34f, 1.06f, 11, 3, .09f, 1.f, 1, 2},
    {MegaKind::RainCurtain, ProfileKind::Rain, OutroKind::Dissolve,
     AtmosphereKind::Rain, -.16f, 1.05f, 12, 0, .03f, 1.f, 2, 0},
    {MegaKind::RuinedTowers, ProfileKind::Ruins, OutroKind::Sink,
     AtmosphereKind::Ash, .14f, 1.12f, 11, 0, .01f, 1.f, 7, 3},
    {MegaKind::DomeArcs, ProfileKind::Web, OutroKind::Rise,
     AtmosphereKind::Nebula, .08f, 1.14f, 10, 0, .04f, 1.f, 2, 2},
    {MegaKind::BeatingHeart, ProfileKind::Embers, OutroKind::Close,
     AtmosphereKind::Embers, -.08f, 1.10f, 10, 1, .05f, 1.f, 4, 0},
    {MegaKind::Forge, ProfileKind::Lava, OutroKind::Sink,
     AtmosphereKind::Sparks, .12f, 1.08f, 11, 0, .03f, 1.f, 0, 3},
    {MegaKind::PaperFlock, ProfileKind::Clouds, OutroKind::Rise,
     AtmosphereKind::PaperBits, .42f, 1.06f, 12, 3, .12f, .8f, 5, 2},
    {MegaKind::SkylineRing, ProfileKind::Fog, OutroKind::Dissolve,
     AtmosphereKind::FogMotes, -.24f, 1.10f, 12, 0, .02f, 1.f, 1, 0},
    {MegaKind::DuneSun, ProfileKind::Dunes, OutroKind::Sink,
     AtmosphereKind::Sand, -.05f, 1.12f, 11, 2, .01f, 1.f, 0, 1},
    {MegaKind::IceSpires, ProfileKind::Aurora, OutroKind::Rise,
     AtmosphereKind::Snow, .20f, 1.10f, 12, 0, .03f, 1.f, 2, 2},
    {MegaKind::GiantCoral, ProfileKind::Reef, OutroKind::Sink,
     AtmosphereKind::Plankton, -.36f, 1.10f, 12, 0, .06f, .62f, 6, 0},
    {MegaKind::DomedCity, ProfileKind::Domes, OutroKind::Rise,
     AtmosphereKind::StarLanterns, .26f, 1.10f, 11, 0, .04f, 1.f, 0, 1},
    {MegaKind::MarigoldArch, ProfileKind::River, OutroKind::Close,
     AtmosphereKind::MarigoldPetals, .04f, 1.10f, 11, 1, .02f, 1.f, 4, 3},
    {MegaKind::CasitaStack, ProfileKind::Rooms, OutroKind::Close,
     AtmosphereKind::DoorSparkles, -.44f, 1.06f, 11, 0, .02f, 1.f, 6, 3},
    {MegaKind::Sunburst, ProfileKind::Rays, OutroKind::Rise,
     AtmosphereKind::Confetti, .07f, 1.12f, 12, 1, .10f, 1.f, 0, 1},
}};
inline const WorldDescriptor& worldDescriptor(int index) {
  return kWorldDescriptors[size_t(std::clamp(index, 0, 29))];
}
// Song-progress world envelope: the transformed world is already
// present at the intro (0.25), grows through the verse, is full at
// the chorus (progress .5, also the preview value), eases at the
// bridge and settles in the outro without vanishing or flashing.
// Smoothstep between keyframes; chorus swell / beat pulse are added
// by the engine on top of this base envelope.
inline float worldUForProgress(float progress) {
  static constexpr std::array<std::array<float, 2>, 7> kKeys{{
      {{0.f, .25f}}, {{.10f, .45f}}, {{.32f, .75f}}, {{.50f, 1.f}},
      {{.68f, .92f}}, {{.85f, .80f}}, {{1.f, .55f}}}};
  const float p = std::clamp(progress, 0.f, 1.f);
  for (size_t i = 1; i < kKeys.size(); ++i) {
    if (p <= kKeys[i][0]) {
      const float u = (p - kKeys[i - 1][0]) /
                      std::max(1e-5f, kKeys[i][0] - kKeys[i - 1][0]);
      const float s = u * u * (3.f - 2.f * u);
      return kKeys[i - 1][1] + (kKeys[i][1] - kKeys[i - 1][1]) * s;
    }
  }
  return kKeys.back()[1];
}

namespace detail {

struct Ctx {
  Builder b;
  Transform root;
  std::array<Color, 4> pal;
  float t = 0, beat = 0, energy = 0, alpha = 1, glow = 1;
  float phase = 1, compact = 1;
  int tier = 2, seg = 16, segS = 12, rings = 6;
  uint32_t seed = 1;
  EnvSettings set{};
  // Beta2 luxury state.
  GlobalSettings global{};
  float bass = 0, mid = 0, treble = 0, prePulse = 0;
  float chorus = 0, intro = 1, introAge = 99.f;
  float chorus01 = 0;  // Beta4 continuous chorus (ordinary only)
  int reserve = 0;  // quads held back from particles for luxury detail
  Phase2 phase2 = Phase2::Verse;
  // Beta3 domain state. `root` is switched per budget phase: heroRoot
  // for the hero model, domainRoot (scale 1, player origin) for domain
  // layers. Particles/stars requested during the hero phase are deferred
  // and replayed in the particle phase so the 40/40/20 split is real.
  Transform heroRoot, domainRoot;
  // Beta4: beat-phase animation + budget-fill targets (absolute quad
  // counts in the builder for each 40/40/20 share, set by renderScene).
  float beatPhase = -1;   // 0..1 toward next beat, -1 unknown
  float luxury = 1;       // glowLuxury factor 0..1.5
  float secondary = 0;    // slow secondary breathing 0..1
  int heroTarget = 0, domainTarget = 0, particleTarget = 0;
  bool domainOn = false;
  float domainR = 0;      // floor-disc radius actually built
  // Beta6 composition diagnostics (filled by compositionLayer).
  int compClusters = 0, compQuads = 0;
  std::array<int, 4> compQuadrants{0, 0, 0, 0};
  float compRadiusSum = 0, compFrontScale = 0, compBackScale = 0;
  int compFront = 0, compBack = 0;
  int innerFloorQuads = 0, steppingStoneQuads = 0;  // Beta5 footing
  Vec heroLocal{};        // hero offset in the domain frame
  int segD = 18;          // domain ring segments by tier
  bool deferFx = false;
  // Beta22 Luxury World Transform state (ordinary scenes only; set
  // in renderScene after the Incursion return, never read by the
  // sky event). progress01 is preview-forced to .5 like worldU.
  float progress01 = .5f;
  float worldU = 1.f;
  bool worldCompact = false;  // cave/underwater compact world scale
  // Beta10 seamless: compact blend 0..1 (stateless = worldCompact),
  // per-unit fill fade multiplier (1 outside fill units / steady
  // state), and the smoothed fill reveal fraction behind it.
  float compact01 = 0.f;
  float unitAlpha = 1.f;
  float fillReveal01 = 1.f;
  int worldQuads = 0, skyTransformQuads = 0, megaQuads = 0;
  int groundQuads = 0, atmosphereQuads = 0;
  int detailQuads = 0, movingQuads = 0;  // Beta2 (moving subset)
  float megaAngularDeg = 0;
  float worldDist = 0, worldRadius = 0, worldF = 1;
  float monumentUnit = 1;  // title/intro unscaled unit at monument
  // Beta4 exact materialMat cache: last (u,t,prePulse,beat) per
  // material kind; a hit returns the identical Color.
  struct MatCacheEntry {
    float u = -1.f, t = -1.f, pre = -1.f, beat = -1.f;
    Color c{};
  };
  mutable std::array<MatCacheEntry, 8> matCache{};
  const AnchorState::Ripple* ripples = nullptr;
  int rippleCount = 0;

  // Beta10 per-unit fill fade: call before each fill unit with the
  // layer's quad progress; reset with unitAlpha = 1 after the loop.
  void fillUnit(int used, int target) {
    unitAlpha = target > 0
        ? unitReveal01(float(used) / float(target), fillReveal01)
        : 1.f;
  }
  Color C(int i) const { return pal[size_t(i & 3)]; }
  Vec P(float x, float y, float z) const { return root.apply({x, y, z}); }
  float hash(uint32_t i) const { return Builder::hash01(seed + i * 2654435761U); }
  float bob(float speed, float amp, float phaseOff = 0) const {
    return std::sin(t * speed + phaseOff) * amp;
  }

  Transform at(float x, float y, float z, float yaw = 0, float pitch = 0,
               float roll = 0) const {
    Transform tr = root.translated({x, y, z});
    tr.yaw += yaw; tr.pitch += pitch; tr.roll += roll;
    return tr;
  }
  void box(float x, float y, float z, float sx, float sy, float sz, Color c,
           float a = 1, float yaw = 0, float pitch = 0, float roll = 0,
           bool emissive = false) {
    b.box(at(x, y, z, yaw, pitch, roll), {}, {sx, sy, sz}, c, alpha * a * unitAlpha,
          emissive);
  }
  void sphere(float x, float y, float z, float r, Color c, float a = 1,
              bool emissive = false, const Color* alt = nullptr) {
    b.sphere(at(x, y, z), {}, r, seg, rings, c, alpha * a * unitAlpha, emissive, alt);
  }
  void sphereS(float x, float y, float z, float r, Color c, float a = 1,
               bool emissive = false) {
    b.sphere(at(x, y, z), {}, r, segS, std::max(3, rings - 2), c, alpha * a * unitAlpha,
             emissive);
  }
  void cone(float x, float y, float z, float r, float h, Color c, float a = 1,
            float roll = 0, bool emissive = false) {
    b.cone(at(x, y, z, 0, 0, roll), {}, r, h, segS, c, alpha * a * unitAlpha, emissive);
  }
  void cyl(float x, float y, float z, float r, float h, Color c, float a = 1,
           float pitch = 0, float roll = 0, bool emissive = false) {
    b.cylinder(at(x, y, z, 0, pitch, roll), {}, r, h, segS, c, alpha * a * unitAlpha,
               emissive);
  }
  void cylS(float x, float y, float z, float r, float h, Color c, float a,
            int seg, float pitch = 0, float roll = 0) {
    // Uncapped: prop tops are covered by ornaments, bases sit on floor.
    b.cylinder(at(x, y, z, 0, pitch, roll), {}, r, h, seg, c, alpha * a * unitAlpha,
               false, false);
  }
  void coneS(float x, float y, float z, float r, float h, Color c, float a,
             int seg, float roll = 0, bool emissive = false) {
    b.cone(at(x, y, z, 0, 0, roll), {}, r, h, seg, c, alpha * a * unitAlpha, emissive);
  }
  void prism(float x, float y, float z, float sx, float sy, float sz, Color c,
             float a = 1, float yaw = 0) {
    b.prism(at(x, y, z, yaw), {}, {sx, sy, sz}, c, alpha * a * unitAlpha);
  }
  // Ring facing the player (local XY plane) and flat ring (local XZ).
  void ringFace(float x, float y, float z, float inner, float outer, Color c,
                float a = 1, float roll = 0, float arc = lp::kTau,
                float arcStart = 0) {
    b.ring(at(x, y, z, 0, lp::kPi / 2, roll), {}, inner, outer, seg, c,
           glow * a * unitAlpha, true, arc, arcStart);
  }
  void ringFlat(float x, float y, float z, float inner, float outer, Color c,
                float a = 1, float pitch = 0, float roll = 0) {
    b.ring(at(x, y, z, 0, pitch, roll), {}, inner, outer, seg, c, glow * a * unitAlpha,
           true);
  }
  void disc(float x, float y, float z, float r, Color c, float a = 1,
            float rim = 0) {
    b.disc(at(x, y, z), {}, r, seg, c, glow * a * unitAlpha, true, rim);
  }
  void panel(float x, float y, float z, float w, float h, Color c, float a = 1,
             float yaw = 0, bool emissive = false) {
    const Transform tr = at(x, y, z, yaw);
    b.quad(tr.apply({-w/2,-h/2,0}), tr.apply({w/2,-h/2,0}),
           tr.apply({w/2,h/2,0}), tr.apply({-w/2,h/2,0}), c, alpha * a * unitAlpha,
           emissive, true);
  }
  void tri(float x1,float y1,float z1,float x2,float y2,float z2,
           float x3,float y3,float z3, Color c, float a = 1,
           bool emissive = false) {
    b.tri(P(x1,y1,z1), P(x2,y2,z2), P(x3,y3,z3), c, alpha * a * unitAlpha, emissive, true);
  }
  void line(float x1,float y1,float z1,float x2,float y2,float z2, float w,
            Color c, float a = 1) {
    b.line(P(x1,y1,z1), P(x2,y2,z2), w * root.scale.x, c, glow * a * unitAlpha, true);
  }
  void lineFade(float x1,float y1,float z1,float x2,float y2,float z2,
                float w, Color c, float a1, float a2) {
    b.lineFade(P(x1,y1,z1), P(x2,y2,z2), w * root.scale.x, c,
               glow * a1 * unitAlpha, glow * a2 * unitAlpha, true);
  }
  // Camera-facing particle quad at a local position.
  void mote(float x, float y, float z, float size, Color c, float a) {
    const Vec center = P(x, y, z);
    const Vec r = root.right * (size * root.scale.x);
    const Vec u = root.up * (size * root.scale.x);
    b.quad(center - r - u, center + r - u, center + r + u, center - r + u, c,
           glow * a * unitAlpha, true, true);
  }

  enum class ParticleMode { Fall, Rise, Orbit, Sparkle, Rain, Ember };
  struct FxRequest {
    bool stars = false;
    ParticleMode mode = ParticleMode::Sparkle;
    float radius = 0, height = 0, size = 0, speedMul = 1, yBase = 0;
    int colorA = 0, colorB = 1, count = 0;
  };
  std::vector<FxRequest> fxQueue;
  void replayFx() {
    deferFx = false;
    for (const FxRequest& fx : fxQueue) {
      if (fx.stars) stars(fx.count, fx.radius, fx.yBase, fx.size);
      else particles(fx.mode, fx.radius, fx.height, fx.size, fx.colorA,
                     fx.colorB, fx.speedMul);
    }
    fxQueue.clear();
  }
  // Deterministic particle field in a local box / ring. Count scales with
  // tier, particleDensity, phase and compact variant; hard-capped by the
  // remaining quad budget so hero geometry is never starved.
  void particles(ParticleMode mode, float radius, float height, float size,
                 int colorA, int colorB, float speedMul = 1) {
    if (deferFx) {
      fxQueue.push_back({false, mode, radius, height, size, speedMul, 0,
                         colorA, colorB, 0});
      return;
    }
    const int base = lp::segmentsFor(tier, 16, 36, 64, 110);
    int want = int(float(base) * float(set.particleDensity) / 100.f *
                   (0.55f + 0.45f * phase) * compact);
    want = std::min(want, std::max(0, b.remaining() - reserve));
    for (int i = 0; i < want; ++i) {
      const float h1 = hash(uint32_t(i * 4 + 1)), h2 = hash(uint32_t(i * 4 + 2)),
                  h3 = hash(uint32_t(i * 4 + 3));
      const float cycle = std::fmod(h3 + t * 0.045f * speedMul *
                                              (0.6f + 0.8f * h1), 1.f);
      float x = 0, y = 0, z = 0, a = 0.75f;
      const float ang = h1 * lp::kTau;
      switch (mode) {
        case ParticleMode::Fall:
          x = std::cos(ang) * radius * std::sqrt(h2);
          z = std::sin(ang) * radius * std::sqrt(h2);
          y = height * (1.f - cycle);
          x += std::sin(t * 1.3f + h1 * 9.f) * 0.35f;
          a *= cycleFade01(cycle);
          break;
        case ParticleMode::Rise:
          x = std::cos(ang) * radius * std::sqrt(h2);
          z = std::sin(ang) * radius * std::sqrt(h2);
          y = height * cycle;
          x += std::sin(t * 1.1f + h1 * 7.f) * 0.3f;
          a *= cycleFade01(cycle);
          break;
        case ParticleMode::Orbit: {
          const float oa = ang + t * (0.25f + 0.35f * h2) * speedMul;
          const float r = radius * (0.55f + 0.45f * h3);
          x = std::cos(oa) * r; z = std::sin(oa) * r * 0.9f;
          y = height * (h2 - 0.5f) + std::sin(t + h1 * 6.f) * 0.3f;
          break;
        }
        case ParticleMode::Sparkle:
          x = (h1 - .5f) * radius * 2.f;
          y = (h2 - .5f) * height;
          z = (h3 - .5f) * radius * 1.6f;
          a *= 0.35f + 0.65f * std::abs(std::sin(t * 2.2f + h1 * 20.f));
          break;
        case ParticleMode::Rain:
          x = (h1 - .5f) * radius * 2.f;
          z = (h2 - .5f) * radius;
          y = height * (1.f - std::fmod(cycle * 3.f, 1.f));
          line(x, y, z, x + 0.12f, y + size * 6.f, z, size * 0.35f,
               C(colorA),
               0.5f * a * cycleFade01(std::fmod(cycle * 3.f, 1.f)));
          continue;
        case ParticleMode::Ember:
          x = std::cos(ang) * radius * std::sqrt(h2);
          z = std::sin(ang) * radius * std::sqrt(h2);
          y = height * cycle;
          x += std::sin(t * 2.4f + h1 * 11.f) * 0.45f * cycle;
          a *= cycleFade01(cycle) * (1.f - 0.55f * cycle) *
               (0.6f + 0.4f * beat);
          break;
      }
      mote(x, y, z, size * (0.7f + 0.6f * h2) * (1.f + 0.35f * beat + 0.25f * treble),
           C(i & 1 ? colorB : colorA), a);
    }
  }

  void stars(int count, float radius, float yBase, float size) {
    if (deferFx) {
      fxQueue.push_back({true, ParticleMode::Sparkle, radius, 0, size, 1,
                         yBase, 0, 1, count});
      return;
    }
    count = std::min(count, std::max(0, b.remaining() - reserve / 2));
    for (int i = 0; i < count; ++i) {
      const float h1 = hash(uint32_t(900 + i * 3)), h2 = hash(uint32_t(901 + i * 3));
      const float ang = h1 * lp::kTau;
      const float el = 0.15f + h2 * 0.9f;
      mote(std::sin(ang) * radius, yBase + std::sin(el) * radius * 0.55f,
           std::cos(ang) * radius, size * (0.6f + h2),
           C(i % 3 == 0 ? 1 : 0),
           0.35f + 0.6f * std::abs(std::sin(t * 1.7f + h1 * 24.f)));
    }
  }

  // Shared grand piano at a local spot, keyboard toward the player.
  void piano(float x, float y, float z, float size, float yaw = 0) {
    Transform tr = at(x, y, z, yaw);
    b.piano(tr, size, C(3), C(0), alpha, tier, 0.75f + 0.25f * beat,
            beat * float(set.beat) / 100.f);
  }
  // Column with capital/base (aisle, opera, kingdom, golden stage).
  void column(float x, float y, float z, float h, float r, Color c) {
    latheAt(x, y, z,
            {{r * 1.35f, 0}, {r * .85f, h * .12f}, {r, h * .82f},
             {r * 1.4f, h}},
            segS, c);
    if (tier >= 2) {
      bevel(x, y + h + r * .4f, z, r * 2.6f, r * .8f, r * 2.6f, r * .25f,
            goldMat(.65f));
      bevel(x, y + r * .4f, z, r * 2.6f, r * .8f, r * 2.6f, r * .25f, C(1));
    } else {
      box(x, y + h + r * .4f, z, r * 2.6f, r * .8f, r * 2.6f, goldMat(.65f));
      box(x, y + r * .4f, z, r * 2.6f, r * .8f, r * 2.6f, C(1));
    }
  }
  // ---- Beta2 luxury materials (gradients/rim via emissive alpha) -------
  Color gold() const { return lp::blendColor(Color{1.f,.78f,.30f}, C(1), .18f); }
  Color silver() const { return lp::blendColor(Color{.88f,.92f,1.f}, C(0), .15f); }
  Color crystal() const { return lp::blendColor(Color{.65f,.92f,1.f}, C(0), .25f); }
  Color glass() const { return lp::blendColor(Color{.80f,.95f,1.f}, C(2), .20f); }
  float festivity() const { return float(global.festivity) / 100.f; }
  // Vertical gradient panel (top bright -> bottom transparent): glass,
  // curtains, spotlight shafts, reflection pillars.
  void gradPanel(float x, float y, float z, float w, float h, Color c,
                 float aTop, float aBottom, float yaw = 0) {
    const Transform tr = at(x, y, z, yaw);
    b.quadAlpha(tr.apply({-w/2,-h/2,0}), tr.apply({w/2,-h/2,0}),
                tr.apply({w/2,h/2,0}), tr.apply({-w/2,h/2,0}), c,
                {glow * aBottom * unitAlpha, glow * aBottom * unitAlpha,
                 glow * aTop * unitAlpha, glow * aTop * unitAlpha},
                true, true);
  }
  void lantern(float x, float y, float z, float size, Color c) {
    box(x, y, z, size, size * 1.35f, size, c, .92f, 0, 0, 0, true);
    mote(x, y, z, size * 1.15f, gold(), .55f + .3f * beat);
    line(x, y + size * .7f, z, x, y + size * 2.1f, z, .035f, silver(), .6f);
  }
  void candle(float x, float y, float z, float h) {
    cyl(x, y + h / 2, z, .09f, h, silver(), .95f);
    const float flicker = .7f + .3f * std::sin(t * 7.f + x * 3.1f + z);
    mote(x, y + h + .16f, z, .13f, gold(), flicker);
  }
  // Far depth layer: backdrop arc + gradient side veils.
  void backdrop() {
    ringFace(0, 2.4f, 7.5f, 8.6f, 9.3f, C(0), .16f + .10f * beat, t * .03f);
    ringFace(0, 2.4f, 8.2f, 10.4f, 10.8f, C(2), .10f, -t * .02f);
    gradPanel(-7.6f, 1.8f, 5.5f, 2.6f, 8.5f, C(3), .30f, 0.f, .35f);
    gradPanel(7.6f, 1.8f, 5.5f, 2.6f, 8.5f, C(3), .30f, 0.f, -.35f);
  }
  // Mid depth layer: festive companions (lanterns/candles) orbiting the
  // hero, count scaled by specialFestivity + tier, bobbing on mid band.
  void companions(int companionIndex) {
    // Beta4: many varied companions in three layered shells around the
    // hero (lanterns, candles, crystal shards, orbs, paper planes,
    // star crosses, buoys, jewel boxes), each bobbing with a beat-phase
    // lag so the ring ripples into the next beat; chorus lifts the
    // whole ring and secondary breathing swells it slowly.
    const int base = lp::segmentsFor(tier, 5, 8, 12, 18);
    int want = int(float(base) * festivity() * compact);
    want = std::min(want, b.remaining() / 3);
    const float chorusLift = chorus * .8f + chorus01 * .35f;
    const bool grounded = heroGrounded(companionIndex);
    const float floorY = grounded
        ? sceneInfo(companionIndex).baseY + .85f : 0.f;
    for (int i = 0; i < want; ++i) {
      const float shell = float(i % 3);
      const float a = lp::kTau * float(i) / float(std::max(1, want)) +
                      t * (.10f + .04f * shell) + shell * .7f;
      const float r = 5.2f + shell * 1.9f + hash(uint32_t(i * 7)) * 1.3f;
      const float lag = beatPhase >= 0.f
          ? std::sin((beatPhase - float(i) * .045f) * lp::kTau) : 0.f;
      const float x = std::cos(a) * r, z = std::sin(a) * r * .82f + .6f;
      float y = -1.6f + shell * 1.7f +
                hash(uint32_t(i * 7 + 1)) * 2.2f +
                std::sin(t * 1.3f + float(i) * 1.9f) *
                    (.20f + .34f * mid) +
                lag * (.14f + .30f * prePulse) + chorusLift +
                secondary * .25f;
      // Beta5: companions never dip through the domain floor.
      if (grounded) y = std::max(y, floorY);
      const Color mat = materialMat(i, .45f + .4f * hash(uint32_t(i * 7 + 2)));
      switch (i % 8) {
        case 0: lantern(x, y, z, .30f, C(i % 2 ? 1 : 0)); break;
        case 1: candle(x, y - .5f, z, .8f); break;
        case 2: coneS(x, y, z, .30f, 1.15f, mat, .9f, segS, .18f, true);
                layeredMote(x, y + .75f, z, .13f, mat, .8f); break;
        case 3: b.sphere(at(x, y, z), {}, .34f, std::max(6, segS / 2), 4,
                         mat, alpha * .95f, true);
                ringFlatS(x, y, z, .48f, .56f, mat, .6f, segS); break;
        case 4: {  // paper plane companion
          const float hd = -a;
          tri(x + std::sin(hd) * .55f, y, z + std::cos(hd) * .55f,
              x - std::sin(hd) * .4f + std::cos(hd) * .45f, y + .16f,
              z - std::cos(hd) * .4f - std::sin(hd) * .45f,
              x - std::sin(hd) * .3f, y - .08f, z - std::cos(hd) * .3f,
              C(1), .95f);
          lineFade(x - std::sin(hd) * 1.2f, y - .06f,
                   z - std::cos(hd) * 1.2f, x, y, z, .04f, mat, 0.f, .6f);
          break;
        }
        case 5: starCross(x, y, z, .34f, mat, .85f); break;
        case 6: latheAt(x, y - .55f, z,
                        {{.34f,0},{.20f,.45f},{.12f,.85f},{.26f,1.05f}},
                        segS, mat, .95f);
                layeredMote(x, y + .68f, z, .12f, goldMat(.9f), .85f);
                break;
        default: bevel(x, y, z, .52f, .52f, .52f, .14f, mat, .95f,
                       t * .6f + float(i), true);
                 layeredMote(x, y, z, .16f, C(1), .7f); break;
      }
    }
    // Glitter dust (treble layer), front depth.
    const int glitter = std::min(
        int(float(lp::segmentsFor(tier, 6, 12, 20, 32)) * festivity()),
        b.remaining());
    for (int i = 0; i < glitter; ++i) {
      const float h1 = hash(uint32_t(500 + i * 3)), h2 = hash(uint32_t(501 + i * 3));
      mote((h1 - .5f) * 13.f, -1.8f + h2 * 6.5f, -2.5f + h1 * 3.f,
           .05f + .05f * treble, i % 3 ? gold() : silver(),
           (.25f + .75f * std::abs(std::sin(t * 2.6f + h1 * 21.f))) *
               (.45f + .55f * treble));
    }
  }
  // Mirrored floor sheen: reflective disc + gradient reflection pillars
  // under the hero (cheap mirrored quads, setting-gated by caller).
  void floorReflection() {
    ringFlat(0, -2.62f, .4f, 3.4f, 5.6f, glass(), .20f + .14f * bass);
    disc(0, -2.60f, .4f, 3.3f, C(0), .10f, 0.f);
    for (int i = -3; i <= 3; ++i) {
      const float x = float(i) * 1.35f;
      gradPanel(x, -3.55f, .2f, .85f, 1.9f, i % 2 ? gold() : C(0),
                .34f + .2f * beat, 0.f);
    }
  }
  // Chorus moment: distinct burst per motif group, scaled by festivity.
  void chorusBurst(int index) {
    if (chorus <= .02f) return;
    const float u = 1.f - chorus;  // expansion progress
    const int n = std::min(
        int(float(lp::segmentsFor(tier, 8, 14, 22, 30)) * festivity()),
        b.remaining());
    switch (motifGroup(index)) {
      case MotifGroup::Piano:  // key-light wave rings off the piano
        ringFlat(0, -1.7f + u * 2.2f, 0, 2.f + u * 5.f, 2.3f + u * 5.f,
                 gold(), .75f * chorus);
        ringFlat(0, -1.7f + u * 3.4f, 0, 1.2f + u * 4.f, 1.45f + u * 4.f,
                 C(1), .6f * chorus);
        break;
      case MotifGroup::Sky:  // radial star burst
        for (int i = 0; i < n; ++i) {
          const float a = lp::kTau * float(i) / float(std::max(1, n));
          lineFade(std::cos(a) * (2.f + u * 2.f), 1.f + std::sin(a) * (2.f + u * 2.f),
                   2.f, std::cos(a) * (3.4f + u * 4.5f),
                   1.f + std::sin(a) * (3.4f + u * 4.5f), 2.f, .09f,
                   i % 2 ? gold() : C(1), .85f * chorus, 0.f);
        }
        break;
      case MotifGroup::Surround:  // expanding ring wave around player
        ringFlat(0, -.6f + u * 2.6f, 0, 3.f + u * 6.f, 3.35f + u * 6.f,
                 C(1), .7f * chorus);
        break;
      case MotifGroup::Journey:  // trail arc sweeping past
        ringFace(0, .8f, 1.f, 4.6f, 5.0f, gold(), .7f * chorus,
                 u * lp::kPi, lp::kPi * 1.2f, u * lp::kTau);
        break;
      case MotifGroup::Incursion:  // sky event: no hero detail
      break;
      case MotifGroup::Stage:  // confetti fall + spotlight sweep
        for (int i = 0; i < n; ++i) {
          const float h1 = hash(uint32_t(700 + i * 3));
          mote((h1 - .5f) * 11.f, 5.2f - u * 6.5f - h1 * 1.5f,
               -1.f + hash(uint32_t(701 + i * 3)) * 3.f, .13f,
               C(i % 3), .9f * chorus);
        }
        lineFade(-5.5f, 5.6f, 0, std::sin(t * 2.2f) * 3.5f, -2.2f, 0, .16f,
                 gold(), .65f * chorus, .05f);
        lineFade(5.5f, 5.6f, 0, -std::sin(t * 2.2f) * 3.5f, -2.2f, 0, .16f,
                 silver(), .65f * chorus, .05f);
        break;
    }
  }
  // Floating environment title during intro: tiny 3x5 glyph motes.
  // Tier 0 keeps the light reveal only (budget); caller gates intro.
  void titleGlyphs(const char* name, float titleAlpha) {
    if (tier < 1 || titleAlpha <= .02f) return;
    static constexpr uint8_t kFont[26][5] = {
        {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},
        {7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},
        {5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{2,5,5,5,2},
        {6,5,6,4,4},{2,5,5,6,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
        {5,5,5,5,7},{5,5,5,5,2},{5,5,5,7,5},{5,5,2,5,5},{5,5,2,2,2},
        {7,1,2,4,7}};
    int len = 0;
    while (name[len]) ++len;
    const float cell = .30f, advance = cell * 4.f;
    const float totalW = advance * float(len) - cell;
    const float y0 = 6.4f;
    for (int i = 0; i < len; ++i) {
      const char ch = name[i];
      if (ch == ' ') continue;
      const int gi = (ch >= 'A' && ch <= 'Z') ? ch - 'A'
                     : (ch >= 'a' && ch <= 'z') ? ch - 'a' : -1;
      if (gi < 0) continue;
      const float x0 = -totalW / 2 + advance * float(i);
      const float rise = std::min(1.f, introAge * 1.4f - float(i) * .05f);
      if (rise <= 0.f) continue;
      for (int row = 0; row < 5; ++row)
        for (int col = 0; col < 3; ++col) {
          if (!(kFont[gi][row] & (4 >> col))) continue;
          if (b.remaining() <= 4) return;
          mote(x0 + float(col) * cell,
               y0 + float(4 - row) * cell - (1.f - rise) * .8f, 1.5f,
               cell * .42f, gold(), titleAlpha * rise);
        }
    }
  }
  // Cinematic intro light reveal: sweeping ring + rising veil.
  void introReveal() {
    if (intro >= .999f) return;
    const float u = intro;
    ringFace(0, 1.6f, 1.f, 1.f + u * 7.5f, 1.35f + u * 7.5f, gold(),
             .8f * (1.f - u) + .15f, u * 1.2f);
    gradPanel(0, -1.f + u * 3.2f, -1.2f, 12.f, 5.5f, C(1),
              .30f * (1.f - u), 0.f);
    for (int i = 0; i < 5; ++i) {
      const float x = -4.8f + float(i) * 2.4f;
      lineFade(x, -2.4f, 0, x * .55f, -2.4f + u * 7.5f, 1.f, .10f,
               i % 2 ? silver() : gold(), .55f * (1.f - u * .6f), 0.f);
    }
  }
  void tree(float x, float y, float z, float h, Color canopy, float a = 1) {
    cyl(x, y + h * .3f, z, h * .05f, h * .6f, C(3));
    sphereS(x, y + h * .78f, z, h * .30f, canopy, a);
    sphereS(x - h * .2f, y + h * .62f, z, h * .20f, canopy, a * .9f);
    sphereS(x + h * .2f, y + h * .66f, z, h * .22f, canopy, a * .9f);
  }

  // ---- Beta3 primitive wrappers (active root frame) --------------------
  void bevel(float x, float y, float z, float sx, float sy, float sz,
             float bev, Color c, float a = 1, float yaw = 0,
             bool emissive = false) {
    b.bevelBox(at(x, y, z, yaw), {}, {sx, sy, sz}, bev, c, alpha * a,
               emissive);
  }
  void latheAt(float x, float y, float z,
               const std::vector<std::array<float, 2>>& profile, int seg,
               Color c, float a = 1, bool emissive = false, float yaw = 0,
               float pitch = 0, float roll = 0, float scaleX = 1,
               float scaleZ = 1, bool capped = true) {
    Transform tr = at(x, y, z, yaw, pitch, roll);
    tr.scale.x *= scaleX;
    tr.scale.z *= scaleZ;
    b.lathe(tr, {}, profile, seg, c, alpha * a, emissive, nullptr, capped);
  }
  void extrudeAt(float x, float y, float z,
                 const std::vector<std::array<float, 2>>& poly, float depth,
                 Color c, float a = 1, float yaw = 0, bool emissive = false) {
    b.extrude(at(x, y, z, yaw), {}, poly, depth, c, alpha * a, emissive);
  }
  void sphereTerm(float x, float y, float z, float r, Color lit, Color dark,
                  float a = 1, float phase = 1, const Color* alt = nullptr) {
    b.sphereTerminator(at(x, y, z), {}, r, seg, rings, lit, dark, alpha * a,
                       phase, alt);
  }
  void gradQuadLocal(Vec a, Vec bb, Vec c, Vec d, Color colA, Color colB,
                     float aA, float aB, int strips = 4) {
    b.gradQuad(P(a.x, a.y, a.z), P(bb.x, bb.y, bb.z), P(c.x, c.y, c.z),
               P(d.x, d.y, d.z), colA, colB, glow * aA, glow * aB, strips,
               true);
  }
  void shadowDisc(float x, float y, float z, float r, float a) {
    b.contactShadow(root, {x, y, z}, r, std::max(4, segD / 4), alpha * a);
  }
  void floorDisc(float x, float y, float z, float r, Color c, float a,
                 float rim = 0, int seg = -1) {
    b.discFlat(root, {x, y, z}, r, seg > 0 ? seg : segD, c, glow * a, rim,
               true);
  }
  void ringFlatS(float x, float y, float z, float inner, float outer,
                 Color c, float a, int segments) {
    b.ring(at(x, y, z), {}, inner, outer, segments, c,
           glow * a * unitAlpha, true);
  }
  void outlineLocal(const std::vector<Vec>& pts, float w, Color c, float a,
                    bool closed = false) {
    std::vector<Vec> world;
    world.reserve(pts.size());
    for (const Vec& v : pts) world.push_back(P(v.x, v.y, v.z));
    b.polyline(world, w * root.scale.x, c, glow * a, closed);
  }
  Color goldMat(float u = .75f) const {
    return lp::blendColor(lp::gradientColor(lp::goldMaterial(), u), C(1), .15f);
  }
  Color silverMat(float u = .7f) const {
    return lp::blendColor(lp::gradientColor(lp::silverMaterial(), u), C(0), .15f);
  }
  Color crystalMat(float u = .7f) const {
    return lp::blendColor(lp::gradientColor(lp::crystalMaterial(), u), C(0), .2f);
  }
  Color glassMat(float u = .6f) const {
    return lp::blendColor(lp::gradientColor(lp::glassMaterial(), u), C(2), .18f);
  }
  // Beta4 layered materials: gradient position breathes with the beat
  // phase so trim shimmers through deep->base->highlight, not flat.
  Color materialMat(int kind, float u) const {
    MatCacheEntry& cache = matCache[size_t(kind & 7)];
    if (cache.u == u && cache.t == t && cache.pre == prePulse &&
        cache.beat == beat)
      return cache.c;
    const float shimmer = .12f * std::sin(t * 1.7f + u * 9.f) +
                          .18f * prePulse + .10f * beat;
    const float uu = std::clamp(u + shimmer, 0.f, 1.f);
    Color out;
    switch (kind & 7) {
      case 0: out = goldMat(uu); break;
      case 1: out = silverMat(uu); break;
      case 2: out = crystalMat(uu); break;
      case 3: out = glassMat(uu); break;
      case 4: out = lp::blendColor(
                  lp::gradientColor(lp::roseGoldMaterial(), uu),
                  C(0), .15f); break;
      case 5: out = lp::blendColor(
                  lp::gradientColor(lp::pearlMaterial(), uu),
                  C(1), .15f); break;
      case 6: out = lp::blendColor(
                  lp::gradientColor(lp::emeraldMaterial(), uu),
                  C(2), .20f); break;
      default: out = lp::blendColor(
                  lp::gradientColor(lp::obsidianMaterial(), uu),
                  C(3), .25f); break;
    }
    cache = {u, t, prePulse, beat, out};
    return out;
  }
  // Layered glow mote: bright core + soft halo (2 quads).
  void layeredMote(float x, float y, float z, float size, Color c, float a) {
    mote(x, y, z, size * 1.9f, c, a * .28f);
    mote(x, y, z, size, c, a);
  }
  // Four-point star sparkle (2 crossed lines + core).
  void starCross(float x, float y, float z, float size, Color c, float a) {
    line(x - size, y, z, x + size, y, z, size * .16f, c, a);
    line(x, y - size, z, x, y + size, z, size * .16f, c, a);
    mote(x, y, z, size * .30f, c, a);
  }
  // Nebula puff: stacked translucent gradient veils + embedded stars.
  void nebula(float x, float y, float z, float w, float h, float yaw,
              int seedOff) {
    for (int layer = 0; layer < 3; ++layer) {
      const float f = 1.f - float(layer) * .28f;
      gradPanel(x, y, z, w * f, h * f,
                lp::blendColor(C(layer % 2 ? 2 : 0), C(3), .35f),
                .10f + .05f * float(layer), 0.f,
                yaw + float(layer) * .35f);
    }
    for (int i = 0; i < 4; ++i) {
      const float h1 = hash(uint32_t(seedOff + i * 3));
      const float h2 = hash(uint32_t(seedOff + i * 3 + 1));
      mote(x + (h1 - .5f) * w * .7f, y + (h2 - .5f) * h * .7f, z, .10f,
           C(1), .35f + .55f * std::abs(std::sin(t * 1.9f + h1 * 21.f)));
    }
  }

  // ---- Beta3 domain layers (root = domainRoot, player at origin) -------
  enum class PropKind { Pillar, Candelabra, Tree, Crystal, LanternPost,
                        NeonPost, Mirror, Coral, Cactus, Brazier, Buoy,
                        SketchPost, RiftShard };
  static PropKind propKindFor(int index) {
    static constexpr PropKind kKinds[kCount] = {
        PropKind::Candelabra, PropKind::Tree,       PropKind::Pillar,
        PropKind::Crystal,    PropKind::LanternPost, PropKind::Buoy,
        PropKind::Crystal,    PropKind::Crystal,    PropKind::Pillar,
        PropKind::SketchPost, PropKind::NeonPost,   PropKind::LanternPost,
        PropKind::Pillar,     PropKind::Mirror,     PropKind::Tree,
        PropKind::LanternPost, PropKind::LanternPost, PropKind::Pillar,
        PropKind::Crystal,    PropKind::Brazier,    PropKind::Brazier,
        PropKind::Tree,       PropKind::LanternPost, PropKind::Cactus,
        PropKind::Crystal,    PropKind::Coral,      PropKind::LanternPost,
        PropKind::Candelabra, PropKind::Tree,       PropKind::Pillar,
        PropKind::RiftShard};
    return kKinds[size_t(std::clamp(index, 0, kCount - 1))];
  }
  // One thematic perimeter prop. Shape family is per motif group/kind,
  // tint + height vary per motif; `pulse` is the perimeter-wave light.
  // `simple` = far-object LOD (Beta6 large domains): short profile,
  // no tier>=2 extras, fewer segments; silhouette + light stay.
  void perimeterProp(int index, float x, float z, float yaw, float h,
                     float pulse, bool farLod = false,
                     bool cheap = false) {
    if (cheap) {  // Beta22 Low core LOD: silhouette + light only
      panel(x, h * .5f, z, h * .55f, h, C(0), .8f, yaw, true);
      mote(x, h + .2f, z, .16f, materialMat(index, .85f),
           .55f + .45f * pulse);
      return;
    }
    const int segP = farLod ? 4 : lp::segmentsFor(tier, 4, 5, 6, 8);
    const float topA = .55f + .45f * pulse + .25f * beat;
    auto prof = [&](std::vector<std::array<float, 2>> full,
                    std::vector<std::array<float, 2>> simple) {
      return (tier == 0 || farLod) ? simple : full;
    };
    const float moteSize = .15f + .13f * pulse;
    switch (propKindFor(index)) {
      case PropKind::Pillar:
        latheAt(x, 0, z,
                prof({{.36f,0},{.22f,h*.14f},{.27f,h*.78f},{.42f,h}},
                     {{.34f,0},{.24f,h*.6f},{.4f,h}}),
                segP, C(1), .95f, false, yaw, 0, 0, 1, 1, false);
        box(x, h + .16f, z, .8f, .3f, .8f, goldMat(), .95f, yaw, 0, 0, true);
        if (tier >= 2 && !farLod)
          ringFlatS(x, h + .34f, z, .30f, .44f, goldMat(.9f),
                    .5f + .4f * pulse, segP);
        mote(x, h + .55f, z, moteSize, goldMat(.9f), topA);
        break;
      case PropKind::Candelabra:
        latheAt(x, 0, z,
                prof({{.34f,0},{.13f,h*.3f},{.2f,h*.62f},{.11f,h*.9f}},
                     {{.3f,0},{.14f,h*.55f},{.11f,h*.9f}}),
                segP, goldMat(.6f), .95f, false, yaw, 0, 0, 1, 1, false);
        for (int i = -1; i <= 1; ++i) {
          const float dx = std::cos(yaw) * float(i) * .42f;
          const float dz = -std::sin(yaw) * float(i) * .42f;
          line(x, h * .82f, z, x + dx, h * .95f, z + dz, .045f, goldMat(), .8f);
          mote(x + dx, h * 1.02f, z + dz, moteSize * .8f, goldMat(.95f), topA);
        }
        break;
      case PropKind::Tree:
        cylS(x, h * .3f, z, .13f, h * .6f, C(3), 1.f, segP);
        coneS(x, h * .78f, z, h * .30f, h * .62f, C(index == 1 ? 0 : 2), .92f,
              segP);
        if (tier >= 2 && !farLod)
          coneS(x, h * .98f, z, h * .20f, h * .4f, C(0), .9f, segP);
        mote(x, h * 1.12f, z, moteSize, C(1), topA);
        break;
      case PropKind::Crystal:
        coneS(x, h * .5f, z, .42f, h, crystalMat(), .9f, segP, .12f, true);
        if (tier >= 2 && !farLod)
          coneS(x + .45f, h * .3f, z + .2f, .26f, h * .6f, C(0), .85f, segP,
                -.3f, true);
        mote(x, h + .25f, z, moteSize, crystalMat(.95f), topA);
        break;
      case PropKind::LanternPost:
        cylS(x, h * .45f, z, .09f, h * .9f, C(3), 1.f, segP);
        box(x, h * .98f, z, .42f, .55f, .42f, C(0), .95f, yaw, 0, 0, true);
        mote(x, h * .98f, z, moteSize * 1.5f, goldMat(.9f), topA * .8f);
        break;
      case PropKind::NeonPost:
        box(x, h * .5f, z, .16f, h, .16f, C(0), 1.f, yaw, 0, 0, true);
        box(x, h * .86f, z, .85f, .13f, .13f, C(1), 1.f, yaw, 0, 0, true);
        mote(x, h + .2f, z, moteSize, C(1), topA);
        break;
      case PropKind::Mirror:
        panel(x, h * .55f, z, 1.15f, h * 1.05f, silverMat(.85f),
              .5f + .3f * pulse, yaw, true);
        box(x, h * .55f, z, 1.35f, h * 1.18f, .1f, C(3), .9f, yaw);
        mote(x, h * 1.2f, z, moteSize, C(2), topA);
        break;
      case PropKind::Coral:
        cylS(x, h * .4f, z, .15f, h * .8f, C(0), 1.f, segP);
        cylS(x + .38f, h * .62f, z, .10f, h * .55f, C(0), 1.f, segP, 0, -.55f);
        cylS(x - .38f, h * .66f, z, .10f, h * .5f, C(2), 1.f, segP, 0, .55f);
        mote(x, h * .92f, z, moteSize * 1.2f, C(2), topA);
        break;
      case PropKind::Cactus:
        cylS(x, h * .5f, z, .26f, h, C(2), 1.f, segP);
        cylS(x + .42f, h * .62f, z, .16f, h * .42f, C(2), 1.f, segP);
        cylS(x + .24f, h * .45f, z, .14f, .5f, C(2), 1.f, segP, 0,
             lp::kPi / 2);
        mote(x, h + .18f, z, moteSize, C(0), topA);
        break;
      case PropKind::Brazier:
        latheAt(x, 0, z,
                prof({{.4f,0},{.16f,h*.35f},{.5f,h*.72f},{.56f,h*.8f}},
                     {{.38f,0},{.2f,h*.45f},{.54f,h*.8f}}),
                segP, C(3), .95f, false, yaw, 0, 0, 1, 1, false);
        coneS(x, h * .98f, z, .34f, h * .42f * (1.f + .3f * beat), C(0), .9f,
              segP, 0, true);
        mote(x, h * 1.15f, z, moteSize * 1.3f, goldMat(.9f), topA);
        break;
      case PropKind::Buoy:
        latheAt(x, 0, z,
                prof({{.42f,0},{.3f,h*.4f},{.16f,h*.85f},{.3f,h}},
                     {{.4f,0},{.22f,h*.6f},{.3f,h}}),
                segP, C(2), .95f, false, yaw, 0, 0, 1, 1, false);
        ringFlatS(x, h * .55f, z, .34f, .46f, C(1), .5f + .4f * pulse, segP);
        mote(x, h + .3f, z, moteSize * 1.4f, C(1), topA);
        break;
      case PropKind::RiftShard: {
        // Segmented fractured shard: two sheared crystal halves with
        // a glowing crack seam, alternating universe tint by pulse.
        coneS(x, h * .42f, z, .46f, h * .84f, C(0), .92f, segP, .16f, true);
        coneS(x + .34f, h * .58f, z + .12f, .30f, h * .72f, C(2), .90f,
              segP, -.34f, true);
        if (tier >= 2 && !farLod)
          ringFlatS(x, h * .66f, z, .52f, .64f, C(1),
                    .45f + .4f * pulse, segP);
        lineFade(x - .3f, h * .12f, z, x + .38f, h * .92f, z, .05f,
                 C(1), .25f, .55f + .45f * pulse);
        mote(x, h + .28f, z, moteSize * 1.3f, C(1), topA);
        break;
      }
      case PropKind::SketchPost:
        if (tier >= 1) {
          const float w2 = .34f;
          outlineLocal({{x-w2,0,z},{x+w2,0,z},{x+w2,h,z},{x-w2,h,z}},
                       .05f, C(0), .9f, true);
        } else {
          box(x, h * .5f, z, .12f, h, .12f, C(0), .95f, yaw, 0, 0, true);
        }
        mote(x, h + .22f, z, moteSize, C(2), topA);
        break;
    }
  }


  // Beta6 composition layer: objects spread evenly around the whole
  // domain instead of clustering on the hero point. Stratified motif
  // clusters occupy every quadrant (back/sides alive) in radius bands
  // with breathing space between them; loose symmetry (mirror pairs
  // for piano/stage, sector stratification for sky/surround, a winding
  // waypoint spiral for journey) and a tall-short-medium rhythm keep
  // it composed rather than random. The hero stays the focus through
  // the gate, stepping stones, converging floor light lines and a
  // size/brightness gradient (front clusters larger and brighter,
  // back clusters smaller/dimmer but present). Runs inside the domain
  // budget share, replacing part of the unstructured domain fill.
  void compositionLayer(int index) {
    const float R = domainR;
    if (R <= 0.f) return;
    const bool surround = sceneInfo(index).placement == Placement::Surround;
    const MotifGroup group = motifGroup(index);
    const float compactF = std::clamp(R / 21.f, .42f, 2.35f);
    const int beforeAll = int(b.quads.size());
    // Floor light lines: converging guides feet -> hero plinth (the
    // stepping stones sit between them); surround gets equal radial
    // guides, since its hero is the ring around the player.
    if (!surround) {
      const float hx = heroLocal.x, hz = heroLocal.z;
      for (int side = -1; side <= 1; side += 2) {
        lineFade(float(side) * 1.9f * compactF, .08f, 1.1f,
                 hx + float(side) * 2.7f * compactF, .08f, hz * .94f,
                 .075f * compactF, goldMat(.85f),
                 .55f + .30f * beat, .16f);
        if (tier >= 1)
          lineFade(float(side) * 3.1f * compactF, .08f, .4f,
                   hx + float(side) * 4.3f * compactF, .08f, hz * .90f,
                   .05f * compactF, materialMat(side + 2, .7f), .30f,
                   .08f);
      }
    } else {
      for (int i = 0; i < 4; ++i) {
        const float a = lp::kPi / 4.f + float(i) * lp::kPi / 2.f;
        lineFade(std::cos(a) * 3.2f, .08f, std::sin(a) * 3.2f,
                 std::cos(a) * R * .72f, .08f, std::sin(a) * R * .72f,
                 .06f * compactF, goldMat(.8f), .45f + .25f * beat, .10f);
      }
    }
    // Beta22: trimmed domain core -- fewer, cheaper clusters; the
    // world transform carries the scene now.
    const int count = lp::segmentsFor(tier, 4, 5, 6, 8);
    static constexpr float kRhythm[3] = {1.16f, .80f, .98f};
    float prevX = 0, prevZ = 0;
    bool havePrev = false;
    for (int i = 0; i < count; ++i) {
      const float h1 = hash(uint32_t(4200 + i * 11));
      const float h2 = hash(uint32_t(4201 + i * 11));
      float a = 0, rFrac = .55f;
      switch (group) {
        case MotifGroup::Piano:
        case MotifGroup::Stage: {
          // Mirror pairs flanking the hero aisle: front pair, side
          // pairs, back pair (loose symmetry via height/radius jitter).
          const int pairs = std::max(1, count / 2);
          int pair = i / 2;
          // Beta22: back pair second, so all quadrants are occupied
          // even if the trimmed core budget ends mid-layer.
          if (pairs > 2 && pair == 1) pair = pairs - 1;
          else if (pairs > 2 && pair == pairs - 1) pair = 1;
          const float u = pairs > 1 ? float(pair) / float(pairs - 1) : 0.f;
          const float off = .62f + u * 2.13f;  // .62 .. 2.75 rad
          a = lp::kPi / 2.f + (i % 2 ? off : -off) + (h1 - .5f) * .07f;
          rFrac = .46f + .34f * u;
          break;
        }
        case MotifGroup::Journey: {
          // Winding waypoint spiral around the player.
          a = lp::kPi / 2.f + float(i) * 1.35f + (h1 - .5f) * .12f;
          rFrac = .36f + .44f * float(i) / float(std::max(1, count - 1));
          break;
        }
        default: {  // Sky / Surround: one cluster per sector.
          // Opposite sectors first so quadrants land early under
          // the trimmed core budget.
          const int si = (i % 2 == 0) ? i / 2 : count / 2 + i / 2;
          a = (float(si) + .5f) * lp::kTau / float(count) + .39f +
              (h1 - .5f) * .18f;
          rFrac = (si % 2 ? .68f : .48f) + .08f * h2;
          break;
        }
      }
      rFrac = std::clamp(rFrac + (h2 - .5f) * .06f, .34f, .84f);
      const float r = R * rFrac;
      const float x = std::cos(a) * r, z = std::sin(a) * r;
      const float front = surround ? .5f : .5f + .5f * std::sin(a);
      const float scale = surround ? 1.f : .72f + .55f * front;
      const float pulse = .22f + .78f * front;
      const float h = (2.6f + h1 * 1.5f) * compactF * scale *
                      kRhythm[i % 3];
      const float yaw = std::atan2(-std::cos(a), -std::sin(a));
      const bool farLod = true;  // Beta22 trimmed core: silhouette LOD
      const int before = int(b.quads.size());
      if (tier == 0 && group != MotifGroup::Incursion) {
        // Beta22 Low core LOD: silhouette + light in every quadrant.
        panel(x, h * .5f, z, h * .55f, h, C(0), .8f, yaw, true);
        mote(x, h + .2f, z, .16f, materialMat(index, .85f),
             .55f + .45f * pulse);
      } else if (group == MotifGroup::Sky) {
        // Floating crystal shard + halo + sparkle (sky motifs dress
        // the air, not just the floor).
        const float y = (2.0f + h2 * 2.4f) * compactF;
        coneS(x, y, z, .34f * compactF * scale, h * .9f, crystalMat(),
              .88f, farLod ? 4 : std::min(segS, 10), .18f * std::sin(t + h1 * 8.f), true);
        if (tier >= 1 && !farLod)
          ringFlatS(x, y - h * .32f, z, .55f * compactF, .68f * compactF,
                    goldMat(.8f), .35f + .35f * pulse, std::max(6, segS / 2));
        starCross(x, y + h * .62f, z, .30f * compactF * scale, C(1),
                  .45f + .5f * pulse);
      } else if (group == MotifGroup::Incursion) {
        // Fractured universe-zone cluster: sheared twin shards (the
        // two universe tints), a broken orbit ring and a crack seam
        // running to the floor. Sector placement above spreads the
        // zones through every quadrant of the 72-block domain.
        const float y = (2.4f + h2 * 3.2f) * compactF;
        const int shardSeg = farLod ? 5 : std::min(segS, 10);
        coneS(x, y, z, .52f * compactF * scale, h * 1.05f, C(0), .92f,
              shardSeg, .22f * std::sin(t + h1 * 8.f), true);
        coneS(x + .8f * compactF, y + h * .18f, z + .3f * compactF,
              .36f * compactF * scale, h * .8f, C(2), .90f, shardSeg,
              -.38f, true);
        if (tier >= 1 && !farLod)
          ringFlatS(x, y - h * .30f, z, .85f * compactF, 1.0f * compactF,
                    C(1), .35f + .4f * pulse, std::max(6, segS / 2));
        lineFade(x, y - h * .45f, z, x + .5f * compactF, .08f, z,
                 .06f * compactF, C(1), .55f + .35f * pulse, .06f);
        starCross(x, y + h * .72f, z, .34f * compactF * scale, C(1),
                  .45f + .5f * pulse);
        layeredMote(x - .9f * compactF, y + h * .3f, z,
                    .16f * compactF, C(2), .5f + .45f * pulse);
      } else {
        perimeterProp(index, x, z, yaw, h, pulse * (.5f + .5f * beat),
                      farLod, tier == 0);
        if (tier >= 2) {
          // Motif-specific companion dressing at the cluster base.
          const float tx = -std::sin(a), tz = std::cos(a);  // tangent
          switch (group) {
            case MotifGroup::Piano:
              for (int sd = -1; sd <= 1; sd += 2) {
                const float cx = x + tx * float(sd) * .8f * compactF;
                const float cz = z + tz * float(sd) * .8f * compactF;
                const float ch = (sd < 0 ? .65f : .85f) * compactF * scale;
                cylS(cx, ch / 2, cz, .09f * compactF, ch, C(1), .95f, 5);
                mote(cx, ch + .16f * compactF, cz, .13f * compactF,
                     goldMat(.95f), .55f + .45f * pulse);
              }
              break;
            case MotifGroup::Journey:
              lantern(x + tx * 1.1f * compactF, 1.15f * compactF,
                      z + tz * 1.1f * compactF, .26f * compactF, C(1));
              break;
            case MotifGroup::Surround:
              ringFlatS(x, .07f, z, .95f * compactF, 1.12f * compactF,
                        materialMat(i, .8f), .35f + .3f * beat, std::max(6, segS / 2));
              break;
            default:  // Stage footlight toward the centre.
              layeredMote(x - std::cos(a) * 1.2f * compactF,
                          .35f * compactF,
                          z - std::sin(a) * 1.2f * compactF,
                          .17f * compactF * scale, goldMat(.9f),
                          .45f + .5f * pulse);
              break;
          }
        }
      }
      if (group == MotifGroup::Journey && havePrev && tier >= 1)
        lineFade(prevX, .08f, prevZ, x, .08f, z, .055f * compactF,
                 materialMat(i, .75f), .12f, .38f + .3f * beat);
      prevX = x; prevZ = z; havePrev = true;
      if (int(b.quads.size()) > before) {  // emitted, not budget-dropped
        ++compClusters;
        compQuadrants[size_t((z < 0 ? 2 : 0) + (x < 0 ? 0 : 1))]++;
        compRadiusSum += rFrac;
        if (front >= .5f) { compFrontScale += scale; ++compFront; }
        else { compBackScale += scale; ++compBack; }
      }
    }
    compQuads = int(b.quads.size()) - beforeAll;
  }

  // Full domain: floor disc + depth/beat rings, footstep ripples, hero
  // contact shadow + reflection sheen, 360-degree perimeter props, gate
  // arch toward the hero, perimeter wave, overhead depth rings, sky-dome
  // stars and fog-edge gradient. Back side is as alive as the front.
  void buildDomain(int index) {
    const float R = domainR;
    const bool surround = sceneInfo(index).placement == Placement::Surround;
    const float compactF = std::clamp(R / 21.f, .42f, 2.35f);  // Beta6 large R
    const int segHalf = std::max(6, segD / 2);
    // Beta5 footing first (never starved by perimeter/sky): a readable
    // inner floor disc r~3 under the player at much higher alpha and
    // contrast than the wide domain disc, so the pijakan reads at a
    // glance in first person. Alpha is scene-alpha based (not glow),
    // so the 0.82*intensity cap and lyric protection are unchanged.
    {
      const int before = int(b.quads.size());
      const float rIn = std::min(3.0f, R * .62f);
      const int segIn = lp::segmentsFor(tier, 5, 7, 9, 11);  // Beta22 trim
      b.discFlat(root, {0, .045f, 0}, rIn, segIn,
                 lp::blendColor(C(3), C(1), .48f),
                 alpha * (.60f + .22f * beat), .30f, true);
      if (tier >= 2)  // layered inner disc at High/Ultra only
        b.discFlat(root, {0, .055f, 0}, rIn * .62f, segIn,
                   lp::blendColor(C(0), C(1), .38f),
                   alpha * (.52f + .28f * beat), .18f, true);
      b.ringAlpha(root, {0, .065f, 0}, rIn - .17f, rIn, segIn,
                  materialMat(index, .85f), alpha * .92f, alpha * .30f,
                  true);
      if (tier >= 1)
        b.ringAlpha(root, {0, .06f, 0}, rIn * .40f, rIn * .40f + .09f,
                    std::max(5, segD / 4), C(1),
                    alpha * (.55f + .35f * beat), alpha * .15f, true);
      // Beat ring expanding across the inner disc on the beat phase.
      const float bph = beatPhase >= 0.f ? beatPhase
                                         : std::fmod(t * .8f, 1.f);
      const float br = .75f + bph * std::max(.4f, rIn - .95f);
      b.ringAlpha(root, {0, .07f, 0}, br - .06f, br + .06f,
                  std::max(5, segD / 4),
                  goldMat(.9f), alpha * (1.f - bph) * (.45f + .45f * beat),
                  alpha * .05f, true);
      // Radial ticks + centre medallion: orientation you can stand on.
      const int ticks = lp::segmentsFor(tier, 0, 4, 6, 8);  // Beta22 trim
      for (int i = 0; i < ticks; ++i) {
        const float a = lp::kTau * float(i) / float(ticks);
        const float pulse = .5f + .5f * std::sin(
            (beatPhase >= 0.f ? beatPhase : t * .3f) * lp::kTau -
            float(i) * .7f);
        b.line(P(std::cos(a) * rIn * .70f, .065f, std::sin(a) * rIn * .70f),
               P(std::cos(a) * rIn * .94f, .065f, std::sin(a) * rIn * .94f),
               .055f, materialMat(i + 1, .8f),
               alpha * (.35f + .55f * pulse), true);
      }
      b.discFlat(root, {0, .065f, 0}, .52f, std::max(5, segD / 4),
                 lp::blendColor(C(1), goldMat(.9f), .4f),
                 alpha * (.55f + .30f * beat), .25f, true);
      innerFloorQuads = int(b.quads.size()) - before;
    }
    // Hero plinth + contact shadow + floor reflection sheen: the hero
    // stands on this floor, with a stepping-stone path from the player.
    const float hx = surround ? 0.f : heroLocal.x;
    const float hz = surround ? 0.f : heroLocal.z;
    shadowDisc(hx, .04f, hz, (surround ? R * .45f : 4.4f * compactF), .42f);
    {
      // Beta5 stepping stones: a readable path from the inner floor
      // (the player's feet) to the hero plinth -- raised, outlined,
      // alternating left/right like footsteps, with a light wave
      // travelling feet -> hero on the beat phase. Surround heroes
      // get a ring of stones around the inner floor instead. Scene
      // alpha based, inside the domain share (fill backfills less).
      const int before = int(b.quads.size());
      const int stoneSeg = lp::segmentsFor(tier, 3, 5, 5, 6);  // Beta22
      auto stone = [&](float x, float z, float travel, int i) {
        const float r = .60f * compactF;
        const float y = .055f + .03f * travel;
        b.discFlat(root, {x, y, z}, r, stoneSeg,
                   lp::blendColor(C(3), materialMat(i, .65f), .45f),
                   alpha * (.55f + .40f * travel), .22f, true);
        if (tier >= 2)  // outlined stones; Low/Med keep bright disc
          b.ringAlpha(root, {x, y + .012f, z}, r - .09f, r, stoneSeg,
                      materialMat(i, .85f),
                      alpha * (.35f + .60f * travel), alpha * .12f, true);
        // Bright centre mote (1 quad) instead of a centre disc.
        const Vec c0 = P(x, y + .02f, z);
        const Vec rr = root.right * (.16f * compactF);
        const Vec uu = root.forward * (.16f * compactF);
        b.quad(c0 - rr - uu, c0 + rr - uu, c0 + rr + uu, c0 - rr + uu,
               C(1), alpha * (.35f + .60f * travel), true, true);
      };
      if (!surround) {
        // Hero plinth ring the stones lead to (base on this floor).
        ringFlatS(hx, .055f, hz, 4.55f * compactF, 4.85f * compactF,
                  goldMat(.7f), .40f + .30f * beat,
                  std::max(5, segD / 3));
        const float heroDist = std::max(1.f, std::sqrt(hx * hx + hz * hz));
        const float px = -hz / heroDist, pz = hx / heroDist;  // lateral
        const int stones = lp::segmentsFor(tier, 3, 3, 4, 5);  // Beta22
        for (int i = 0; i < stones; ++i) {
          const float u = .10f + .80f * float(i) / float(stones - 1);
          const float travel = .5f + .5f * std::sin(
              (beatPhase >= 0.f ? beatPhase : t * .3f) * lp::kTau - u * 5.f);
          const float side = (i % 2 ? 1.f : -1.f) * .38f * compactF *
                             (1.f - u * .45f);
          stone(hx * u + px * side, hz * u + pz * side, travel, i);
        }
      } else {
        const int stones = lp::segmentsFor(tier, 4, 6, 7, 8);  // Beta22
        for (int i = 0; i < stones; ++i) {
          const float a = lp::kTau * float(i) / float(stones);
          const float travel = .5f + .5f * std::sin(
              (beatPhase >= 0.f ? beatPhase : t * .3f) * lp::kTau -
              float(i) * .8f);
          const float r = std::min(3.0f, R * .62f) + 1.15f * compactF;
          stone(std::cos(a) * r, std::sin(a) * r, travel, i);
        }
      }
      steppingStoneQuads = int(b.quads.size()) - before;
    }
    // Beta10: composition right after footing/stones at every
    // tier (signature world already took its capped share), or
    // the floor/gate core exhausts the domain share before spread.
    compositionLayer(index);
    // Wide floor disc at the player's feet (domain centre y = feet)
    // with concentric motif rings and radial spokes. Ultra gets the
    // full concentric/radial motif; lower tiers scale counts down.
    floorDisc(0, .02f, 0, R, lp::blendColor(C(3), C(0), .35f),
              .20f + .10f * bass, .04f, segHalf);
    floorDisc(0, .03f, 0, R * .45f, lp::blendColor(C(3), C(1), .30f),
              .16f + .08f * bass, .10f, std::max(6, segD / 3));
    const int motifRings = lp::segmentsFor(tier, 1, 2, 2, 3);  // Beta22
    for (int i = 0; i < motifRings; ++i) {
      const float r = R * (.16f + .84f * float(i + 1) / float(motifRings + 1));
      const float wave = .5f + .5f * std::sin(
          (beatPhase >= 0.f ? beatPhase : t * .25f) * lp::kTau -
          float(i) * .8f);
      b.ringAlpha(root, {0, .05f + .012f * float(i), 0}, r - .10f, r + .10f,
                  i == motifRings - 1 ? segHalf : std::max(6, segD / 3),
                  materialMat(i, .55f + .3f * wave),
                  glow * (.16f + .30f * beat + .18f * wave),
                  glow * (.05f + .10f * beat), true);
    }
    const int spokes = lp::segmentsFor(tier, 0, 4, 6, 8);  // Beta22
    for (int i = 0; i < spokes; ++i) {
      const float a = lp::kTau * float(i) / float(spokes) + t * .015f;
      const float pulse = .5f + .5f * std::sin(t * 1.4f - float(i) * .55f);
      lineFade(std::cos(a) * R * .14f, .06f, std::sin(a) * R * .14f,
               std::cos(a) * R * .97f, .06f, std::sin(a) * R * .97f,
               .07f, materialMat(i + 2, .6f),
               glow * (.10f + .22f * pulse + .20f * beat), glow * .02f);
    }
    const int beatRings = 1;  // Beta22 trimmed core
    for (int i = 0; i < beatRings; ++i) {
      const float ph = std::fmod(t * .5f + float(i) / float(beatRings), 1.f);
      const float r = R * (.15f + .85f * ph);
      ringFlatS(0, .07f, 0, r - .07f, r + .07f, goldMat(),
                (1.f - ph) * (.22f + .55f * beat), std::max(8, segD / 3));
    }
    ringFlatS(0, .06f, 0, .85f, 1.02f, C(1), .45f + .4f * beat, segHalf);
    // Footsteps: alternating footprint glows at the player's feet plus
    // expanding ripples from where the player actually stepped.
    if (global.footsteps) {
      const float stepPh = beatPhase >= 0.f ? beatPhase : std::fmod(t * .8f, 1.f);
      for (int side = -1; side <= 1; side += 2) {
        const float on = side < 0 ? (stepPh < .5f ? 1.f : .25f)
                                  : (stepPh < .5f ? .25f : 1.f);
        b.ringAlpha(root, {float(side) * .24f, .07f, side < 0 ? .10f : -.10f},
                    .10f, .24f, lp::segmentsFor(tier, 6, 8, 10, 10), C(1),
                    glow * (.25f + .55f * on * (.4f + .6f * beat)), 0.f,
                    true);
      }
      if (ripples) {
        for (int i = 0; i < rippleCount; ++i) {
          const Vec d = ripples[i].pos - domainRoot.pos;
          const float lx = lp::dot(d, domainRoot.right);
          const float lz = lp::dot(d, domainRoot.forward);
          const float r = .45f + ripples[i].age * 2.4f;
          ringFlatS(lx, .06f, lz, r - .035f, r + .035f, C(1),
                    (1.f - ripples[i].age / 1.6f) * .38f, segHalf);
          ringFlatS(lx, .06f, lz, r * .62f - .03f, r * .62f + .03f, goldMat(),
                    (1.f - ripples[i].age / 1.6f) * .24f, segHalf);
        }
      }
    }
    if (global.floorReflection) {
      floorDisc(hx, .05f, hz * .82f, 5.2f * compactF, glassMat(),
                .18f + .16f * bass, 0.f, segHalf);
      const int strips = lp::segmentsFor(tier, 0, 1, 2, 4);  // Beta22
      for (int i = 0; i < strips; ++i) {
        const float x = hx + (float(i) - float(strips - 1) * .5f) *
                                 1.15f * compactF;
        gradQuadLocal({x - .4f, .06f, hz * .95f}, {x + .4f, .06f, hz * .95f},
                      {x + .7f, .06f, hz * .25f}, {x - .7f, .06f, hz * .25f},
                      materialMat(i + 1, .65f), C(0), .30f + .2f * beat, 0.f,
                      3);
      }
    }
    // Gate arch toward the hero.
    {
      const float gz = std::max(heroLocal.z * .52f, R * .42f);
      const float gs = compactF;
      for (int side = -1; side <= 1; side += 2)
        latheAt(float(side) * 3.4f * gs, 0, gz,
                tier == 0
                    ? std::vector<std::array<float, 2>>{
                          {.44f*gs,0},{.28f*gs,2.6f*gs},{.5f*gs,5.0f*gs}}
                    : std::vector<std::array<float, 2>>{
                          {.44f*gs,0},{.26f*gs,2.4f*gs},{.32f*gs,4.4f*gs},
                          {.5f*gs,5.0f*gs}},
                lp::segmentsFor(tier, 4, 5, 6, 8), C(1), .95f, false, 0, 0,
                0, 1, 1, false);
      b.ring(at(0, 5.0f * gs, gz, 0, lp::kPi / 2), {}, 3.25f * gs,
             3.58f * gs, std::max(8, segD / 3), goldMat(),
             glow * (.65f + .3f * beat), true, lp::kPi, lp::kPi);
      b.ring(at(0, 5.0f * gs, gz, 0, lp::kPi / 2), {}, 2.85f * gs,
             3.02f * gs, std::max(6, segD / 3), crystalMat(),
             glow * (.35f + .35f * prePulse), true, lp::kPi, lp::kPi);
      for (int i = -1; i <= 1; ++i) {
        const float ly = (5.0f + std::sqrt(std::max(
                                     0.f, 1.f - float(i * i) * .25f)) *
                                     3.2f - 1.1f) * gs;
        if (tier < 3) mote(float(i) * 1.7f * gs, ly, gz, .2f, C(1), .9f);
        else lantern(float(i) * 1.7f * gs, ly, gz, .30f * gs,
                     C(i % 2 ? 1 : 0));
      }
      box(0, .12f, gz, 5.6f * gs, .24f, 1.6f * gs, C(3), .95f);
    }
    // Perimeter props, full 360 degrees, wave-lit on the beat. Ultra
    // runs a double ring (tall outer + shorter inner, angle-offset);
    // High adds a sparse inner ring, Low/Medium a single ring.
    const float waveHead = t * 1.15f;
    auto propRing = [&](float radius, int count, float heightScale,
                        float angleOff, int seedOff) {
      count = int(float(count) * (.65f + .35f * std::min(1.f, festivity())));
      // Beta6 far LOD: outer ring of a large domain is silhouette-only.
      const bool farLod = radius > 34.f;
      for (int i = 0; i < count; ++i) {
        const float a = lp::kTau * float(i) / float(std::max(1, count)) +
                        angleOff + hash(uint32_t(seedOff + i * 13)) * .10f;
        const float x = std::cos(a) * radius, z = std::sin(a) * radius;
        float pulse = 0;
        if (global.perimeterWave) {
          float d = std::fmod(a - waveHead, lp::kTau);
          if (d > lp::kPi) d -= lp::kTau;
          if (d < -lp::kPi) d += lp::kTau;
          pulse = std::exp(-d * d * 2.2f) * (.35f + .65f * beat);
        }
        // Rhythm (tall-short-medium) + loose symmetry jitter, and a
        // size gradient toward the hero (+Z front taller/brighter;
        // surround stays even, its hero is the ring itself).
        static constexpr float kRhythm[3] = {1.18f, .78f, .98f};
        const float front = surround ? .5f : .5f + .5f * std::sin(a);
        const float h = (3.1f + hash(uint32_t(seedOff + i * 13 + 5)) * 1.9f) *
                        compactF * heightScale * (1.f + .06f * pulse) *
                        (1.f + .05f * secondary) * kRhythm[i % 3] *
                        (.80f + .40f * front);
        perimeterProp(index, x, z, std::atan2(-std::cos(a), -std::sin(a)), h,
                      pulse * (.55f + .45f * front) + .18f * front, farLod);
      }
    };
    propRing(R * .90f, lp::segmentsFor(tier, 4, 6, 7, 9), 1.f, 0.f, index);
    if (tier >= 3) propRing(R * .74f, 5, .58f, .26f, 900 + index);
    else if (tier == 2) propRing(R * .76f, 3, .55f, .30f, 900 + index);
    // Perimeter wave: light band travelling around the prop ring.
    if (global.perimeterWave) {
      const int waveSeg = lp::segmentsFor(tier, 8, 12, 16, 24);  // Beta22
      for (int i = 0; i < waveSeg; ++i) {
        const float a0 = lp::kTau * float(i) / float(waveSeg);
        const float a1 = lp::kTau * float(i + 1) / float(waveSeg);
        auto waveAlpha = [&](float a) {
          float d = std::fmod(a - waveHead, lp::kTau);
          if (d > lp::kPi) d -= lp::kTau;
          if (d < -lp::kPi) d += lp::kTau;
          return std::exp(-d * d * 1.6f) * (.25f + .75f * beat);
        };
        auto WP = [&](float a, float r) {
          return P(std::cos(a) * r, .09f, std::sin(a) * r);
        };
        b.quadAlpha(WP(a0, R * .90f - .14f), WP(a1, R * .90f - .14f),
                    WP(a1, R * .90f + .14f), WP(a0, R * .90f + .14f),
                    goldMat(),
                    {glow * waveAlpha(a0), glow * waveAlpha(a1),
                     glow * waveAlpha(a1), glow * waveAlpha(a0)},
                    true, true);
      }
    }
    // Sky: big gradient dome shell + meridian arcs, dense stars,
    // nebula veils, companion moon/planet and shooting stars. Ultra
    // gets the full sky; lower tiers scale every count down.
    const float Rd = std::min(R * 1.30f, 72.f);  // Beta6: was 38
    const int domeBands = lp::segmentsFor(tier, 1, 1, 2, 2);  // Beta22
    for (int band = 0; band < domeBands; ++band) {
      const float e0 = .06f + float(band) * .30f;
      const float e1 = e0 + .30f;
      const float r0 = std::cos(e0) * Rd, r1 = std::cos(e1) * Rd;
      const float y0 = std::sin(e0) * Rd * .72f;
      const float y1 = std::sin(e1) * Rd * .72f;
      const Color col = lp::blendColor(C(3), C(band % 2 ? 2 : 0), .45f);
      const int bandSeg = band == 0 ? std::max(8, segD * 2 / 3) : segHalf;
      for (int i = 0; i < bandSeg; ++i) {
        const float a0 = lp::kTau * float(i) / float(bandSeg);
        const float a1 = lp::kTau * float(i + 1) / float(bandSeg);
        b.quadAlpha(P(std::cos(a0) * r0, y0, std::sin(a0) * r0),
                    P(std::cos(a1) * r0, y0, std::sin(a1) * r0),
                    P(std::cos(a1) * r1, y1, std::sin(a1) * r1),
                    P(std::cos(a0) * r1, y1, std::sin(a0) * r1), col,
                    {glow * .13f, glow * .13f, glow * .02f, glow * .02f},
                    true, true);
      }
    }
    const int meridians = lp::segmentsFor(tier, 0, 2, 3, 4);  // Beta22
    for (int m = 0; m < meridians; ++m) {
      const float a = lp::kTau * float(m) / float(meridians) + t * .01f;
      const int steps = 6;
      for (int st = 0; st < steps; ++st) {
        const float e0 = .08f + float(st) * .20f;
        const float e1 = e0 + .20f;
        lineFade(std::cos(a) * std::cos(e0) * Rd, std::sin(e0) * Rd * .72f,
                 std::sin(a) * std::cos(e0) * Rd,
                 std::cos(a) * std::cos(e1) * Rd, std::sin(e1) * Rd * .72f,
                 std::sin(a) * std::cos(e1) * Rd, .06f,
                 materialMat(m, .6f), .20f + .25f * beat, .05f);
      }
    }
    const float skyScale = std::clamp(Rd / 35.f, 1.f, 1.9f);
    const int domeStars = lp::segmentsFor(tier, 6, 12, 20, 36);  // Beta22
    for (int i = 0; i < domeStars; ++i) {
      const float h1 = hash(uint32_t(3100 + i * 3));
      const float h2 = hash(uint32_t(3101 + i * 3));
      const float a = h1 * lp::kTau + t * .008f;
      const float el = .12f + h2 * 1.20f;
      const float sx = std::cos(a) * std::cos(el) * Rd;
      const float sy = 1.f + std::sin(el) * Rd * .72f;
      const float sz = std::sin(a) * std::cos(el) * Rd;
      const float tw = .30f + .65f * std::abs(std::sin(t * 1.7f + h1 * 24.f));
      if (tier >= 2 && i % 9 == 0)
        starCross(sx, sy, sz, .42f * skyScale, i % 18 ? C(1) : goldMat(.9f), tw);
      else
        mote(sx, sy, sz, (.09f + .09f * h2) * skyScale, i % 3 ? C(1) : goldMat(.9f), tw);
    }
    const int nebulae = lp::segmentsFor(tier, 0, 1, 1, 2);  // Beta22
    for (int i = 0; i < nebulae; ++i) {
      const float a = hash(uint32_t(3400 + i * 7)) * lp::kTau + .6f;
      const float el = .45f + hash(uint32_t(3401 + i * 7)) * .65f;
      nebula(std::cos(a) * std::cos(el) * Rd * .94f,
             2.f + std::sin(el) * Rd * .66f,
             std::sin(a) * std::cos(el) * Rd * .94f,
             Rd * (.42f + .10f * hash(uint32_t(3402 + i * 7))),
             Rd * .30f, -a + lp::kPi / 2, 3500 + i * 31);
    }
    if (tier >= 2) {  // companion moon/planet on the dome, ringed at Ultra
      const float a = 2.25f + float(index % 5) * .35f;
      const float el = .62f;
      const float mx = std::cos(a) * std::cos(el) * Rd * .90f;
      const float my = 2.f + std::sin(el) * Rd * .64f;
      const float mz = std::sin(a) * std::cos(el) * Rd * .90f;
      const float mr = (tier >= 3 ? 2.6f : 1.7f) * skyScale;
      const Color alt = C(2);
      b.sphereTerminator(at(mx, my, mz), {}, mr,
                         lp::segmentsFor(tier, 0, 0, 14, 18),
                         lp::segmentsFor(tier, 0, 0, 7, 9), C(1), C(3),
                         alpha, .55f + .45f * std::sin(t * .05f + float(index)),
                         tier >= 3 ? &alt : nullptr);
      b.disc(at(mx, my, mz), {}, mr * 1.55f, segHalf, C(0),
             glow * (.16f + .10f * beat), true, 0.f);
      if (tier >= 3)
        b.ring(at(mx, my, mz, 0, .42f, -.18f), {}, mr * 1.35f, mr * 1.95f,
               segHalf, goldMat(.7f), glow * (.45f + .25f * beat), true);
      layeredMote(mx, my + mr * 1.25f, mz, .16f, C(1), .8f);
    }
    const int shooting = lp::segmentsFor(tier, 0, 1, 2, 3);  // Beta22
    for (int i = 0; i < shooting; ++i) {
      const float cycle = std::fmod(t * .055f + hash(uint32_t(3700 + i * 13)),
                                    1.f);
      if (cycle > .20f) continue;  // brief streak, then dark sky
      const float u = cycle / .20f;
      const float a0 = hash(uint32_t(3701 + i * 13)) * lp::kTau;
      const float el = .55f + hash(uint32_t(3702 + i * 13)) * .6f;
      const float fade = std::sin(u * lp::kPi) *
                         (.45f + .55f * std::max(beat, chorus));
      for (int seg = 0; seg < 3; ++seg) {
        const float u0 = u - float(seg) * .045f;
        const float u1 = u - float(seg + 1) * .045f;
        if (u1 < 0.f) break;
        auto skyPt = [&](float uu) {
          const float a = a0 + uu * 1.15f;
          const float e = el - uu * .38f;
          return Vec{std::cos(a) * std::cos(e) * Rd * .96f,
                     2.f + std::sin(e) * Rd * .68f,
                     std::sin(a) * std::cos(e) * Rd * .96f};
        };
        const Vec p0 = skyPt(u0), p1 = skyPt(u1);
        lineFade(p1.x, p1.y, p1.z, p0.x, p0.y, p0.z, .09f, C(1),
                 fade * .12f, fade * (.95f - .28f * float(seg)));
      }
      const float a = a0 + u * 1.15f, e = el - u * .38f;
      layeredMote(std::cos(a) * std::cos(e) * Rd * .96f,
                  2.f + std::sin(e) * Rd * .68f,
                  std::sin(a) * std::cos(e) * Rd * .96f, .15f, C(1), fade);
    }
    // Overhead depth rings + fog-edge gradient band.
    const int overhead = lp::segmentsFor(tier, 1, 1, 2, 2);  // Beta22
    for (int i = 0; i < overhead; ++i)
      ringFlatS(0, (5.5f + 3.f * float(i)) * std::max(compactF, .55f), 0,
                R * (.55f + .25f * float(i)) - .08f,
                R * (.55f + .25f * float(i)) + .08f, C(i % 2 ? 2 : 0),
                .16f - .025f * float(i) + .08f * chorus,
                std::max(8, segD / 3));
    {
      const float Rf = R * 1.08f;
      const float fogH = 6.5f * std::max(compactF, .6f);
      const Color fog = lp::blendColor(C(3), C(0), .3f);
      const int fogSeg = std::max(8, segD / 2);  // Beta22
      for (int i = 0; i < fogSeg; ++i) {
        const float a0 = lp::kTau * float(i) / float(fogSeg);
        const float a1 = lp::kTau * float(i + 1) / float(fogSeg);
        b.quadAlpha(P(std::cos(a0) * Rf, 0, std::sin(a0) * Rf),
                    P(std::cos(a1) * Rf, 0, std::sin(a1) * Rf),
                    P(std::cos(a1) * Rf, fogH, std::sin(a1) * Rf),
                    P(std::cos(a0) * Rf, fogH, std::sin(a0) * Rf), fog,
                    {glow * .15f, glow * .15f, 0, 0}, true, true);
      }
    }
  }
  // Beta22 Luxury World Transform engine (shared engine + 30-row
  // descriptor table, NOT 30 bespoke renderers). Built FIRST inside
  // the domain share (renderScene caps it at 72% of that share) so
  // the transformed world dominates; the trimmed domain core
  // (footing/stones/composition/gate/perimeter) takes the remainder.
  // Three sublayers: Sky Transform ~30% (segmented 2-zone dome,
  // horizon silhouette profile, zenith motif), Mega Structure ~45%
  // (giant authored silhouette, 38-58 blocks across at nominal
  // domain radius, 25-45 degrees angular at chorus, compact-scaled
  // in cave/underwater with angular size preserved), Ground
  // Transform ~25% (segmented wash sectors + terrain ring, alpha
  // <= .34). worldU (song progress) drives mega scale/distance, sky
  // alpha and ground height; chorus swell + beat pulse ride on top;
  // the outro kind sinks/rises/dissolves/closes the world in the
  // last 15% -- no flashbang imitation. Large geometry is always
  // segmented and alpha stays under the scene alpha cap, so lyric
  // protection is unchanged; the mega sits behind/above the hero.
  // Domain off = world off (renderScene never calls this).
  int signatureQuads = 0;
  int signatureKind = -1;
  struct WorldFrame {
    float R = 0, f = 1;          // domain radius, world scale factor
    float dist = 0, megaS = 0;   // mega distance, half-width blocks
    float cx = 0, cy = 0, cz = 0;  // mega centre (domain frame)
    float dx = 0, dz = 1;        // mega bearing direction
    float tx = 1, tz = 0;        // tangent
    float outroU = 0, alphaMul = 1, swell = 1, pulse = 1;
    float polarBearing = 0;  // atan2(dz,dx), cached once
  };
  WorldFrame worldFrame(int index) {
    const WorldDescriptor& d = worldDescriptor(index);
    WorldFrame w;
    w.R = std::max(domainR, 5.f);
    // Compact cave/underwater: same angular size, chamber distances
    // (sky radius ~10.8, inside the Incursion compact envelope).
    // Soft-compressed so 250->300 percent still grows the world
    // (distance saturates separately, below). Beta10: f blends
    // with compact01 (stateless compact01 is 0/1, exact legacy).
    {
      const float normalF = std::clamp(
          std::pow(w.R / 27.f, .4f), .55f, 1.42f);
      w.f = normalF + (.145f - normalF) * compact01;
    }
    // Beta10 unified outro: settles from 86% for every OutroKind.
    w.outroU = outroUForProgress(progress01);
    // Alpha settle for ALL kinds (Dissolve settles deeper, below).
    // Verse-calm alpha is applied once at scene alpha (renderScene).
    w.alphaMul = 1.f - .38f * w.outroU;
    // Chorus swell is a world event now, not a hero pulse: the
    // whole mega/sky/atmosphere breathes up on the chorus moment.
    w.swell = 1.f + .10f * chorus + chorus01 * .07f + .04f * beat;
    w.pulse = std::min(1.15f, .55f + .45f * beat + .45f * chorus);
    float bearing = d.bearing;
    // 1.9.10: farther and much larger than Beta22 (54 / 18.2):
    // chorus angular size ~48-56 degrees, intro already ~32.
    // Distance saturates near the Incursion sky radius (fog-safe)
    // while mega scale keeps growing with f, so untouched Ultra
    // (250%) gets a larger angular world, not a fog-eaten one.
    float dist = std::min(63.f * w.f,
                          63.f * w.f + (69.f - 63.f * w.f) *
                              (1.f - compact01)) *
                 (1.09f - .09f * worldU);
    // Quiet verse: mega scale 0.94x in verse, opening to 1x chorus.
    float megaS = 25.5f * d.scale * w.f * (.58f + .42f * worldU) *
                  w.swell * verseScale01(chorus01);
    float cy = megaS * .74f;
    switch (d.outro) {
      case OutroKind::Sink: cy -= w.outroU * megaS * .38f; break;
      case OutroKind::Rise: cy += w.outroU * megaS * .42f; break;
      case OutroKind::Dissolve:
        w.alphaMul = 1.f - .55f * w.outroU; break;
      case OutroKind::Close:
        dist *= 1.f - .12f * w.outroU;
        bearing *= 1.f - .8f * w.outroU;
        megaS *= 1.f + .08f * w.outroU;
        break;
    }
    w.dist = dist;
    w.megaS = megaS;
    w.dx = std::sin(bearing);
    w.dz = std::cos(bearing);
    w.polarBearing = polarBearing(w.dx, w.dz);
    w.tx = w.dz;
    w.tz = -w.dx;
    w.cx = w.dx * dist;
    w.cz = w.dz * dist;
    w.cy = cy;
    megaAngularDeg =
        2.f * std::atan(megaS / std::max(1.f, dist)) * 57.29578f;
    worldDist = dist;
    worldRadius = dist * 1.18f;  // skyTransform dome radius
    worldF = w.f;
    return w;
  }
  // Sky Transform: 2-zone segmented dome (azimuth segments
  // 16/24/32/44, alpha .30-.40 zoned toward the mega bearing),
  // horizon silhouette from the descriptor profile, zenith motif,
  // then profile-driven sky detail (stars/nebula/aurora/rays) to
  // the sublayer target.
  void skyTransform(int index, const WorldFrame& w, int target) {
    const WorldDescriptor& d = worldDescriptor(index);
    const int before = int(b.quads.size());
    const int az = lp::segmentsFor(tier, 16, 24, 32, 44);
    const float Rd = w.dist * 1.18f;
    const int skyBudget = b.budget;  // sublayer cap from caller
    const float skyA = (.23f + .08f * worldU + .04f * chorus) *
        w.alphaMul;  // tidy: sky never fights lyrics/HUD
    // Exact trig cache: segment azimuths repeat across both zones.
    float cosA[45], sinA[45];
    for (int i = 0; i <= az; ++i) {
      const float a = lp::kTau * float(i) / float(az);
      cosA[i] = std::cos(a);
      sinA[i] = std::sin(a);
    }
    for (int zone = 0; zone < 2; ++zone) {
      const float e0 = zone ? .40f : .03f;
      const float e1 = zone ? .88f : .40f;
      const float r0 = std::cos(e0) * Rd, r1 = std::cos(e1) * Rd;
      const float y0 = std::sin(e0) * Rd * .80f;
      const float y1 = std::sin(e1) * Rd * .80f;
      for (int i = 0; i < az; ++i) {
        const float a0 = lp::kTau * float(i) / float(az);
        const float a1 = lp::kTau * float(i + 1) / float(az);
        const float am = (a0 + a1) * .5f;
        // Zoned alpha/colour: brightest toward the mega bearing.
        const float zoneF = .72f + .45f * std::max(
            0.f, std::cos(am - w.polarBearing));
        const Color col = lp::blendColor(
            C(3), C(zone ? 2 : 0), .38f + .30f * zoneF);
        const float aBot = skyA * zoneF * (zone ? .82f : 1.f);
        const float aTop = skyA * zoneF * (zone ? .45f : .78f);
        b.quadAlpha(P(cosA[i] * r0, y0, sinA[i] * r0),
                    P(cosA[i + 1] * r0, y0, sinA[i + 1] * r0),
                    P(cosA[i + 1] * r1, y1, sinA[i + 1] * r1),
                    P(cosA[i] * r1, y1, sinA[i] * r1), col,
                    {glow * aBot, glow * aBot, glow * aTop,
                     glow * aTop},
                    true, true);
      }
    }
    // Zenith motif above the mega bearing (capped share).
    b.budget = std::min(skyBudget, int(b.quads.size()) +
                        std::max(8, target * 18 / 100));
    {
      const float zx = w.dx * w.dist * .35f;
      const float zz = w.dz * w.dist * .35f;
      const float zy = Rd * .72f;
      const float zr = w.megaS * .42f * (.7f + .3f * worldU);
      switch (d.zenith) {
        case 1:
          b.disc(at(zx, zy, zz, d.bearing), {}, zr,
                 lp::segmentsFor(tier, 8, 12, 18, 24), C(1),
                 glow * .55f * w.alphaMul, true, .25f);
          b.ring(at(zx, zy, zz, d.bearing, lp::kPi / 2), {},
                 zr * 1.12f, zr * 1.28f,
                 lp::segmentsFor(tier, 8, 12, 18, 24),
                 materialMat(d.accent, .85f),
                 glow * .5f * w.pulse, true);
          break;
        case 2:
          starCross(zx, zy, zz, zr, C(1), .85f * w.pulse);
          b.ring(at(zx, zy, zz, d.bearing, lp::kPi / 2), {},
                 zr * .8f, zr * .92f, lp::segmentsFor(tier, 8, 12, 18, 24),
                 C(0),
                 glow * .45f * w.pulse, true);
          break;
        case 3:  // crown of cones
          for (int i = 0; i < 7; ++i) {
            const float a = lp::kTau * float(i) / 7.f + t * .1f;
            coneS(zx + std::cos(a) * zr * .8f, zy, zz + std::sin(a) * zr * .8f,
                  zr * .22f, zr * .9f, materialMat(d.accent, .9f),
                  .92f * w.alphaMul, 6, 0, true);
          }
          ringFlatS(zx, zy - zr * .4f, zz, zr * .85f, zr, goldMat(.85f),
                    .55f * w.pulse,
                    lp::segmentsFor(tier, 8, 12, 18, 24));
          break;
        default:
          b.ring(at(zx, zy, zz, d.bearing, lp::kPi / 2, t * .08f), {},
                 zr * .82f, zr, lp::segmentsFor(tier, 8, 12, 18, 24), C(0),
                 glow * .55f * w.pulse, true);
          b.ring(at(zx, zy, zz, d.bearing, lp::kPi / 2, -t * .06f), {},
                 zr * .55f, zr * .64f,
                 lp::segmentsFor(tier, 8, 12, 18, 24),
                 materialMat(d.accent, .85f),
                 glow * .45f * w.pulse, true);
          break;
      }
    }
    // Horizon silhouette profile (detail reserve kept):
    b.budget = std::min(skyBudget, before + target * 88 / 100);
    // Horizon silhouette profile: a ring of profile-shaped forms at
    // the world edge; height curve + primitive follow the profile.
    const int profN = az / 2;
    for (int i = 0; i < profN; ++i) {
      const float a = lp::kTau * float(i) / float(profN) +
                      d.rotation * t * .15f;
      const float x = std::cos(a) * w.dist * .94f;
      const float z = std::sin(a) * w.dist * .94f;
      const float h1 = hash(uint32_t(7100 + i * 13 + index * 7));
      float hgt = w.megaS * (.34f + .42f * h1) *
                  (.65f + .35f * worldU);
      const Color sil = lp::blendColor(C(3), C(i & 1 ? 0 : 2), .42f);
      const float yaw = -a + lp::kPi / 2;
      // Perimeter-wave setting, repurposed: a light wave travelling
      // the horizon silhouette (there is no perimeter ring any more).
      float waveF = 1.f;
      if (global.perimeterWave) {
        float dd = std::fmod(a - t * 1.15f, lp::kTau);
        if (dd > lp::kPi) dd -= lp::kTau;
        if (dd < -lp::kPi) dd += lp::kTau;
        waveF = .78f + .45f * std::exp(-dd * dd * 2.2f) *
                           (.35f + .65f * beat);
      }
      const float ham = std::min(1.f, w.alphaMul * waveF);
      switch (d.profile) {
        case ProfileKind::Waves: case ProfileKind::Wall:
        case ProfileKind::Dunes: case ProfileKind::Tide:
          coneS(x, hgt * .5f, z, w.megaS * .30f, hgt, sil,
                .88f * ham, 7,
                .18f * std::sin(t * 1.2f + float(i)), true);
          break;
        case ProfileKind::Skyline: case ProfileKind::Fog:
        case ProfileKind::Rooms: case ProfileKind::Ruins:
          box(x, hgt * .5f, z, w.megaS * .30f, hgt, w.megaS * .30f,
              sil, .92f * ham, yaw);
          mote(x, hgt + w.megaS * .05f, z, w.megaS * .035f, C(1),
               .7f * w.pulse);
          break;
        case ProfileKind::Arches: case ProfileKind::Curtain:
          panel(x, hgt * .5f, z, w.megaS * .42f, hgt, sil,
                .80f * ham, yaw, true);
          ringFlatS(x, hgt, z, w.megaS * .16f, w.megaS * .21f,
                    materialMat(d.accent, .8f), .5f * w.pulse, 8);
          break;
        case ProfileKind::Grove: case ProfileKind::Field:
        case ProfileKind::Reef:
          cylS(x, hgt * .3f, z, w.megaS * .045f, hgt * .6f, C(3),
               .95f * ham, 6);
          b.sphere(at(x, hgt * .85f, z), {}, w.megaS * .24f,
                   std::max(6, segS / 2), 4, i & 1 ? C(0) : C(1),
                   alpha * .90f * ham, true);
          break;
        case ProfileKind::Aurora: case ProfileKind::Web:
        case ProfileKind::Stars:
          gradPanel(x, hgt * .7f, z, w.megaS * .55f, hgt * 1.5f,
                    C(i % 3), .34f * ham, 0.f, yaw);
          starCross(x, hgt * 1.25f, z, w.megaS * .09f, C(1),
                    .65f * w.pulse);
          break;
        default:  // spires / shards / rays / embers / lava / rain...
          coneS(x, hgt * .5f, z, w.megaS * .16f, hgt, sil,
                .92f * ham, 6,
                .10f * std::sin(t + float(i)), true);
          layeredMote(x, hgt + w.megaS * .06f, z, w.megaS * .045f,
                      materialMat(d.accent, .9f), .8f * w.pulse);
          break;
      }
    }
    b.budget = skyBudget;
    // Sky detail to target: dome stars / nebula veils / aurora
    // bands, zoned by azimuth sector toward the mega bearing.
    int attempts = 0;
    for (int i = 0; int(b.quads.size()) - before < target &&
                    attempts < target * 4 + 40;
         ++i, ++attempts) {
      fillUnit(int(b.quads.size()) - before, target);
      const float h1 = hash(uint32_t(7300 + i * 7 + index));
      const float h2 = hash(uint32_t(7301 + i * 7 + index));
      const float h3 = hash(uint32_t(7302 + i * 7 + index));
      const float a = float(i) * 2.39996f + d.bearing + t * .01f;
      const float el = .18f + h2 * 1.05f;
      const float x = std::cos(a) * std::cos(el) * Rd * .96f;
      const float y = 1.f + std::sin(el) * Rd * .78f;
      const float z = std::sin(a) * std::cos(el) * Rd * .96f;
      const float tw = (.30f + .65f * std::abs(
          std::sin(t * 1.7f + h1 * 24.f))) * w.alphaMul;
      const Color col = (i % 4 == 0) ? materialMat(d.accent, .85f)
                                     : C(i % 3);
      if (i % 9 == 0)
        nebula(x, y, z, Rd * .30f, Rd * .20f, -a + lp::kPi / 2,
               7400 + i * 31 + index);
      else if (i % 5 == 0)
        starCross(x, y, z, w.megaS * .07f * (0.7f + h3), col, tw);
      else if (i % 7 == 0)
        gradPanel(x, y, z, w.megaS * .8f, w.megaS * .5f, col,
                  .20f * w.alphaMul, 0.f, -a + lp::kPi / 2);
      else
        mote(x, y, z, w.megaS * .022f * (0.6f + h3), col, tw);
    }
    unitAlpha = 1.f;
    skyTransformQuads = int(b.quads.size()) - before;
  }
  // Ground Transform: segmented wash sectors (alpha <= .34, zoned
  // pattern per profile), terrain ring, radial guides; wash height
  // and terrain scale follow worldU, outro sink/rise applies.
  void groundTransform(int index, const WorldFrame& w, int target) {
    const WorldDescriptor& d = worldDescriptor(index);
    const int before = int(b.quads.size());
    const int az = lp::segmentsFor(tier, 16, 24, 32, 44);
    const float groundR = w.dist * .98f;
    const float washY = .03f + .12f * worldU * w.f +
        (d.outro == OutroKind::Rise ? w.outroU * .8f * w.f : 0.f);
    const int ringsN = 3;
    float cosA[45], sinA[45];  // exact trig cache across rings
    for (int i = 0; i <= az; ++i) {
      const float a = lp::kTau * float(i) / float(az);
      cosA[i] = std::cos(a);
      sinA[i] = std::sin(a);
    }
    for (int ring = 0; ring < ringsN; ++ring) {
      const float r0 = groundR * (.20f + .27f * float(ring));
      const float r1 = groundR * (.20f + .27f * float(ring + 1));
      for (int i = 0; i < az; ++i) {
        const float a0 = lp::kTau * float(i) / float(az);
        const float a1 = lp::kTau * float(i + 1) / float(az);
        const float am = (a0 + a1) * .5f;
        float pat = .65f + .35f * std::sin(am * 3.f + float(ring));
        if (d.profile == ProfileKind::Checker)
          pat = ((i + ring) & 1) ? 1.f : .25f;
        else if (d.profile == ProfileKind::Rays)
          pat = .35f + .65f * std::abs(std::sin(am * 6.f + t * .2f));
        else if (d.profile == ProfileKind::River)
          pat = .30f + .70f * std::exp(
              -std::pow(std::sin(am - w.polarBearing), 2.f) * 3.f);
        else if (d.profile == ProfileKind::Lava)
          pat = .40f + .60f * std::abs(std::sin(am * 5.f - t * .8f));
        const Color col = lp::blendColor(
            C(3), (i + ring) % 3 == 0 ? materialMat(d.accent, .7f)
                                      : C((i + ring) % 3),
            .45f);
        // Floor-reflection setting, repurposed as ground-wash sheen
        // strength (no floor disc exists to reflect on). Beta10:
        // inner rings sit in the HUD/hotbar band (dim .50/.75/1 by
        // ring) and compact worlds near-fade the wash by radius.
        const float hudRing = ring == 0 ? .50f : ring == 1 ? .75f
                                                            : 1.f;
        const float aW = std::min(
            .26f, (.12f + .14f * worldU) * pat) * w.alphaMul *
            (global.floorReflection ? 1.f : .68f) * hudRing *
            compactNearFade01((r0 + r1) * .5f, compact01);
        b.quadAlpha(
            P(cosA[i] * r0, washY, sinA[i] * r0),
            P(cosA[i + 1] * r0, washY, sinA[i + 1] * r0),
            P(cosA[i + 1] * r1, washY + .05f * w.f, sinA[i + 1] * r1),
            P(cosA[i] * r1, washY + .05f * w.f, sinA[i] * r1),
            col, {glow * aW, glow * aW, glow * aW * .7f,
                  glow * aW * .7f},
            true, true);
      }
    }
    // Terrain ring: low profile forms around the wash edge.
    const int terrN = az / 2;
    for (int i = 0; i < terrN; ++i) {
      const float a = lp::kTau * float(i) / float(terrN) + .13f;
      const float x = std::cos(a) * groundR * .88f;
      const float z = std::sin(a) * groundR * .88f;
      const float h1 = hash(uint32_t(7600 + i * 11 + index));
      const float hgt = w.megaS * (.10f + .16f * h1) *
                        (.6f + .4f * worldU);
      const Color col = lp::blendColor(C(3), C(i % 3), .5f);
      if (d.profile == ProfileKind::Skyline ||
          d.profile == ProfileKind::Rooms ||
          d.profile == ProfileKind::Fog)
        box(x, hgt * .5f, z, w.megaS * .16f, hgt, w.megaS * .16f, col,
            .9f * w.alphaMul *
                compactNearFade01(groundR * .88f, compact01), -a);
      else if (d.profile == ProfileKind::Grove ||
               d.profile == ProfileKind::Field ||
               d.profile == ProfileKind::Reef)
        b.sphere(at(x, hgt * .8f, z), {}, w.megaS * .13f,
                 std::max(6, segS / 2), 4, i & 1 ? C(0) : C(1),
                 alpha * .9f * w.alphaMul *
                     compactNearFade01(groundR * .88f, compact01),
                 true);
      else
        coneS(x, hgt * .5f, z, w.megaS * .17f, hgt, col,
              .9f * w.alphaMul *
                  compactNearFade01(groundR * .88f, compact01),
              6, 0, true);
    }
    // Footstep ripples ride the ground wash (expanding rings where
    // the player actually stepped; no inner floor disc under them).
    if (global.footsteps && ripples) {
      for (int i = 0; i < rippleCount; ++i) {
        const Vec dd = ripples[i].pos - domainRoot.pos;
        const float lx = lp::dot(dd, domainRoot.right);
        const float lz = lp::dot(dd, domainRoot.forward);
        const float r = .5f + ripples[i].age * 2.6f;
        ringFlatS(lx, washY + .05f, lz, r - .04f, r + .04f, C(1),
                  (1.f - ripples[i].age / 1.6f) * .30f *
                      hudNearDim01(std::hypot(lx, lz), groundR),
                  lp::segmentsFor(tier, 8, 12, 16, 20));
      }
    }
    // Ground detail to target: wash motes, guide lines, terrain
    // ornaments in azimuth zones (descriptor accent every 4th).
    int attempts = 0;
    for (int i = 0; int(b.quads.size()) - before < target &&
                    attempts < target * 4 + 40;
         ++i, ++attempts) {
      const float h1 = hash(uint32_t(7800 + i * 7 + index));
      const float h2 = hash(uint32_t(7801 + i * 7 + index));
      const float h3 = hash(uint32_t(7802 + i * 7 + index));
      const float a = float(i) * 2.39996f + d.bearing;
      const float r = groundR * (.18f + .78f * std::sqrt(h2));
      const float x = std::cos(a) * r, z = std::sin(a) * r;
      const Color col = (i % 4 == 0) ? materialMat(d.accent, .85f)
                                     : C(i % 3);
      fillUnit(int(b.quads.size()) - before, target);
      const float tw = (.35f + .6f * std::abs(
          std::sin(t * 2.f + h1 * 19.f))) * w.alphaMul *
          hudNearDim01(r, groundR) * compactNearFade01(r, compact01);
      switch (i % 5) {
        case 0:
          ringFlatS(x, washY + .04f, z, w.megaS * .05f,
                    w.megaS * .075f, col, .45f * tw,
                    lp::segmentsFor(tier, 6, 8, 10, 12));
          break;
        case 1:
          lineFade(x, washY + .05f, z, x * .82f, washY + .05f,
                   z * .82f, .07f * w.f + .02f, col, .5f * tw, .05f);
          break;
        case 2:
          coneS(x, w.megaS * .06f, z, w.megaS * .05f,
                w.megaS * .14f * (0.7f + h3), col,
                .9f * w.alphaMul * hudNearDim01(r, groundR) *
                    compactNearFade01(r, compact01),
                6, .15f * std::sin(t + float(i)), true);
          break;
        case 3:
          layeredMote(x, w.megaS * (.08f + .12f * h3), z,
                      w.megaS * .035f, col, tw);
          break;
        default:
          mote(x, washY + w.megaS * .05f * h3, z,
               w.megaS * .028f * (0.6f + h3), col, tw);
          break;
      }
    }
    unitAlpha = 1.f;
    groundQuads = int(b.quads.size()) - before;
  }
  // Mega Structure: per-scene authored giant silhouette (elevating
  // the Beta10 signature geometry to mega scale) + descriptor
  // detail ornaments along the silhouette to the sublayer target.
  void megaStructure(int index, const WorldFrame& w, int target) {
    const WorldDescriptor& d = worldDescriptor(index);
    const int before = int(b.quads.size());
    const float s = w.megaS / 10.f;  // authored unit (~2 at chorus)
    const float am = w.alphaMul;
    const int n = lp::segmentsFor(tier, 6, 8, 10, 13) +
                  (d.count - 10) / 2;
    // Mega-local (lx right, ly up from centre, lz toward viewer
    // negative) -> domain frame position.
    auto M = [&](float lx, float ly, float lz) {
      return std::array<float, 3>{
          w.cx + w.tx * lx * s + w.dx * lz * s,
          w.cy + ly * s,
          w.cz + w.tz * lx * s + w.dz * lz * s};
    };
    auto ringAt = [&](float lx, float ly, float lz, float inner,
                      float outer, Color c, float a, float roll = 0,
                      float arc = lp::kTau, float arcStart = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      b.ring(at(x, y, z, d.bearing, lp::kPi / 2, roll), {}, inner * s,
             outer * s, seg, c, glow * a * am, true, arc, arcStart);
    };
    auto discAt = [&](float lx, float ly, float lz, float r, Color c,
                      float a, float rim = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      b.disc(at(x, y, z, d.bearing), {}, r * s, seg, c,
             glow * a * am, true, rim);
    };
    auto sph = [&](float lx, float ly, float lz, float r, Color c,
                   float a = .95f) {
      auto [x, y, z] = M(lx, ly, lz);
      b.sphere(at(x, y, z), {}, r * s, std::max(10, seg * 3 / 4),
               std::max(4, rings - 2), c, alpha * a * am, true);
    };
    auto sphS = [&](float lx, float ly, float lz, float r, Color c,
                    float a = .95f) {
      auto [x, y, z] = M(lx, ly, lz);
      b.sphere(at(x, y, z), {}, r * s, std::max(8, segS * 3 / 4),
               std::max(3, rings - 3), c, alpha * a * am, true);
    };
    auto bx = [&](float lx, float ly, float lz, float sx, float sy,
                  float sz, Color c, float a = .95f, float yaw = 0,
                  float roll = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      box(x, y, z, sx * s, sy * s, sz * s, c, a * am,
          d.bearing + yaw, 0, roll, true);
    };
    auto coneAt = [&](float lx, float ly, float lz, float r, float h,
                      Color c, float a = .95f, float roll = 0,
                      int sg = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      coneS(x, y, z, r * s, h * s, c, a * am, sg ? sg : segS, roll,
            true);
    };
    auto cylAt = [&](float lx, float ly, float lz, float r, float h,
                     Color c, float a = .95f, int sg = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      cylS(x, y, z, r * s, h * s, c, a * am, sg ? sg : segS);
    };
    auto panelAt = [&](float lx, float ly, float lz, float pw,
                       float ph, Color c, float a, float yaw = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      panel(x, y, z, pw * s, ph * s, c, a * am, d.bearing + yaw, true);
    };
    auto gradAt = [&](float lx, float ly, float lz, float pw, float ph,
                      Color c, float aTop, float aBot, float yaw = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      gradPanel(x, y, z, pw * s, ph * s, c, aTop * am, aBot * am,
                d.bearing + yaw);
    };
    auto moteAt = [&](float lx, float ly, float lz, float sz, Color c,
                      float a) {
      auto [x, y, z] = M(lx, ly, lz);
      mote(x, y, z, sz * s, c, a * am);
    };
    auto lineAt = [&](float x1, float y1, float z1, float x2, float y2,
                      float z2, float wd, Color c, float a) {
      auto p1 = M(x1, y1, z1), p2 = M(x2, y2, z2);
      line(p1[0], p1[1], p1[2], p2[0], p2[1], p2[2], wd * s, c,
           a * am);
    };
    const float groundLy = -w.cy / s;  // mega-local floor level
    // Beta2 core cap: the authored silhouette may use at most 84%
    // of the mega share, so the ornament fill below (and the
    // separate detail sublayer after it) is guaranteed budget at
    // every tier instead of being starved by a heavy core. Repeat
    // loops are the part that truncates; the silhouette head and
    // its material read stay.
    const int megaBudget = b.budget;
    b.budget = std::min(megaBudget, before + target * 84 / 100);
    switch (d.mega) {
      case MegaKind::GiantMoon: {
        sph(0, 1.5f, 0, 4.6f, C(1), .98f);
        discAt(0, 1.5f, -1.2f, 6.2f, C(0), .30f);
        ringAt(0, 1.5f, 0, 5.1f, 5.7f, C(0), .55f * w.pulse, t * .05f);
        ringAt(0, 1.5f, 0, 6.4f, 6.8f, C(2), .35f, -t * .03f);
        for (int i = 0; i < n; ++i) {  // tide wash rings below
          const float a = lp::kTau * float(i) / float(n) + .4f;
          auto [x, y, z] = M(std::cos(a) * 8.f, groundLy + .3f,
                             std::sin(a) * 4.f - 6.f);
          ringFlatS(x, y, z, 1.1f * s, 1.6f * s, C(i & 1 ? 0 : 2),
                    .4f * w.pulse, 12);
        }
        break;
      }
      case MegaKind::MotherSakura: {
        auto [tx0, ty0, tz0] = M(0, groundLy, 0);
        latheAt(tx0, ty0, tz0,
                {{1.6f*s,0},{1.0f*s,5.f*s},{1.5f*s,9.f*s},{.7f*s,12.f*s}},
                segS, C(3), .97f * am, false, d.bearing);
        sph(0, groundLy + 15.f, 0, 5.6f, C(0), .94f);
        sphS(-4.6f, groundLy + 12.5f, 0, 3.6f, C(1), .92f);
        sphS(4.6f, groundLy + 13.f, 0, 3.8f, C(0), .92f);
        sphS(0, groundLy + 18.5f, 0, 3.4f, C(1), .90f);
        for (int i = 0; i < n; ++i) {  // grove arc
          const float lx = -11.f + 22.f * float(i) / float(n - 1);
          const float h = 6.f + hash(uint32_t(i * 3)) * 3.f;
          cylAt(lx, groundLy + h * .3f, -3.f, .4f, h * .6f, C(3));
          sphS(lx, groundLy + h, -3.f, 2.2f, i & 1 ? C(0) : C(1),
               .92f);
        }
        break;
      }
      case MegaKind::CathedralAisle: {
        for (int i = 0; i < n; ++i) {  // aisle arches receding
          const float lz = -2.f - float(i) * 2.6f;
          const float sc = 1.f - float(i) * .045f;
          for (int sd = -1; sd <= 1; sd += 2) {
            auto [x, y, z] = M(float(sd) * 4.6f * sc, groundLy, lz);
            column(x, y, z, 11.f * s * sc, .62f * s, C(1));
          }
          ringAt(0, groundLy + 11.f * sc, lz, 4.3f * sc, 5.0f * sc,
                 goldMat(.85f), .6f * w.pulse, 0, lp::kPi, 0);
        }
        bx(0, groundLy + 8.f, -n * 2.6f - 3.f, 6.f, 16.f, 5.f, C(1));
        coneAt(0, groundLy + 19.f, -n * 2.6f - 3.f, 4.4f, 7.f, C(2),
               .95f, .10f * std::sin(t * 1.8f));
        sphS(0, groundLy + 13.5f, -n * 2.6f - .2f, 1.7f,
             goldMat(.9f), .97f);  // bell
        break;
      }
      case MegaKind::BlackHole: {
        sph(0, 2.f, 0, 3.6f, C(3), 1.f);
        ringAt(0, 2.f, 0, 3.9f, 4.6f, C(1), .95f, t * .3f);
        for (int band = 0; band < 4; ++band) {
          auto [x, y, z] = M(0, 2.f + float(band) * .5f, 0);
          b.ring(at(x, y, z, d.bearing, .38f, t * .12f), {},
                 (4.8f + 1.9f * float(band)) * s,
                 (6.4f + 1.9f * float(band)) * s, seg, C(band % 3),
                 glow * (.8f - .16f * float(band)) * w.pulse * am,
                 true);
        }
        for (int i = 0; i < n * 2; ++i) {  // infall spiral
          const float u = std::fmod(float(i) / float(n * 2) +
                                    t * .06f, 1.f);
          const float a = u * lp::kTau * 2.2f;
          const float r = 11.f - 6.5f * u;
          moteAt(std::cos(a) * r, 2.f + std::sin(a * .7f) * 1.6f,
                 std::sin(a) * r * .4f, .3f, C(i % 3),
                 .35f + .6f * u);
        }
        break;
      }
      case MegaKind::WaveWalls: {
        for (int i = 0; i < n; ++i) {
          const float a = lp::kTau * float(i) / float(n) + t * .03f;
          const float x = std::cos(a) * w.dist * .80f;
          const float z = std::sin(a) * w.dist * .80f;
          const float h = w.megaS * (.55f + .35f * std::sin(
              t * 1.6f + float(i) * 1.3f) + .25f * bass) *
              (.6f + .4f * worldU);
          coneS(x, h * .5f, z, w.megaS * .34f, h, C(0), .90f * am, 9,
                .25f * std::sin(t + float(i)), true);
          sphereS(x, h + w.megaS * .06f, z, w.megaS * .13f, C(1),
                  .92f * am, true);
        }
        ringAt(0, 4.f, -4.f, 7.5f, 8.2f, C(1), .4f * w.pulse, t * .1f);
        break;
      }
      case MegaKind::WaterWall: {
        const float wallH = (7.f + 11.f * worldU + 2.f * chorus) ;
        for (int i = 0; i < n; ++i) {
          const float a = lp::kTau * float(i) / float(n);
          const float x = std::cos(a) * w.dist * .82f;
          const float z = std::sin(a) * w.dist * .82f;
          gradPanel(x, wallH * s * .5f, z, w.dist * .52f,
                    wallH * s, C(i & 1 ? 0 : 2), .55f * w.pulse * am,
                    .08f * am, -a + lp::kPi / 2);
          sphereS(x, wallH * s + .6f * s +
                      bob(2.f, .5f, float(i)) * s, z, 1.1f * s, C(1),
                  .88f * am, true);
        }
        ringAt(0, wallH * .55f, -3.f, 8.f, 8.7f, C(1),
               .45f * w.pulse, t * .07f);
        break;
      }
      case MegaKind::MoonPhaseArc: {
        for (int i = 0; i < 7; ++i) {
          const float a = -1.15f + float(i) * .385f;
          const float lx = std::sin(a) * 11.f;
          const float ly = 2.f + std::cos(a) * 5.5f;
          const float r = 1.5f + 1.6f * std::sin(float(i) / 6.f *
                                                 lp::kPi);
          if (i == 3) sph(lx, ly, 0, r, C(1), .97f);
          else discAt(lx, ly, 0, r, C(0), .92f, .3f);
          ringAt(lx, ly, 0, r * 1.12f, r * 1.28f, C(2),
                 .45f * w.pulse, t * .1f + float(i));
        }
        for (int i = 0; i < 3; ++i) {
          auto [x, y, z] = M(0, -2.f + float(i) * 1.4f, -2.f);
          b.ring(at(x, y, z, d.bearing, .3f - .22f * float(i),
                    t * (.08f + .03f * float(i))), {},
                 (8.5f - 1.8f * float(i)) * s,
                 (9.2f - 1.8f * float(i)) * s, seg,
                 i & 1 ? goldMat(.8f) : C(2),
                 glow * .5f * w.pulse * am, true);
        }
        break;
      }
      case MegaKind::RingedPlanet: {
        sph(0, 2.5f, 0, 5.2f, C(0), .97f);
        sphS(-3.4f, 4.6f, -2.f, 1.6f, C(2), .95f);
        for (int i = 0; i < 3; ++i) {
          auto [x, y, z] = M(0, 2.5f, 0);
          b.ring(at(x, y, z, d.bearing, .35f, t * .05f), {},
                 (6.4f + 1.7f * float(i)) * s,
                 (7.8f + 1.7f * float(i)) * s, seg, C(i % 3),
                 glow * (.65f - .13f * float(i)) * w.pulse * am, true);
        }
        for (int i = 0; i < n * 2; ++i) {  // asteroid belt
          const float a = float(i) * .61f + t * .07f;
          const float r = 10.f + 3.f * hash(uint32_t(i * 5));
          coneAt(std::cos(a) * r, -1.f + 5.f * hash(uint32_t(i * 5 + 1)),
                 std::sin(a) * r * .35f, .8f, 1.8f, C(3), .92f,
                 t * .4f + float(i), 6);
        }
        break;
      }
      case MegaKind::Proscenium: {
        for (int sd = -1; sd <= 1; sd += 2) {
          auto [x, y, z] = M(float(sd) * 9.5f, groundLy, 0);
          column(x, y, z, 16.f * s, 1.0f * s, goldMat(.85f));
          for (int segI = 0; segI < 2; ++segI) {  // segmented curtain
            gradAt(float(sd) * 7.8f, groundLy + 4.f + float(segI) * 8.f,
                   .6f, 4.6f, 8.1f, C(0), .88f, .22f,
                   float(sd) * .16f);
            gradAt(float(sd) * 5.6f, groundLy + 4.f + float(segI) * 7.5f,
                   .2f, 3.2f, 7.6f, C(2), .70f, .15f,
                   float(sd) * .30f);
          }
        }
        for (int segI = -1; segI <= 1; ++segI)  // segmented beam
          bx(float(segI) * 7.f, groundLy + 16.8f, 0, 7.1f, 2.4f, 1.8f,
             goldMat(.88f));
        for (int i = 0; i < n; ++i) {  // curtain swags
          const float lx = -9.f + 18.f * float(i) / float(n - 1);
          sphS(lx, groundLy + 15.f -
                   1.8f * std::sin(float(i) / float(n - 1) * lp::kPi),
               .8f, 1.25f, C(0), .94f);
        }
        ringAt(0, groundLy + 12.5f, -5.f, 3.4f, 4.1f, goldMat(.92f),
               .85f * w.pulse, t * .15f);  // chandelier
        sphS(0, groundLy + 12.5f, -5.f, 1.5f, C(1), .97f);
        break;
      }
      case MegaKind::WireframeCity: {
        const int drawn = std::max(
            2, int(float(n * 2) * (.25f + .75f * worldU)));
        for (int i = 0; i < drawn; ++i) {
          const float lx = -12.f + 24.f * float(i) /
                           float(std::max(1, n * 2 - 1));
          const float h = 5.f + hash(uint32_t(i * 3)) * 8.f;
          const float wd = 2.6f;
          panelAt(lx, groundLy + h * .5f, -2.f, wd, h, C(0), .50f);
          lineAt(lx - wd / 2, groundLy, -1.8f, lx - wd / 2,
                 groundLy + h, -1.8f, .16f, C(1), .95f);
          lineAt(lx + wd / 2, groundLy, -1.8f, lx + wd / 2,
                 groundLy + h, -1.8f, .16f, C(1), .95f);
          lineAt(lx - wd / 2, groundLy + h, -1.8f, lx, groundLy + h + 1.8f,
                 -1.8f, .16f, C(2), .95f);
          lineAt(lx + wd / 2, groundLy + h, -1.8f, lx, groundLy + h + 1.8f,
                 -1.8f, .16f, C(2), .95f);
          moteAt(lx, groundLy + h * .6f, -1.6f, .35f, C(2), .9f);
        }
        discAt(8.f, 7.f, -3.f, 3.4f, C(2), .88f, .2f);  // sketch sun
        break;
      }
      case MegaKind::HighwaySun: {
        discAt(0, 5.f, -4.f, 6.4f, C(0), .96f, .18f);
        for (int i = 0; i < 5; ++i)  // synthwave sun stripes
          bx(0, 2.2f + float(i) * 1.15f, -3.6f,
             11.f - float(i) * 1.1f, .55f, .4f, C(3), .9f);
        ringAt(0, 5.f, -4.f, 7.f, 7.7f, C(1), .55f * w.pulse,
               t * .06f);
        // Road stays in the mega silhouette at 1.9.10 scale
        // (authored lz run used to reach the player's feet).
        for (int segI = 0; segI < 6; ++segI)  // segmented road
          bx(0, groundLy + .2f, 8.f - float(segI) * 2.2f, 7.f, .4f,
             2.4f, C(3), .96f);
        for (int i = 0; i < n; ++i) {
          const float lz = 7.f - float(i) * 1.1f +
                           std::fmod(t * 9.f, 1.1f);
          bx(0, groundLy + .5f, lz, .7f, .18f, 2.f, C(1), .97f);
          for (int sd = -1; sd <= 1; sd += 2) {
            cylAt(float(sd) * 5.2f, groundLy + 3.4f, lz, .24f, 6.8f,
                  C(3));
            moteAt(float(sd) * 5.2f, groundLy + 7.f, lz, .62f,
                   sd < 0 ? C(0) : C(1), .97f);
          }
        }
        break;
      }
      case MegaKind::MirrorBall: {
        const Color alt = C(1);
        auto [x0, y0, z0] = M(0, 4.5f, 0);
        b.sphere(at(x0, y0, z0), {}, 4.8f * s, seg, rings, silver(),
                 alpha * .97f * am, true, &alt);
        ringAt(0, 4.5f, 0, 5.6f, 6.3f, C(1), .7f * w.pulse, t * .4f);
        ringAt(0, 4.5f, 0, 7.2f, 7.7f, C(2), .45f, -t * .27f);
        for (int i = 0; i < n; ++i) {  // beams
          const float a = float(i) * lp::kTau / float(n) + t * .5f;
          gradAt(std::cos(a) * 8.5f, -1.f, std::sin(a) * 3.f, 2.6f,
                 13.f, C(i % 3), .10f, .55f * w.pulse, -a);
        }
        break;
      }
      case MegaKind::CarouselRing: {
        const float rr = w.dist * .78f;
        ringFlatS(0, w.megaS * .95f, 0, rr * .92f, rr, C(0),
                  .85f * am, seg);
        latheAt(0, w.megaS * .97f, 0,
                {{rr * .98f, 0}, {rr * .62f, w.megaS * .28f},
                 {rr * .20f, w.megaS * .50f}},
                segS, C(1), .92f * am, true);  // segmented canopy
        cylS(0, w.megaS * .5f, 0, w.megaS * .06f, w.megaS, goldMat(.85f),
             .95f * am, 8);
        for (int i = 0; i < n; ++i) {  // horse ring
          const float a = float(i) * lp::kTau / float(n) + t * .25f;
          const float x = std::cos(a) * rr * .96f;
          const float z = std::sin(a) * rr * .96f;
          const float y = w.megaS * (.42f + .14f * std::sin(
              t * 2.2f + float(i) * 2.f) + .08f * beat);
          box(x, y, z, w.megaS * .30f, w.megaS * .16f,
              w.megaS * .11f, i & 1 ? C(1) : C(2), .96f * am, -a, 0, 0,
              true);
          coneS(x + std::cos(a + 1.57f) * w.megaS * .16f,
                y + w.megaS * .10f,
                z + std::sin(a + 1.57f) * w.megaS * .16f,
                w.megaS * .06f, w.megaS * .16f, C(1), .96f * am, 6,
                .5f, true);
          cylS(x, (y + w.megaS * .95f) * .5f, z, w.megaS * .014f,
               w.megaS * .95f - y, goldMat(.85f), .92f * am, 5);
        }
        break;
      }
      case MegaKind::MirrorShards: {
        for (int i = 0; i < n; ++i) {
          const float a = lp::kTau * float(i) / float(n) + t * .04f;
          const float x = std::cos(a) * w.dist * .78f;
          const float z = std::sin(a) * w.dist * .78f;
          const float h = w.megaS * (.62f +
              .38f * hash(uint32_t(i * 3))) * (.65f + .35f * worldU);
          panel(x, h * .5f + bob(.8f, .6f, float(i)) * s, z,
                w.megaS * .30f, h, i & 1 ? C(1) : C(0), .78f * am,
                -a + lp::kPi / 2 + .25f * std::sin(t * .9f + float(i)),
                true);
          ringFlatS(x, .16f * s, z, w.megaS * .16f, w.megaS * .22f,
                    C(2), .45f * w.pulse, 12);
        }
        discAt(0, 6.5f, -2.f, 4.4f, C(1), .85f, .4f);
        ringAt(0, 6.5f, -2.f, 4.9f, 5.5f, C(2), .5f * w.pulse,
               t * .09f);
        break;
      }
      case MegaKind::FlowerRows: {
        const float open = .55f + .45f * worldU + .35f * chorus;
        const int rows = tier >= 2 ? 5 : 4;
        for (int row = 0; row < rows; ++row)
          for (int i = 0; i < n; ++i) {
            const float lx = -12.f + 24.f * float(i) / float(n - 1) +
                             (row & 1 ? 1.2f : 0.f);
            const float lz = 4.f - float(row) * 3.4f;
            const float h = 4.5f + float(row) * 1.1f;
            cylAt(lx, groundLy + h * .5f, lz, .20f, h, C(2));
            sphS(lx, groundLy + h + 1.2f, lz,
                 1.7f * open * (0.8f + .3f * std::abs(std::sin(
                     t * 1.3f + float(i + row * 3)))),
                 (i + row) & 1 ? C(0) : C(1), .96f);
          }
        discAt(8.5f, 7.5f, -5.f, 3.8f, C(1), .92f, .3f);
        break;
      }
      case MegaKind::ConstellationDome: {
        for (int i = 0; i < n * 2; ++i) {
          const float a = float(i) * 2.4f + t * .03f;
          const float el = .35f + .85f * hash(uint32_t(i * 3));
          const float x = std::cos(a) * std::cos(el) * w.dist * .9f;
          const float y = std::sin(el) * w.dist * .72f;
          const float z = std::sin(a) * std::cos(el) * w.dist * .9f;
          starCross(x, y, z, w.megaS * .075f, C(i % 3),
                    (.5f + .5f * std::abs(std::sin(t * 2.f + i))) * am);
          if (i > 0 && tier >= 1) {
            const float pa = float(i - 1) * 2.4f + t * .03f;
            for (int segI = 0; segI < 4; ++segI) {
              const float u0 = float(segI) / 4.f, u1 = float(segI + 1) / 4.f;
              const Vec p0{std::cos(pa) * w.dist * .62f, y * .82f,
                           std::sin(pa) * w.dist * .62f};
              line(p0.x + (x - p0.x) * u0, p0.y + (y - p0.y) * u0,
                   p0.z + (z - p0.z) * u0, p0.x + (x - p0.x) * u1,
                   p0.y + (y - p0.y) * u1, p0.z + (z - p0.z) * u1,
                   .07f * s, C(1), .35f * am);
            }
          }
        }
        for (int i = 0; i < 4; ++i) {  // spotlights
          const float a = float(i) * lp::kPi / 2 + t * .45f;
          gradPanel(std::cos(a) * w.dist * .55f, w.megaS * .55f,
                    std::sin(a) * w.dist * .55f, w.megaS * .34f,
                    w.megaS * 1.1f, C(i % 3), .08f * am,
                    .5f * w.pulse * am, -a);
          sphereS(std::cos(a) * w.dist * .72f, w.megaS * 1.12f,
                  std::sin(a) * w.dist * .72f, w.megaS * .09f, C(1),
                  .96f * am, true);
        }
        break;
      }
      case MegaKind::RainCurtain: {
        for (int i = 0; i < n * 3; ++i) {
          const float lx = (hash(uint32_t(i * 7)) - .5f) * 24.f;
          const float lz = (hash(uint32_t(i * 7 + 1)) - .5f) * 8.f;
          const float ly = groundLy + std::fmod(
              hash(uint32_t(i * 7 + 2)) * 17.f - t * 11.f, 17.f);
          lineAt(lx, ly, lz, lx + .3f, ly + 1.7f, lz, .09f, C(1),
                 .62f);
        }
        coneAt(0, groundLy + 15.5f, -1.f, 9.5f, 3.6f, C(2), .85f, 0,
               segS);  // umbrella canopy
        cylAt(0, groundLy + 7.f, -1.f, .3f, 14.f, C(3));
        ringAt(0, groundLy + 13.8f, -1.f, 8.6f, 9.3f, C(0),
               .5f * w.pulse, t * .08f);
        break;
      }
      case MegaKind::RuinedTowers: {
        for (int i = 0; i < n; ++i) {
          const float lx = -12.5f + 25.f * float(i) / float(n - 1);
          const float h = 7.f + hash(uint32_t(i * 3)) * 10.f;
          bx(lx, groundLy + h * .5f, -2.f, 3.6f, h, 3.6f, C(3), .96f,
             hash(uint32_t(i)) * .4f);
          coneAt(lx, groundLy + h + 1.6f, -2.f, 2.7f, 3.6f, C(2),
                 .92f, .14f * std::sin(t + float(i)), 8);
          gradAt(lx, groundLy + h * .62f, -.1f, 1.8f, h * .5f, C(2),
                 .82f, .28f, .15f * std::sin(t * 1.6f + float(i)));
        }
        ringAt(0, 7.f, -3.f, 4.2f, 5.1f, goldMat(.92f),
               .85f * w.pulse, .35f, lp::kTau * .78f, .4f);
        for (int i = 0; i < 5; ++i)  // broken crown spikes
          coneAt(-3.6f + float(i) * 1.8f, 10.6f, -3.f, .7f, 2.6f,
                 goldMat(.9f), .95f, .2f * float(i - 2), 6);
        break;
      }
      case MegaKind::DomeArcs: {
        for (int i = 0; i < 6; ++i) {
          const float a = float(i) * lp::kPi / 6 + t * .02f;
          b.ring(at(0, .3f * s, 0, a, lp::kPi / 2), {},
                 w.dist * .86f, w.dist * .90f, seg, C(i & 1 ? 0 : 2),
                 glow * (.38f + .25f * w.pulse) * am, true, lp::kPi,
                 0);
        }
        for (int i = 0; i < n * 2; ++i) {
          const float a = float(i) * 2.4f;
          const float el = .4f + .8f * hash(uint32_t(i * 3));
          const float x = std::cos(a) * std::cos(el) * w.dist * .86f;
          const float y = std::sin(el) * w.dist * .80f;
          const float z = std::sin(a) * std::cos(el) * w.dist * .86f;
          starCross(x, y, z, w.megaS * .08f, C(i % 3),
                    (.5f + .5f * std::abs(std::sin(t * 2.f + i * 1.7f))) *
                        am);
          if (i > 0 && tier >= 2) {
            const float pa = float(i - 1) * 2.4f;
            for (int segI = 0; segI < 4; ++segI) {
              const float u0 = float(segI) / 4.f, u1 = float(segI + 1) / 4.f;
              const Vec p0{std::cos(pa) * w.dist * .6f, y * .8f,
                           std::sin(pa) * w.dist * .6f};
              line(p0.x + (x - p0.x) * u0, p0.y + (y - p0.y) * u0,
                   p0.z + (z - p0.z) * u0, p0.x + (x - p0.x) * u1,
                   p0.y + (y - p0.y) * u1, p0.z + (z - p0.z) * u1,
                   .07f * s, C(1), .35f * am);
            }
          }
        }
        sph(0, 3.f, -2.f, 2.6f, C(1), .95f);  // vault core
        break;
      }
      case MegaKind::BeatingHeart: {
        const float hs = 1.f + .20f * beat + .14f * bass +
                         .10f * chorus;
        sph(-2.4f * hs, 3.2f, 0, 3.4f * hs, C(0), .97f);
        sph(2.4f * hs, 3.2f, 0, 3.4f * hs, C(0), .97f);
        coneAt(0, -.6f, 0, 4.8f * hs, 7.f * hs, C(2), .97f, lp::kPi,
               segS);
        for (int i = 0; i < 3; ++i)
          ringAt(0, 1.4f, 0,
                 6.4f + float(i) * 2.6f + std::fmod(t * 2.4f, 2.6f),
                 7.f + float(i) * 2.6f + std::fmod(t * 2.4f, 2.6f),
                 C(1), (.7f - .2f * float(i)) * w.pulse, t * .2f);
        for (int i = 0; i < n; ++i) {  // ember columns
          const float lx = -11.f + 22.f * float(i) / float(n - 1);
          cylAt(lx, groundLy + 3.f, -3.f, .8f, 6.f, C(3), .94f, 7);
          moteAt(lx, groundLy + 6.6f +
                     std::fmod(t * 2.f + float(i), 3.f), -3.f, .5f,
                 C(i & 1 ? 1 : 0), .9f);
        }
        break;
      }
      case MegaKind::Forge: {
        bx(0, groundLy + 3.2f, -2.f, 9.f, 6.4f, 5.f, C(2), .97f);
        bx(0, groundLy + 7.6f, -2.f, 13.f, 2.6f, 4.f, C(3), .97f);
        coneAt(0, groundLy + 11.f, -2.f, 3.2f, 4.4f, C(0), .95f, 0,
               segS);  // forge flame
        sphS(0, groundLy + 9.6f, -2.f, 1.9f, C(1), .97f);
        for (int i = 0; i < n; ++i) {  // anvils + lava channels
          const float lx = -12.f + 24.f * float(i) / float(n - 1);
          bx(lx, groundLy + 1.5f, 2.5f, 3.f, 3.f, 1.8f, C(2), .96f);
          bx(lx, groundLy + 3.5f, 2.5f, 4.f, 1.1f, 1.4f, C(3), .96f);
          lineAt(0, groundLy + .3f, 6.f, lx, groundLy + .3f, 2.5f,
                 .42f, C(0), .5f + .4f * std::sin(t * 2.f + float(i)));
          if (std::fmod(t * 1.4f + float(i) * .37f, 1.f) < .2f)
            moteAt(lx, groundLy + 5.f, 2.5f, .45f, C(1), .97f);
        }
        break;
      }
      case MegaKind::PaperFlock: {
        for (int i = 0; i < n * 2; ++i) {
          const float a = float(i) * .8f + t * .22f;
          const float r = w.dist * (.42f + .42f * hash(uint32_t(i * 3)));
          const float x = std::cos(a) * r, z = std::sin(a) * r;
          const float y = w.megaS * (.45f +
              .55f * hash(uint32_t(i * 3 + 1))) +
              bob(1.6f, .7f, float(i)) * s;
          const float ps = w.megaS * .11f;
          tri(x + ps, y, z, x - ps * .8f, y + ps * .4f, z + ps * .7f,
              x - ps * .8f, y - ps * .25f, z - ps * .7f,
              i & 1 ? C(0) : C(2), .96f * am, true);
          lineFade(x - ps * 2.2f, y - ps * .2f, z, x, y, z,
                   .05f * s, C(1), 0.f, .55f * am);
        }
        for (int i = 0; i < n; ++i) {  // cloud sea
          const float a = lp::kTau * float(i) / float(n) + t * .02f;
          const float x = std::cos(a) * w.dist * .82f;
          const float z = std::sin(a) * w.dist * .82f;
          sphereS(x, w.megaS * .92f, z, w.megaS * .26f, C(0),
                  .78f * am, true);
          sphereS(x + w.megaS * .18f, w.megaS * .98f, z,
                  w.megaS * .17f, C(1), .74f * am, true);
        }
        break;
      }
      case MegaKind::SkylineRing: {
        for (int i = 0; i < n * 2; ++i) {
          const float a = lp::kTau * float(i) / float(n * 2) + .1f;
          const float x = std::cos(a) * w.dist * .88f;
          const float z = std::sin(a) * w.dist * .88f;
          const float h = w.megaS * (.45f +
              .75f * hash(uint32_t(i * 3))) * (.65f + .35f * worldU);
          box(x, h * .5f, z, w.megaS * .24f, h, w.megaS * .24f, C(3),
              .97f * am, -a, 0, 0, true);
          const int wins = tier >= 2 ? 6 : 4;
          for (int wn = 0; wn < wins; ++wn)
            if (hash(uint32_t(i * 31 + wn)) > .3f)
              mote(x + (hash(uint32_t(i * 31 + wn + 9)) - .5f) *
                       w.megaS * .16f,
                   h * (.18f + .72f * hash(uint32_t(i * 31 + wn + 17))),
                   z, w.megaS * .028f, C(1),
                   (.4f + .6f * std::abs(std::sin(t * .8f + i + wn))) *
                       am);
        }
        for (int band = 0; band < 3; ++band)
          ringFlatS(0, w.megaS * (.16f + .22f * float(band)), 0,
                    w.dist * .72f, w.dist * .96f, C(0),
                    (.14f - .03f * float(band)) * am, seg);
        break;
      }
      case MegaKind::DuneSun: {
        discAt(0, 3.4f, -5.f, 7.6f, C(0), .97f, .2f);  // low giant sun
        ringAt(0, 3.4f, -5.f, 8.3f, 9.f, C(1), .5f * w.pulse,
               t * .05f);
        for (int segI = 0; segI < 6; ++segI)  // segmented road
          bx(0, groundLy + .2f, 8.f - float(segI) * 2.2f, 6.f, .4f,
             2.4f, C(3), .96f);
        for (int i = 0; i < n; ++i) {
          const float lz = 7.f - float(i) * 1.1f +
                           std::fmod(t * 7.f, 1.1f);
          bx(0, groundLy + .5f, lz, .6f, .18f, 2.2f, C(1), .97f);
          for (int sd = -1; sd <= 1; sd += 2) {
            coneAt(float(sd) * (7.f + hash(uint32_t(i + sd)) * 4.f),
                   groundLy + 1.6f, lz - 2.f, 5.f, 3.4f, C(1), .92f,
                   0, 8);  // dunes
            if (i % 3 == 0) {
              cylAt(float(sd) * 5.4f, groundLy + 2.6f, lz, .5f, 5.2f,
                    C(2), .96f, 7);
              cylAt(float(sd) * 5.4f + 1.2f, groundLy + 3.6f, lz,
                    .36f, 2.2f, C(2), .96f, 6);
            }
          }
        }
        break;
      }
      case MegaKind::IceSpires: {
        const float grow = .45f + .65f * worldU + .15f * chorus;
        for (int i = 0; i < n; ++i) {
          const float lx = -12.5f + 25.f * float(i) / float(n - 1);
          const float h = (8.f + hash(uint32_t(i * 3)) * 9.f) * grow;
          coneAt(lx, groundLy + h * .5f, -2.f, 2.1f, h,
                 i & 1 ? C(0) : C(2), .94f,
                 .08f * std::sin(t + float(i)), 7);
          moteAt(lx, groundLy + h + .8f, -2.f, .42f, C(1), .92f);
        }
        for (int i = 0; i < 4; ++i)  // aurora bands
          gradAt(-7.5f + float(i) * 5.f, 9.f, -6.f, 6.5f, 7.f,
                 C(i % 3), .30f, 0.f, .3f * std::sin(t * .6f + i));
        bx(0, groundLy + 4.f, -6.f, 10.f, 8.f, 6.f, C(1), .94f);
        coneAt(0, groundLy + 11.f, -6.f, 5.5f, 6.f, C(0), .95f, 0,
               segS);
        break;
      }
      case MegaKind::GiantCoral: {
        cylAt(0, groundLy + 6.f, -2.f, 1.5f, 12.f, C(0), .97f, segS);
        for (int i = 0; i < 6; ++i) {
          const float a = float(i) * 1.05f;
          coneAt(std::cos(a) * 3.6f, groundLy + 9.5f +
                     std::sin(a * 2.f) * 1.6f, -2.f + std::sin(a) * 2.f,
                 1.5f, 6.5f, i & 1 ? C(2) : C(1), .96f,
                 .55f * std::cos(a), 7);
          sphS(std::cos(a) * 5.4f, groundLy + 12.4f, -2.f, 1.5f,
               C(i % 3), .95f);
        }
        sph(0, groundLy + 13.6f, -2.f, 3.f, C(2), .96f);
        for (int i = 0; i < n; ++i) {  // reef arc
          const float lx = -12.f + 24.f * float(i) / float(n - 1);
          const float h = 4.f + hash(uint32_t(i * 3)) * 4.f;
          cylAt(lx, groundLy + h * .5f, 1.f, .62f, h, C(0), .96f, 7);
          coneAt(lx + 1.2f, groundLy + h * .8f, 1.f, .9f, 2.6f, C(2),
                 .96f, .6f, 7);
        }
        for (int i = 0; i < n * 2; ++i) {  // fish school
          const float a = float(i) * .55f + t * .55f;
          const float r = w.dist * (.40f + .16f * std::sin(float(i) * 1.7f));
          const float x = std::cos(a) * r, z = std::sin(a) * r;
          const float y = w.megaS * .5f + bob(2.f, .9f, float(i)) * s;
          const float fs = w.megaS * .07f;
          tri(x + fs, y, z, x - fs * .8f, y + fs * .5f, z,
              x - fs * .8f, y - fs * .5f, z, i & 1 ? C(2) : C(1),
              .96f * am, true);
        }
        break;
      }
      case MegaKind::DomedCity: {
        for (int i = 0; i < n; ++i) {
          const float lx = -12.5f + 25.f * float(i) / float(n - 1);
          const float h = 4.5f + hash(uint32_t(i * 3)) * 5.f;
          bx(lx, groundLy + h * .5f, -3.f, 4.4f, h, 4.4f, C(3), .96f);
          sphS(lx, groundLy + h + 1.1f, -3.f, 2.5f,
               i & 1 ? C(1) : C(2), .96f);
          coneAt(lx, groundLy + h + 4.2f, -3.f, .55f, 3.f,
                 goldMat(.92f), .97f, 0, 6);
        }
        sph(0, groundLy + 9.f, -7.f, 4.6f, C(1), .96f);  // grand dome
        coneAt(0, groundLy + 15.f, -7.f, 1.f, 5.f, goldMat(.92f),
               .97f, 0, 7);
        for (int i = 0; i < n; ++i) {  // carpet swoop path
          const float u = float(i) / float(n - 1);
          moteAt(-11.f + u * 22.f,
                 5.5f + 3.4f * std::sin(u * lp::kPi * 2.f + t * 1.2f),
                 3.f, .45f, goldMat(.95f),
                 .4f + .6f * std::sin(u * lp::kPi));
        }
        break;
      }
      case MegaKind::MarigoldArch: {
        for (int i = 0; i < n * 2; ++i) {  // bridge arch
          const float u = float(i) / float(n * 2 - 1);
          const float lx = -12.f + u * 24.f;
          const float ly = groundLy + 1.2f +
                           6.4f * std::sin(u * lp::kPi);
          bx(lx, ly, -1.f, 1.6f, .8f, 5.4f, C(3), .96f, 0,
             std::cos(u * lp::kPi) * .5f);
          sphS(lx, ly + 1.f, -3.6f, .72f, i & 1 ? C(0) : C(1), .96f);
          sphS(lx, ly + 1.f, 1.6f, .72f, i & 1 ? C(1) : C(0), .96f);
          if (i % 2 == 0) {
            auto [x, y, z] = M(lx, ly + .6f, -1.f);
            candle(x, y, z, 1.3f * s);
          }
        }
        bx(0, groundLy + .25f, -1.f, 27.f, .5f, 8.5f, C(2), .60f);
        ringAt(0, groundLy + 9.5f, -3.f, 5.4f, 6.2f, C(0),
               .6f * w.pulse, t * .07f, lp::kPi, 0);
        break;
      }
      case MegaKind::CasitaStack: {
        for (int i = 0; i < n; ++i) {
          const float lx = -12.f + 24.f * float(i) / float(n - 1);
          const float stack = 1.f + float(i % 3);
          for (int lvl = 0; lvl < int(stack); ++lvl) {
            const float h = 4.6f;
            const float ly = groundLy + h * (.5f + float(lvl));
            bx(lx, ly, -2.f - float(lvl) * .8f, 4.6f - float(lvl) * .7f,
               h, 4.2f, C((i + lvl) % 3), .96f,
               hash(uint32_t(i * 7 + lvl)) * .24f);
            const float open = .35f + .65f * std::abs(std::sin(
                t * 1.5f + float(i) * 2.f + beat * 2.2f));
            panelAt(lx, ly - .6f, .25f - float(lvl) * .8f,
                    1.7f * open, 3.4f, goldMat(.92f), .97f);
          }
          auto [x, y, z] = M(lx, groundLy + 4.6f * stack + 1.1f, -2.f);
          prism(x, y, z, 5.4f * s, 2.2f * s, 5.f * s, C(2),
                alpha * .96f * am, d.bearing);
          moteAt(lx, groundLy + 4.6f * stack + 3.f, -2.f, .42f, C(1),
                 .9f);
        }
        break;
      }
      case MegaKind::Sunburst: {
        discAt(0, 4.5f, -3.f, 5.f, C(1), .97f, .25f);
        for (int i = 0; i < n * 2; ++i) {  // sunburst rays
          const float a = float(i) * lp::kTau / float(n * 2) + t * .18f;
          auto p1 = M(std::cos(a) * 5.4f, 4.5f + std::sin(a) * 5.4f,
                      -3.2f);
          auto p2 = M(std::cos(a + .14f) * 5.4f,
                      4.5f + std::sin(a + .14f) * 5.4f, -3.2f);
          auto p3 = M(std::cos(a + .07f) * (10.f + 1.6f * beat),
                      4.5f + std::sin(a + .07f) * (10.f + 1.6f * beat),
                      -3.2f);
          tri(p1[0], p1[1], p1[2], p2[0], p2[1], p2[2], p3[0], p3[1],
              p3[2], goldMat(.92f), .85f * am, true);
        }
        ringAt(0, groundLy + 7.5f, 1.f, 6.4f, 7.4f, goldMat(.95f),
               .88f * w.pulse, t * .1f, lp::kPi, 0);  // trophy arch
        sphS(0, groundLy + 14.6f, 1.f, 1.7f, goldMat(.95f), .97f);
        break;
      }
    }
    b.budget = megaBudget;  // core cap lifted for ornament fill
    // Mega detail ornaments along the silhouette ellipse to the
    // sublayer target: descriptor-accent lanterns / crystals /
    // star crosses / orbs, zoned by symmetry (ring/mirror/rows/
    // spiral placement), beat-lagged twinkle.
    int attempts = 0;
    for (int i = 0; int(b.quads.size()) - before < target &&
                    attempts < target * 3 + 60;
         ++i, ++attempts) {
      fillUnit(int(b.quads.size()) - before, target);
      const float h1 = hash(uint32_t(8200 + i * 7 + index));
      const float h2 = hash(uint32_t(8201 + i * 7 + index));
      const float h3 = hash(uint32_t(8202 + i * 7 + index));
      float lx = 0, ly = 0, lz = 0;
      const float a = float(i) * 2.39996f + d.rotation * t;
      switch (d.symmetry) {
        case 1:  // mirror pairs
          lx = (i & 1 ? 1.f : -1.f) * (2.f + 9.f * h2);
          ly = -4.f + 13.f * h3;
          lz = -2.f + 3.f * h1;
          break;
        case 2:  // rows
          lx = -12.f + 24.f * std::fmod(float(i) * .37f, 1.f);
          ly = -5.f + 4.2f * float(i % 4) + h3;
          lz = 2.f - float(i % 4) * 2.4f;
          break;
        case 3:  // spiral
          lx = std::cos(a) * (3.f + 8.5f * h2);
          ly = -3.f + 12.f * std::fmod(float(i) * .23f, 1.f);
          lz = std::sin(a) * 3.5f;
          break;
        default:  // ring ellipse
          lx = std::cos(a) * (6.f + 6.f * h2);
          ly = 1.5f + std::sin(a) * (4.5f + 4.f * h3);
          lz = -1.f + 2.5f * h1;
          break;
      }
      const Color col = (i % 3 == 0) ? materialMat(d.accent, .88f)
                                     : C(i % 3);
      const float tw = (.45f + .55f * std::abs(
          std::sin(t * 2.2f + h1 * 21.f + beat * 2.f))) * am;
      auto [x, y, z] = M(lx, ly, lz);
      switch (i % 6) {
        case 0: lantern(x, y, z, .55f * s, col); break;
        case 1:
          coneS(x, y, z, .5f * s, 1.9f * s, col, .92f * am, segS,
                .2f * std::sin(t + h1 * 8.f), true);
          break;
        case 2: starCross(x, y, z, .75f * s, col, tw); break;
        case 3:
          b.sphere(at(x, y, z), {}, .62f * s, std::max(6, segS / 2), 4,
                   col, alpha * .95f * am * unitAlpha, true);
          break;
        case 4:
          ringFlatS(x, y, z, .8f * s, 1.0f * s, col, .55f * tw,
                    std::max(8, segS / 2));
          break;
        default: layeredMote(x, y, z, .42f * s, col, tw); break;
      }
    }
    unitAlpha = 1.f;
    megaQuads = int(b.quads.size()) - before;
  }
  // Model detail (1.9.10 Beta2): per-MegaKind authored trim in
  // the descriptor material on the mega silhouette, animated
  // moving parts (orbiters / runners / bobbing rows, counted in
  // movingQuads), and a far detail ring at .90 of the mega
  // distance in every azimuth, then kind-shaped fill units to the
  // sublayer target. Sub-caps (moving 42%, trim 72%, far ring
  // 90% of the detail target) guarantee every part is present at
  // Low as well as Ultra; nothing is placed near the player, so
  // lyrics/HUD stay clean. Ordinary scenes only: luxuryWorld-
  // Transform runs after the Incursion return in renderScene.
  void worldDetail(int index, const WorldFrame& w, int target) {
    const WorldDescriptor& d = worldDescriptor(index);
    const int before = int(b.quads.size());
    detailQuads = 0;
    movingQuads = 0;
    if (target <= 0) return;
    const float s = w.megaS / 10.f;  // authored unit, as mega
    const float am = w.alphaMul;
    const int detailSeg = lp::segmentsFor(tier, 6, 8, 10, 12);
    const int mvN = lp::segmentsFor(tier, 3, 5, 7, 9);
    const int trimN = lp::segmentsFor(tier, 4, 6, 8, 11);
    const int farN = lp::segmentsFor(tier, 8, 12, 16, 22);
    auto M = [&](float lx, float ly, float lz) {
      return std::array<float, 3>{
          w.cx + w.tx * lx * s + w.dx * lz * s, w.cy + ly * s,
          w.cz + w.tz * lx * s + w.dz * lz * s};
    };
    enum class Shape { Orb, Box, Cone, Drop, Panel, Ring, Star };
    auto shapeFor = [](MegaKind k) {
      switch (k) {
        case MegaKind::GiantMoon: case MegaKind::MoonPhaseArc:
        case MegaKind::RingedPlanet: case MegaKind::MirrorBall:
        case MegaKind::BeatingHeart: case MegaKind::GiantCoral:
          return Shape::Orb;
        case MegaKind::MotherSakura: case MegaKind::FlowerRows:
        case MegaKind::PaperFlock: case MegaKind::MarigoldArch:
          return Shape::Panel;
        case MegaKind::CathedralAisle: case MegaKind::Proscenium:
        case MegaKind::WireframeCity: case MegaKind::SkylineRing:
        case MegaKind::DomedCity: case MegaKind::CasitaStack:
        case MegaKind::Forge:
          return Shape::Box;
        case MegaKind::BlackHole: case MegaKind::DomeArcs:
        case MegaKind::ConstellationDome: case MegaKind::Sunburst:
          return Shape::Star;
        case MegaKind::WaveWalls: case MegaKind::WaterWall:
        case MegaKind::RainCurtain:
          return Shape::Drop;
        case MegaKind::HighwaySun: case MegaKind::CarouselRing:
        case MegaKind::DuneSun:
          return Shape::Ring;
        case MegaKind::MirrorShards: case MegaKind::RuinedTowers:
        case MegaKind::IceSpires:
          return Shape::Cone;
      }
      return Shape::Orb;
    };
    auto mat = [&](float u) { return materialMat(d.accent, u); };
    auto unitPos = [&](float x, float y, float z, float sz, Color c,
                       float a, Shape shape, float yaw, float roll) {
      switch (shape) {
        case Shape::Orb:
          b.sphere(at(x, y, z), {}, sz, 6, 3, c,
                   alpha * a * am * unitAlpha *
                       compactNearFade01(std::hypot(x, z), compact01),
                   true);
          break;
        case Shape::Box:
          box(x, y, z, sz * 1.6f, sz * 1.6f, sz * 1.6f, c, a * am,
              yaw, 0, roll, true);
          break;
        case Shape::Cone:
          coneS(x, y, z, sz, sz * 2.8f, c, a * am, 6, roll, true);
          break;
        case Shape::Drop:
          coneS(x, y, z, sz, sz * 2.8f, c, a * am, 6,
                roll + lp::kPi, true);
          break;
        case Shape::Panel:
          panel(x, y, z, sz * 2.1f, sz * 2.7f, c, a * am, yaw, true);
          break;
        case Shape::Ring:
          ringFlatS(x, y, z, sz * .72f, sz, c, a * am, detailSeg);
          break;
        case Shape::Star:
          starCross(x, y, z, sz * 1.5f, c, a * am);
          break;
      }
    };
    auto unit = [&](float lx, float ly, float lz, float sz, Color c,
                    float a, Shape shape, float yaw = 0,
                    float roll = 0) {
      auto [x, y, z] = M(lx, ly, lz);
      unitPos(x, y, z, sz * s, c, a, shape, d.bearing + yaw, roll);
    };
    const float groundLy = -w.cy / s;
    auto glowAt = [&](float lx, float ly, float lz, float size,
                      float fade = 1.f) {
      auto [x, y, z] = M(lx, ly, lz);
      layeredMote(x, y, z, size * s * .55f, C(1), .55f * am * fade);
    };
    // Moving-part builders (all time/beat driven; counted apart).
    // Each unit carries a glow companion so even 1-quad panel
    // movers read as lit moving parts, not stray quads.
    auto orbit = [&](Shape shape, float centreY, float radX,
                     float radY, float speed, float size, Color c) {
      for (int i = 0; i < mvN; ++i) {
        const float a = lp::kTau * float(i) / float(mvN) + t * speed;
        const float lx = std::cos(a) * radX;
        const float ly = centreY + std::sin(a) * radY +
            bob(1.6f, .35f, float(i) * 1.7f) * (.6f + .4f * beat);
        const float lz = -1.f + std::sin(a) * 1.6f;
        unit(lx, ly, lz, size, i & 1 ? C(1) : c, .92f, shape, a,
             .25f * std::sin(t * 1.3f + float(i)));
        glowAt(lx, ly, lz, size);
      }
    };
    auto runner = [&](Shape shape, float y0, float xSpan, float speed,
                      float size, Color c) {
      for (int i = 0; i < mvN; ++i) {
        const float u = std::fmod(float(i) / float(mvN) + t * speed,
                                  1.f);
        const float lx = -xSpan + 2.f * xSpan * u;
        const float ly = y0 + std::sin(u * lp::kPi) * 1.3f;
        const float fade = cycleFade01(u);
        unit(lx, ly, .5f, size, i & 1 ? C(1) : c,
             .45f + .55f * fade, shape, 0,
             .3f * std::sin(t * 2.f + float(i) * 2.f));
        glowAt(lx, ly, .5f, size, fade);
      }
    };
    auto bobRow = [&](Shape shape, float y0, float xSpan, float size,
                      Color c, float speed) {
      for (int i = 0; i < mvN; ++i) {
        const float lx = mvN > 1
            ? -xSpan + 2.f * xSpan * float(i) / float(mvN - 1) : 0.f;
        const float ly = y0 + bob(speed, .85f, float(i) * 1.7f) *
            (.6f + .5f * beat + .3f * chorus);
        unit(lx, ly, .5f, size, i & 1 ? C(1) : c, .92f, shape, 0,
             .28f * std::sin(t * 1.4f + float(i) * 1.3f));
        glowAt(lx, ly, .5f, size);
      }
    };
    // Authored-trim builders (static, on the silhouette).
    auto trimArc = [&](Shape shape, float centreY, float radX,
                       float radY, float size, Color c,
                       float arcStart, float arcSpan) {
      for (int i = 0; i < trimN; ++i) {
        const float a = arcStart + arcSpan * (trimN > 1
            ? float(i) / float(trimN - 1) : .5f);
        unit(std::cos(a) * radX, centreY + std::sin(a) * radY, .8f,
             size, i % 3 == 0 ? mat(.85f) : c, .9f, shape, a,
             .15f * std::sin(float(i) * 2.1f));
      }
    };
    auto trimRow = [&](Shape shape, float y0, float xSpan, float size,
                       Color c, float stepY) {
      for (int i = 0; i < trimN; ++i) {
        const float lx = trimN > 1
            ? -xSpan + 2.f * xSpan * float(i) / float(trimN - 1)
            : 0.f;
        unit(lx, y0 + float(i % 3) * stepY, .8f, size,
             i % 3 == 0 ? mat(.85f) : c, .9f, shape, 0,
             .12f * std::sin(float(i) * 1.9f));
      }
    };
    auto trimGrid = [&](Shape shape, float y0, float xSpan,
                        float size, Color c) {
      for (int i = 0; i < trimN; ++i) {
        const int col = i % 4, row = i / 4;
        unit(-xSpan + 2.f * xSpan * float(col) / 3.f,
             y0 + float(row) * 1.9f, .8f, size,
             i % 3 == 0 ? mat(.85f) : c, .9f, shape);
      }
    };
    const int savedBudget = b.budget;
    // -- Moving parts (cap 42% of detail) -------------------------
    b.budget = std::min(savedBudget,
                        before + std::max(4, target * 42 / 100));
    switch (d.mega) {
      case MegaKind::GiantMoon:  // orbiting moonlets
        orbit(Shape::Orb, 1.5f, 7.6f, 3.4f, .35f, .42f, mat(.8f));
        break;
      case MegaKind::MotherSakura:  // drifting blossom orbs
        bobRow(Shape::Panel, groundLy + 11.f, 9.f, .4f, C(0), 1.1f);
        break;
      case MegaKind::CathedralAisle:  // swinging bell pendants
        bobRow(Shape::Orb, groundLy + 12.5f, 5.f, .38f, mat(.9f),
               1.8f);
        break;
      case MegaKind::BlackHole:  // infall spark orbit
        orbit(Shape::Star, 2.f, 8.6f, 2.2f, .8f, .34f, C(1));
        break;
      case MegaKind::WaveWalls:  // crest riders
        bobRow(Shape::Drop, 5.5f, 10.f, .42f, C(1), 2.2f);
        break;
      case MegaKind::WaterWall:  // rising bubble beads
        bobRow(Shape::Orb, 6.f, 10.f, .36f, C(1), 1.5f);
        break;
      case MegaKind::MoonPhaseArc:  // phase orbiters
        orbit(Shape::Orb, 2.f, 9.2f, 4.2f, .3f, .4f, mat(.8f));
        break;
      case MegaKind::RingedPlanet:  // shepherd asteroids
        orbit(Shape::Cone, 2.5f, 9.4f, 2.6f, .45f, .4f, C(3));
        break;
      case MegaKind::Proscenium:  // chandelier orbit
        orbit(Shape::Star, groundLy + 12.5f, 5.2f, 1.6f, .5f, .36f,
              mat(.9f));
        break;
      case MegaKind::WireframeCity:  // sketch-stroke runners
        runner(Shape::Panel, groundLy + 8.f, 11.f, .07f, .34f, C(1));
        break;
      case MegaKind::HighwaySun:  // road light runners
        runner(Shape::Ring, groundLy + 1.2f, 9.f, .12f, .36f,
               mat(.9f));
        break;
      case MegaKind::MirrorBall:  // facet glint orbit
        orbit(Shape::Star, 4.5f, 7.8f, 3.8f, .7f, .34f, C(1));
        break;
      case MegaKind::CarouselRing:  // canopy pendants
        orbit(Shape::Orb, 6.5f, 9.f, 1.8f, .55f, .38f, mat(.9f));
        break;
      case MegaKind::MirrorShards:  // shard glint orbit
        orbit(Shape::Cone, 5.f, 8.8f, 3.6f, .4f, .4f, C(1));
        break;
      case MegaKind::FlowerRows:  // petal drift row
        bobRow(Shape::Panel, groundLy + 8.5f, 10.f, .38f, C(0),
               1.3f);
        break;
      case MegaKind::ConstellationDome:  // node pulse orbit
        orbit(Shape::Star, 5.f, 9.4f, 4.f, .32f, .36f, C(1));
        break;
      case MegaKind::RainCurtain:  // drip runners
        runner(Shape::Drop, groundLy + 10.f, 10.f, .1f, .36f, C(1));
        break;
      case MegaKind::RuinedTowers:  // ember drift
        bobRow(Shape::Star, 8.f, 10.f, .34f, mat(.85f), 1.6f);
        break;
      case MegaKind::DomeArcs:  // arc runners
        orbit(Shape::Star, 3.f, 9.2f, 4.4f, .38f, .36f, C(0));
        break;
      case MegaKind::BeatingHeart:  // heartbeat pulse beads
        orbit(Shape::Orb, 1.4f, 8.2f + .8f * beat, 3.6f, .6f, .42f,
              C(0));
        break;
      case MegaKind::Forge:  // spark orbit
        orbit(Shape::Star, groundLy + 10.f, 7.f, 2.4f, .75f, .34f,
              C(1));
        break;
      case MegaKind::PaperFlock:  // paper plane orbit
        orbit(Shape::Panel, 5.5f, 9.4f, 3.2f, .5f, .42f, C(0));
        break;
      case MegaKind::SkylineRing:  // beacon sweep
        runner(Shape::Star, 9.f, 11.f, .06f, .36f, C(1));
        break;
      case MegaKind::DuneSun:  // sand runners
        runner(Shape::Ring, groundLy + 1.6f, 10.f, .09f, .38f,
               mat(.85f));
        break;
      case MegaKind::IceSpires:  // aurora shard sway
        bobRow(Shape::Cone, 9.f, 10.f, .42f, C(1), 1.f);
        break;
      case MegaKind::GiantCoral:  // bubble / fish orbit
        orbit(Shape::Orb, 5.f, 9.f, 3.f, .55f, .38f, C(1));
        break;
      case MegaKind::DomedCity:  // lantern orbit
        orbit(Shape::Orb, groundLy + 11.f, 9.f, 2.f, .42f, .4f,
              mat(.9f));
        break;
      case MegaKind::MarigoldArch:  // garland sway
        bobRow(Shape::Orb, groundLy + 8.f, 9.f, .4f, C(0), 1.2f);
        break;
      case MegaKind::CasitaStack:  // door sparkle orbit
        orbit(Shape::Star, groundLy + 8.f, 9.2f, 3.f, .48f, .36f,
              mat(.9f));
        break;
      case MegaKind::Sunburst:  // ray-tip orbit
        orbit(Shape::Star, 4.5f, 9.6f, 4.6f, .4f, .38f, mat(.92f));
        break;
    }
    movingQuads = int(b.quads.size()) - before;
    // -- Authored trim (cap 72% cumulative) -----------------------
    b.budget = std::min(savedBudget,
                        before + std::max(6, target * 72 / 100));
    switch (d.mega) {
      case MegaKind::GiantMoon:  // crater rims + tide studs
        trimArc(Shape::Ring, 1.5f, 4.2f, 3.6f, .5f, C(0), 0,
                lp::kTau);
        trimRow(Shape::Orb, groundLy + 1.f, 9.f, .34f, C(2), .5f);
        break;
      case MegaKind::MotherSakura:  // blossom clusters
        trimArc(Shape::Panel, groundLy + 14.f, 5.6f, 3.4f, .46f,
                C(0), 0, lp::kPi);
        trimRow(Shape::Orb, groundLy + 9.f, 8.f, .32f, C(1), .8f);
        break;
      case MegaKind::CathedralAisle:  // arch keystones
        trimArc(Shape::Box, groundLy + 11.f, 4.8f, 2.6f, .44f,
                mat(.85f), 0, lp::kPi);
        trimRow(Shape::Star, groundLy + 6.f, 4.6f, .32f, C(1),
                1.6f);
        break;
      case MegaKind::BlackHole:  // accretion teeth
        trimArc(Shape::Cone, 2.f, 6.4f, 2.f, .42f, C(1), 0,
                lp::kTau);
        trimArc(Shape::Star, 2.f, 9.f, 2.8f, .3f, C(2), 0,
                lp::kTau);
        break;
      case MegaKind::WaveWalls:  // foam crests
        trimRow(Shape::Orb, 7.f, 10.f, .4f, C(1), 1.1f);
        trimRow(Shape::Drop, 3.5f, 10.f, .36f, C(0), .7f);
        break;
      case MegaKind::WaterWall:  // cascade beads
        trimGrid(Shape::Orb, groundLy + 4.f, 8.f, .34f, C(1));
        trimRow(Shape::Drop, groundLy + 12.f, 9.f, .38f, C(0), .6f);
        break;
      case MegaKind::MoonPhaseArc:  // phase ticks
        trimArc(Shape::Box, 2.f, 10.6f, 5.6f, .4f, mat(.8f), .15f,
                lp::kPi - .3f);
        trimRow(Shape::Star, groundLy + 1.f, 9.f, .3f, C(2), .5f);
        break;
      case MegaKind::RingedPlanet:  // ring shepherds
        trimArc(Shape::Orb, 2.5f, 8.8f, 2.4f, .38f, C(2), 0,
                lp::kTau);
        trimArc(Shape::Box, 2.5f, 5.8f, 4.6f, .34f, mat(.8f), 0,
                lp::kTau);
        break;
      case MegaKind::Proscenium:  // proscenium bulbs
        trimRow(Shape::Orb, groundLy + 15.6f, 9.f, .36f, mat(.92f),
                .4f);
        trimGrid(Shape::Box, groundLy + 5.f, 8.6f, .36f, C(0));
        break;
      case MegaKind::WireframeCity:  // window grid
        trimGrid(Shape::Panel, groundLy + 3.5f, 10.f, .38f, C(1));
        trimRow(Shape::Star, groundLy + 11.f, 10.f, .3f, C(2), .6f);
        break;
      case MegaKind::HighwaySun:  // sun stripe studs + road studs
        trimRow(Shape::Box, 3.f, 5.f, .4f, mat(.9f), 1.4f);
        trimRow(Shape::Ring, groundLy + .8f, 6.f, .4f, C(1), .3f);
        break;
      case MegaKind::MirrorBall:  // facet glints
        trimArc(Shape::Panel, 4.5f, 4.9f, 4.2f, .42f, C(1), 0,
                lp::kTau);
        trimArc(Shape::Star, 4.5f, 7.f, 5.4f, .3f, C(2), 0,
                lp::kTau);
        break;
      case MegaKind::CarouselRing:  // canopy scallops
        trimArc(Shape::Orb, 8.f, 9.4f, 2.2f, .42f, mat(.9f), 0,
                lp::kPi);
        trimRow(Shape::Box, 4.f, 9.f, .36f, C(0), 1.f);
        break;
      case MegaKind::MirrorShards:  // shard edge glints
        trimRow(Shape::Cone, 6.f, 10.f, .44f, C(1), 1.8f);
        trimArc(Shape::Star, 6.5f, 5.6f, 4.4f, .3f, C(2), 0,
                lp::kTau);
        break;
      case MegaKind::FlowerRows:  // petal crowns
        trimRow(Shape::Panel, groundLy + 7.f, 10.f, .44f, C(0),
                1.2f);
        trimRow(Shape::Orb, groundLy + 4.5f, 10.f, .32f, C(1), .8f);
        break;
      case MegaKind::ConstellationDome:  // constellation nodes
        trimArc(Shape::Star, 5.f, 10.f, 5.f, .36f, C(1), 0,
                lp::kTau);
        trimGrid(Shape::Orb, 2.f, 8.f, .3f, C(0));
        break;
      case MegaKind::RainCurtain:  // umbrella ribs + drips
        trimArc(Shape::Box, groundLy + 14.6f, 8.6f, 1.8f, .4f,
                mat(.8f), 0, lp::kPi);
        trimRow(Shape::Drop, groundLy + 9.f, 9.f, .36f, C(1), 1.4f);
        break;
      case MegaKind::RuinedTowers:  // tower cornices
        trimRow(Shape::Box, groundLy + 11.f, 11.f, .44f, C(3), 1.6f);
        trimArc(Shape::Cone, 8.5f, 5.4f, 3.8f, .38f, mat(.9f), 0,
                lp::kPi);
        break;
      case MegaKind::DomeArcs:  // arc nodes
        trimArc(Shape::Orb, 3.f, 10.2f, 5.4f, .38f, C(1), 0, lp::kPi);
        trimArc(Shape::Star, 3.f, 7.6f, 4.f, .3f, C(0), 0, lp::kPi);
        break;
      case MegaKind::BeatingHeart:  // vein beads
        trimArc(Shape::Orb, 1.8f, 5.6f, 4.4f, .4f, C(1), 0,
                lp::kTau);
        trimRow(Shape::Star, groundLy + 2.f, 9.f, .3f, C(0), .7f);
        break;
      case MegaKind::Forge:  // forge rivets + anvil trim
        trimGrid(Shape::Box, groundLy + 3.f, 6.f, .42f, mat(.85f));
        trimRow(Shape::Star, groundLy + 8.6f, 8.f, .32f, C(1), .8f);
        break;
      case MegaKind::PaperFlock:  // paper folds
        trimRow(Shape::Panel, 7.f, 10.f, .44f, C(0), 1.5f);
        trimArc(Shape::Star, 5.5f, 9.8f, 4.2f, .3f, C(1), 0,
                lp::kTau);
        break;
      case MegaKind::SkylineRing:  // skyline beacons
        trimRow(Shape::Star, 10.5f, 11.f, .36f, C(1), 1.8f);
        trimGrid(Shape::Panel, groundLy + 4.f, 10.f, .36f, C(0));
        break;
      case MegaKind::DuneSun:  // dune crest studs
        trimRow(Shape::Cone, groundLy + 3.f, 10.f, .42f, C(1), .9f);
        trimArc(Shape::Ring, 3.4f, 8.6f, 6.4f, .44f, mat(.85f), 0,
                lp::kTau);
        break;
      case MegaKind::IceSpires:  // ice facet shards
        trimRow(Shape::Cone, groundLy + 10.f, 11.f, .46f, C(1),
                1.7f);
        trimGrid(Shape::Panel, groundLy + 5.f, 9.f, .36f, C(0));
        break;
      case MegaKind::GiantCoral:  // coral polyps
        trimArc(Shape::Orb, groundLy + 11.f, 6.2f, 3.6f, .42f,
                C(1), 0, lp::kPi);
        trimRow(Shape::Cone, groundLy + 6.f, 10.f, .38f, C(2), 1.f);
        break;
      case MegaKind::DomedCity:  // dome finials
        trimRow(Shape::Cone, groundLy + 13.f, 11.f, .42f, mat(.92f),
                1.2f);
        trimGrid(Shape::Panel, groundLy + 4.f, 10.f, .36f, C(1));
        break;
      case MegaKind::MarigoldArch:  // marigold garland
        trimArc(Shape::Orb, groundLy + 7.6f, 11.f, 3.2f, .42f,
                C(0), 0, lp::kPi);
        trimRow(Shape::Panel, groundLy + 3.f, 10.f, .36f, C(1), .8f);
        break;
      case MegaKind::CasitaStack:  // roof tiles + door trim
        trimRow(Shape::Box, groundLy + 12.f, 11.f, .42f, C(2), 1.4f);
        trimGrid(Shape::Panel, groundLy + 3.5f, 10.f, .38f,
                 mat(.9f));
        break;
      case MegaKind::Sunburst:  // ray tips
        trimArc(Shape::Cone, 4.5f, 10.4f, 6.2f, .44f, mat(.92f), 0,
                lp::kTau);
        trimArc(Shape::Star, 4.5f, 7.4f, 5.f, .3f, C(1), 0,
                lp::kTau);
        break;
    }
    // -- Far detail ring (cap 90% cumulative) ---------------------
    b.budget = std::min(savedBudget,
                        before + std::max(8, target * 90 / 100));
    {
      const Shape shape = shapeFor(d.mega);
      const float ringR = w.dist * .90f;
      for (int i = 0; i < farN; ++i) {
        const float a = lp::kTau * float(i) / float(farN) +
                        d.bearing * .5f + d.rotation * t * .05f;
        const float h1 = hash(uint32_t(9300 + i * 11 + index));
        const float y = w.megaS * (.20f + .30f * h1) *
                        (.7f + .3f * worldU);
        unitPos(std::cos(a) * ringR, y, std::sin(a) * ringR,
                w.megaS * .045f * (.8f + .5f * h1),
                i % 3 == 0 ? mat(.85f) : C(i % 3), .62f, shape,
                -a + lp::kPi / 2, .18f * std::sin(t + float(i)));
      }
    }
    // -- Kind-shaped fill to target -------------------------------
    b.budget = savedBudget;
    {
      const Shape shape = shapeFor(d.mega);
      int attempts = 0;
      for (int i = 0; int(b.quads.size()) - before < target &&
                      attempts < target * 3 + 40;
           ++i, ++attempts) {
        fillUnit(int(b.quads.size()) - before, target);
        const float h1 = hash(uint32_t(9500 + i * 7 + index));
        const float h2 = hash(uint32_t(9501 + i * 7 + index));
        const float h3 = hash(uint32_t(9502 + i * 7 + index));
        const Color col = i % 3 == 0 ? mat(.55f + .35f * h3)
                                     : C(i % 3);
        // Every 4th unit is an alpha panel: fill progress is
        // guaranteed even if glow is turned right down.
        const Shape sh = i % 4 == 3 ? Shape::Panel : shape;
        if (i % 3 == 2) {  // far-ring fill, between ring units
          const float a = float(i) * 2.39996f + d.bearing;
          const float ringR = w.dist * (.86f + .08f * h2);
          unitPos(std::cos(a) * ringR,
                  w.megaS * (.16f + .42f * h3), std::sin(a) * ringR,
                  w.megaS * .038f * (.7f + .6f * h1), col, .66f, sh,
                  -a + lp::kPi / 2, .2f * std::sin(t + float(i)));
        } else {  // silhouette-ellipse fill on the mega
          const float a = float(i) * 2.39996f + d.rotation * t;
          unit(std::cos(a) * (6.5f + 4.5f * h2),
               1.f + std::sin(a) * (4.5f + 3.5f * h3),
               -2.f + 3.f * h1, .34f * (.7f + .6f * h1), col, .85f,
               sh, a, .2f * std::sin(t * 1.2f + h1 * 8.f));
        }
      }
    }
    unitAlpha = 1.f;
    detailQuads = int(b.quads.size()) - before;
  }
  // Surrounding atmosphere volume (1.9.10): the air itself is part
  // of the world event -- descriptor-kind motes/streaks/flakes in
  // EVERY azimuth at world radii (never a near-player particle
  // ball), zoned colour toward the mega bearing, chorus lift +
  // swell. Alpha is capped well under the scene cap so lyrics and
  // HUD stay clean; sizes scale with the world so they read at
  // distance and stay chamber-fit when compact.
  void worldAtmosphere(int index, const WorldFrame& w, int target) {
    const WorldDescriptor& d = worldDescriptor(index);
    const int before = int(b.quads.size());
    enum class Motion { Fall, Rise, Streak, Orbit, Drift };
    Motion motion = Motion::Drift;
    float speed = .05f;
    switch (d.atmosphere) {
      case AtmosphereKind::Petals: case AtmosphereKind::MarigoldPetals:
      case AtmosphereKind::Snow: case AtmosphereKind::Ash:
      case AtmosphereKind::Confetti: case AtmosphereKind::PaperBits:
      case AtmosphereKind::Pollen:
        motion = Motion::Fall; speed = .045f; break;
      case AtmosphereKind::Bubbles: case AtmosphereKind::Embers:
      case AtmosphereKind::Sparks: case AtmosphereKind::Plankton:
      case AtmosphereKind::StarLanterns: case AtmosphereKind::Bells:
        motion = Motion::Rise; speed = .055f; break;
      case AtmosphereKind::Rain: case AtmosphereKind::StormRain:
      case AtmosphereKind::NeonStreaks: case AtmosphereKind::Infall:
        motion = Motion::Streak; speed = .16f; break;
      case AtmosphereKind::MoonMotes: case AtmosphereKind::OrbitDust:
      case AtmosphereKind::AsteroidDust:
      case AtmosphereKind::ShardGlints:
      case AtmosphereKind::DoorSparkles:
        motion = Motion::Orbit; speed = .10f; break;
      default: break;
    }
    const bool flake = d.atmosphere == AtmosphereKind::Petals ||
        d.atmosphere == AtmosphereKind::MarigoldPetals ||
        d.atmosphere == AtmosphereKind::Confetti ||
        d.atmosphere == AtmosphereKind::PaperBits;
    const float bearingA = w.polarBearing;
    const float lift = (chorus * 2.2f + chorus01 * 1.2f) * w.f;
    int attempts = 0;
    for (int i = 0; int(b.quads.size()) - before < target &&
                    attempts < target * 4 + 40;
         ++i, ++attempts) {
      fillUnit(int(b.quads.size()) - before, target);
      const float h1 = hash(uint32_t(11100 + i * 7 + index));
      const float h2 = hash(uint32_t(11101 + i * 7 + index));
      const float h3 = hash(uint32_t(11102 + i * 7 + index));
      // Stratified azimuth (golden angle) so every direction is
      // dressed early even at Low; radius biased to the horizon.
      float a = float(i) * 2.39996f + d.bearing;
      const float r = w.dist * (.30f + .68f * std::sqrt(h2));
      const float cycle = std::fmod(
          h3 + t * speed * (0.6f + 0.8f * h1), 1.f);
      const float top = w.megaS * (1.15f + .55f * h3);
      float y = top * h3 + lift;
      switch (motion) {
        case Motion::Fall:
          y = top * (1.f - cycle) + lift;
          a += std::sin(t * 1.3f + h1 * 9.f) * .05f;
          break;
        case Motion::Rise:
          y = top * cycle + lift;
          a += std::sin(t * 1.1f + h1 * 7.f) * .04f;
          break;
        case Motion::Orbit:
          a += t * speed * (0.5f + h2) * (d.rotation < 0 ? -1.f : 1.f);
          y = top * (.25f + .6f * h3) +
              std::sin(t + h1 * 6.f) * w.megaS * .04f + lift;
          break;
        case Motion::Streak:
          y = top * (1.f - std::fmod(cycle * 3.f, 1.f)) + lift;
          break;
        case Motion::Drift:
          a += t * .03f;
          y = top * (.15f + .7f * h3) + lift;
          break;
      }
      const float x = std::cos(a) * r, z = std::sin(a) * r;
      const float zone = .62f + .38f * std::max(
          0.f, std::cos(a - bearingA));
      const float wrapFade =
          motion == Motion::Fall || motion == Motion::Rise
              ? cycleFade01(cycle)
              : motion == Motion::Streak
                    ? cycleFade01(std::fmod(cycle * 3.f, 1.f))
                    : 1.f;
      const float tw = std::min(.95f, (.28f + .62f * std::abs(
          std::sin(t * 2.1f + h1 * 23.f))) * w.alphaMul * zone *
          (.75f + .45f * chorus) * wrapFade *
          compactNearFade01(r, compact01));
      const Color col = (i % 5 == 4)
          ? materialMat(d.accent, .85f) : C(i % 3);
      const float sz = w.megaS * (.016f + .020f * h3) *
                       (1.f + .35f * beat + .30f * chorus);
      if (motion == Motion::Streak) {
        const float len = w.megaS * (.05f + .06f * h3);
        if (d.atmosphere == AtmosphereKind::Infall)
          lineFade(x, y, z, x * .86f, y + len * .4f, z * .86f,
                   sz * .5f, col, tw * .8f, tw * .1f);
        else if (d.atmosphere == AtmosphereKind::NeonStreaks)
          lineFade(x, y, z, x - std::sin(a) * len, y,
                   z + std::cos(a) * len, sz * .5f, col,
                   tw * .1f, tw * .85f);
        else
          lineFade(x, y, z, x + len * .12f, y + len, z, sz * .45f,
                   col, tw * .7f, tw * .1f);
      } else if (flake) {
        box(x, y, z, sz * 2.4f, sz * .5f, sz * 1.8f, col,
            tw * .9f, t * 1.7f + h1 * 9.f, t + h2 * 7.f, 0, true);
      } else if (i % 7 == 3) {
        // Beta2 shaped atmosphere: same 12% share, but every 7th
        // unit is a shaped form (star / orb / shard / panel at
        // Low) instead of a plain mote, so the air reads as
        // material, not dust. Same positions/alphas as motes.
        if (tier == 0)
          panel(x, y, z, sz * 2.2f, sz * 2.8f, col, tw * .8f,
                -a + lp::kPi / 2, true);
        else if (i % 14 == 3)
          starCross(x, y, z, sz * 2.6f, col, tw * .85f);
        else if (motion == Motion::Rise)
          b.sphere(at(x, y, z), {}, sz * 1.5f, 6, 3, col,
                   alpha * tw * .9f, true);
        else
          coneS(x, y, z, sz * 1.3f, sz * 3.6f, col, tw * .85f, 6,
                .3f * std::sin(t * 1.4f + h1 * 9.f), true);
      } else if (i % 11 == 1) {
        layeredMote(x, y, z, sz * 1.6f, col, tw * .85f);
      } else {
        mote(x, y, z, sz, col, tw * .8f);
      }
    }
    unitAlpha = 1.f;
    atmosphereQuads = int(b.quads.size()) - before;
  }
  // World entry (1.9.10 Beta2): sublayer targets sky 22 / mega
  // 35 / detail 14 / ground 17 / atmosphere 12 of the SAME world
  // target (Low 30/32/12/14/12, sky rises so the dome fits),
  // each hard-capped so no sublayer starves the others and the
  // detail layer is guaranteed its share; signatureQuads mirrors
  // worldQuads for diagnostics.
  void luxuryWorldTransform(int index, int worldTarget) {
    signatureKind = index;
    const WorldFrame w = worldFrame(index);
    const int before = int(b.quads.size());
    const int skyTarget = worldTarget *
        (tier == 0 ? 30 : 22) / 100;
    const int megaTarget = worldTarget *
        (tier == 0 ? 32 : 35) / 100;
    const int detailTarget = worldTarget *
        (tier == 0 ? 12 : 14) / 100;
    const int groundTarget = worldTarget *
        (tier == 0 ? 14 : 17) / 100;
    const int atmoTarget = std::max(
        0, worldTarget - skyTarget - megaTarget - detailTarget -
               groundTarget);
    const int savedBudget = b.budget;
    b.budget = before + skyTarget;
    skyTransform(index, w, skyTarget);
    b.budget = int(b.quads.size()) + megaTarget;
    megaStructure(index, w, megaTarget);
    // Beta10 budget underfill reallocation: quads sky/mega did not
    // spend move to detail (capped at 16% of the world target so
    // shares stay in their bands), and quads detail/ground did not
    // spend move to atmosphere (same 16% cap). Total never exceeds
    // worldTarget; any remainder stays unspent headroom.
    const int spentSM = int(b.quads.size()) - before;
    const int detailExtra = std::clamp(
        skyTarget + megaTarget - spentSM, 0,
        std::max(0, worldTarget * 16 / 100 - detailTarget));
    const int detailEff = detailTarget + detailExtra;
    b.budget = int(b.quads.size()) + detailEff;
    worldDetail(index, w, detailEff);
    b.budget = int(b.quads.size()) + groundTarget;
    groundTransform(index, w, groundTarget);
    const int spentAll = int(b.quads.size()) - before;
    const int atmoExtra = std::clamp(
        worldTarget - atmoTarget - spentAll, 0,
        std::max(0, worldTarget * 16 / 100 - atmoTarget));
    const int atmoEff = atmoTarget + atmoExtra;
    b.budget = int(b.quads.size()) + atmoEff;
    worldAtmosphere(index, w, atmoEff);
    b.budget = savedBudget;
    worldQuads = int(b.quads.size()) - before;
    signatureQuads = worldQuads;
  }
  // Surrounding particle volume: full cylinder around the player
  // at world radius (domainR is the world sky radius in 1.9.10),
  // no elliptical compression, sizes scaled to read at distance.
  void domainParticles(int index) {
    const int base = lp::segmentsFor(tier, 16, 36, 64, 110);
    int want = int(float(base) * float(set.particleDensity) / 100.f *
                   (.55f + .45f * phase) * compact);
    want = std::min(want, b.remaining());
    const MotifGroup group = motifGroup(index);  // hoisted classifier
    const float Rp = worldRadius * .72f;
    const float height = std::min(30.f, worldRadius * .42f);
    const float pScale = std::clamp(worldRadius / 21.f, 1.f, 3.4f);
    for (int i = 0; i < want; ++i) {
      const float h1 = hash(uint32_t(5200 + i * 4));
      const float h2 = hash(uint32_t(5201 + i * 4));
      const float h3 = hash(uint32_t(5202 + i * 4));
      const float cycle = std::fmod(h3 + t * .04f * (.6f + .8f * h1), 1.f);
      const float a = float(i) * 2.39996f + h1 * .4f + t * .05f;
      const float r = Rp * (.22f + .78f * std::sqrt(h2));  // face-clear
      float y = .3f + height * cycle;
      float alpha = .55f * cycleFade01(cycle) *
                    compactNearFade01(r, compact01);
      switch (group) {
        case MotifGroup::Piano: y = .3f + height * (1.f - cycle); break;
        case MotifGroup::Sky:
          y = .3f + height * h3;
          alpha = (.35f + .6f * std::abs(std::sin(t * 2.2f + h1 * 20.f))) *
                  compactNearFade01(r, compact01);
          break;
        default: break;
      }
      const float lift = chorus * .7f + chorus01 * .3f;
      const float px = std::cos(a) * r, pz = std::sin(a) * r;
      if (i % 7 == 0)
        layeredMote(px, y + lift, pz,
                    .09f * pScale * (1.f + .3f * beat), materialMat(i, .7f), alpha);
      else
        mote(px, y + lift, pz,
             .07f * pScale * (.7f + .6f * h2) * (1.f + .3f * beat + .2f * treble),
             C(i & 1 ? 1 : 0),
             alpha);
    }
  }
};

inline void buildScene(Ctx& c, int index) {
  const float beat = c.beat, t = c.t;
  switch (index) {
    case 0: {  // Moonlight Piano: grand piano under a huge moon + lake sheen
      c.sphereTerm(3.2f, 4.6f, 6.f, 2.4f, c.C(1), c.C(3), .98f,
                   .62f + .38f * std::sin(t * .07f));  // real moon phase
      c.disc(3.2f, 4.6f, 6.6f, 3.4f, c.C(0), .28f, 0.f);
      c.piano(0, -1.6f, 0, 4.6f, 0.35f);
      c.ringFlat(0, -1.75f, 0, 3.4f, 3.7f, c.C(0), .5f + .4f * beat);
      c.ringFlat(0, -1.75f, 0, 4.6f, 4.8f, c.C(2), .35f);
      c.stars(lp::segmentsFor(c.tier, 10, 18, 28, 40), 13.f, 2.f, .09f);
      c.particles(Ctx::ParticleMode::Sparkle, 6.f, 6.f, .07f, 0, 1);
      break;
    }
    case 1: {  // Sakura Piano: piano among blossom trees, falling petals
      c.piano(0, -1.6f, 0, 4.4f, -0.3f);
      c.tree(-4.6f, -1.7f, 1.5f, 6.5f, c.C(0));
      c.tree(4.8f, -1.7f, 2.5f, 7.5f, c.C(1));
      c.tree(-6.5f, -1.7f, 4.5f, 5.5f, c.C(0), .85f);
      c.ringFlat(0, -1.75f, 0, 3.2f, 3.45f, c.C(0), .55f);
      c.particles(Ctx::ParticleMode::Fall, 7.f, 8.f, .11f, 0, 1, .8f);
      break;
    }
    case 2: {  // Wedding Aisle: column aisle, arch, petal path toward player
      for (int i = 0; i < 4; ++i) {
        const float z = 4.5f - float(i) * 3.2f;
        c.column(-3.4f, -2.f, z, 5.2f, .30f, c.C(1));
        c.column(3.4f, -2.f, z, 5.2f, .30f, c.C(1));
        c.sphereS(-3.4f, 3.6f, z, .42f, c.C(2), .95f, true);
        c.sphereS(3.4f, 3.6f, z, .42f, c.C(2), .95f, true);
      }
      c.ringFace(0, 2.2f, 5.2f, 3.1f, 3.45f, c.C(0), .9f, 0, lp::kPi, lp::kPi);
      c.box(0, -2.05f, -0.5f, 2.2f, .12f, 13.f, c.C(1), .9f);
      for (int i = 0; i < 7; ++i)
        c.mote((c.hash(uint32_t(i)) - .5f) * 1.8f, -1.9f,
               4.5f - float(i) * 1.7f, .16f, c.C(2), .8f);
      c.disc(0, 3.4f, 6.5f, 1.5f, c.C(0), .5f, 0.f);
      c.particles(Ctx::ParticleMode::Fall, 5.f, 7.f, .09f, 1, 2, .6f);
      break;
    }
    case 3: {  // Event Horizon: black sphere, tilted accretion disc, jets
      const float pulse = 1.f + .10f * beat;
      c.sphere(0, 0, 0, 1.55f * pulse, c.C(3), 1.f, true);
      c.ringFace(0, 0, -.2f, 1.62f, 1.78f, c.C(1), .95f);
      c.ringFlat(0, 0, 0, 1.9f, 3.6f, c.C(0), .85f, .42f, .18f);
      c.ringFlat(0, 0, 0, 3.7f, 4.6f, c.C(2), .45f, .42f, .18f);
      c.lineFade(0, 1.4f, 0, 0, 5.2f, 0, .16f, c.C(1), .8f, 0.f);
      c.lineFade(0, -1.4f, 0, 0, -5.2f, 0, .16f, c.C(1), .8f, 0.f);
      c.stars(lp::segmentsFor(c.tier, 12, 22, 34, 48), 15.f, -2.f, .09f);
      c.particles(Ctx::ParticleMode::Orbit, 5.2f, 2.4f, .08f, 0, 1, 1.6f);
      break;
    }
    case 4: {  // Storm Deck: ship hull, sails, waves, lightning
      const float roll = std::sin(t * .8f) * .07f;
      // Lathe hull (bowl profile stretched along the ship's length).
      c.latheAt(0, -2.3f, 0,
                {{.25f,0},{1.45f,.55f},{1.78f,1.25f},{1.62f,1.95f}},
                c.segS, c.C(2), 1.f, false, 0, 0, 0, 2.6f, 1.f);
      c.line(-4.4f, -.45f, -1.55f, 4.4f, -.45f, -1.55f, .1f, c.goldMat(),
             .85f);
      c.box(0, -.1f, 0, 8.2f, .3f, 3.0f, c.C(2), 1.f, 0, 0, roll);
      c.cyl(-1.4f, 2.6f, 0, .14f, 6.4f, c.C(3));
      c.cyl(2.4f, 2.0f, 0, .11f, 5.0f, c.C(3));
      const float billow = .5f + .5f * std::sin(t * 1.4f);
      // Curved sails: vertical gradient strips bulging with the wind.
      auto sail = [&](float x0, float x1, float yTop, float yBot,
                      float bulge, Color col) {
        const int strips = lp::segmentsFor(c.tier, 2, 3, 4, 5);
        for (int i = 0; i < strips; ++i) {
          const float u0 = float(i) / float(strips);
          const float u1 = float(i + 1) / float(strips);
          auto pt = [&](float u, float y) {
            return Vec{x0 + (x1 - x0) * u, y,
                       -bulge * std::sin(u * lp::kPi)};
          };
          c.gradQuadLocal(pt(u0, yBot), pt(u1, yBot), pt(u1, yTop),
                          pt(u0, yTop), col, c.C(1), .88f, .97f, 2);
        }
      };
      sail(-3.5f, .7f, 4.9f, 1.7f, billow, c.C(1));
      sail(.9f, 3.9f, 4.0f, 1.3f, billow * .8f, c.C(0));
      c.tri(-1.4f, 5.9f, 0, .1f, 5.55f, 0, -1.4f, 5.2f, 0, c.C(0), 1.f, true);
      for (int i = 0; i < 5; ++i) {
        const float z = -4.f + float(i) * 2.1f;
        const float y = -2.12f + std::sin(t * 1.8f + float(i) * 1.3f) * .16f;  // waves lap the hull base, never below floor
        c.ringFlat(0, y, z, 3.6f, 4.1f, c.C(0), .5f);
      }
      const float flash = std::fmod(t, 4.7f) < .14f ? 1.f : 0.f;
      if (flash > 0)
        c.lineFade(-5.f, 7.f, 4.f, -3.8f, 2.5f, 4.f, .14f, c.C(1), 1.f, .2f);
      c.particles(Ctx::ParticleMode::Rain, 8.f, 9.f, .06f, 1, 0, 1.4f);
      break;
    }
    case 5: {  // Rising Tide: layered wave walls + foam crests + buoy light
      for (int layer = 0; layer < 4; ++layer) {
        const float z = 5.f - float(layer) * 2.4f;
        const float baseY = -2.6f + float(layer) * .55f;
        const int n = lp::segmentsFor(c.tier, 9, 13, 19, 25);
        auto crest = [&](float x) {
          return baseY + 1.5f + std::sin(t * 1.2f + x * .55f +
                                         float(layer) * 1.7f) *
                                    (.45f + .5f * beat);
        };
        for (int i = 0; i + 1 < n; ++i) {
          const float x0 = -8.5f + 17.f * float(i) / float(n - 1);
          const float x1 = -8.5f + 17.f * float(i + 1) / float(n - 1);
          c.b.quad(c.P(x0, baseY - 1.2f, z), c.P(x1, baseY - 1.2f, z),
                   c.P(x1, crest(x1), z), c.P(x0, crest(x0), z),
                   c.C(layer % 2 ? 2 : 0), c.alpha * .88f, false, true);
          if (i % 2 == 0)
            c.mote(x0, crest(x0) + .12f, z - .3f, .17f, c.C(1), .85f);
        }
      }
      c.disc(4.5f, 4.8f, 7.f, 1.3f, c.C(1), .55f, 0.f);
      c.particles(Ctx::ParticleMode::Rise, 7.f, 6.f, .08f, 1, 0, .9f);
      break;
    }
    case 6: {  // Lunar Orbit: moon, orbiting satellite ring, craters
      c.sphereTerm(0, 0, 0, 2.5f, c.C(0), c.C(3), 1.f,
                   .55f + .45f * std::sin(t * .09f + 1.f));
      c.sphereS(-.9f, .7f, -2.15f, .5f, c.C(3), .55f);
      c.sphereS(.8f, -.6f, -2.3f, .38f, c.C(3), .5f);
      c.sphereS(.3f, 1.2f, -2.2f, .3f, c.C(3), .45f);
      c.ringFlat(0, 0, 0, 3.6f, 3.85f, c.C(1), .8f, .5f, .25f);
      const float oa = t * .55f;
      const float ox = std::cos(oa) * 3.7f, oz = std::sin(oa) * 3.7f;
      c.box(ox, std::sin(oa) * 1.4f, oz, .55f, .4f, .4f, c.C(1), 1.f, oa);
      c.panel(ox - .75f, std::sin(oa) * 1.4f, oz, .9f, .5f, c.C(2), .95f, oa,
              true);
      c.panel(ox + .75f, std::sin(oa) * 1.4f, oz, .9f, .5f, c.C(2), .95f, oa,
              true);
      c.stars(lp::segmentsFor(c.tier, 12, 22, 34, 48), 15.f, -3.f, .09f);
      c.particles(Ctx::ParticleMode::Orbit, 5.5f, 3.f, .07f, 1, 0, .8f);
      break;
    }
    case 7: {  // Planet Drift: banded planet, wide ring, small moon
      const Color alt = c.C(2);
      c.sphereTerm(0, 0, 0, 2.7f, c.C(0), c.C(3), 1.f, .82f, &alt);
      c.ringFlat(0, 0, 0, 3.5f, 5.4f, c.C(2), .75f, .38f, -.15f);
      c.ringFlat(0, 0, 0, 5.5f, 6.1f, c.C(1), .4f, .38f, -.15f);
      const float ma = t * .3f + 2.f;
      c.sphereS(std::cos(ma) * 7.f, 1.8f + std::sin(t * .5f) * .4f,
                std::sin(ma) * 3.5f, .7f, c.C(1));
      c.stars(lp::segmentsFor(c.tier, 12, 22, 34, 48), 16.f, -3.f, .09f);
      c.particles(Ctx::ParticleMode::Sparkle, 8.f, 6.f, .07f, 1, 2);
      break;
    }
    case 8: {  // Opera Stage: proscenium, curtains, masks, footlights
      c.box(0, -2.2f, 0, 11.f, .5f, 5.f, c.C(3));
      c.column(-5.2f, -2.f, -.5f, 7.5f, .42f, c.C(1));
      c.column(5.2f, -2.f, -.5f, 7.5f, .42f, c.C(1));
      c.box(0, 5.9f, -.5f, 11.6f, 1.0f, 1.2f, c.C(1));
      for (int side = -1; side <= 1; side += 2)
        for (int i = 0; i < 4; ++i) {
          const float sway = std::sin(t * 1.1f + float(i)) * .12f * (1 + beat);
          c.gradPanel(float(side) * (4.55f - float(i) * .38f), 2.2f,
                      -.2f + sway, .75f, 6.6f, c.C(0), .98f, .5f,
                      float(side) * .18f);  // curtain fold gradient
        }
      c.sphereS(-1.1f, 1.6f, .6f, .85f, c.C(2));   // comedy mask
      c.sphereS(1.1f, 1.6f, .6f, .85f, c.C(1));    // tragedy mask
      c.mote(-1.35f, 1.85f, -.25f, .12f, c.C(3), .95f);
      c.mote(-.85f, 1.85f, -.25f, .12f, c.C(3), .95f);
      c.mote(1.1f, 1.1f, -.25f, .14f, c.C(3), .95f);
      for (int i = 0; i < 7; ++i) {
        c.mote(-4.5f + float(i) * 1.5f, -1.75f, -2.2f, .22f, c.goldMat(.9f),
               .95f);
        if (c.tier >= 2)
          c.sphereS(-4.5f + float(i) * 1.5f, -1.75f, -2.2f, .20f, c.C(1),
                    .95f, true);
      }
      c.particles(Ctx::ParticleMode::Sparkle, 5.f, 6.f, .07f, 1, 2);
      break;
    }
    case 9: {  // Sketch World: white line-art house, sun, figure, pencil
      const float w = .09f;
      auto L = [&](float x1,float y1,float x2,float y2, Color col, float a=1){
        c.line(x1,y1,0,x2,y2,0,w,col,a); };
      // House outline with jittered double-stroke (hand-drawn feel).
      for (int pass = 0; pass < 2; ++pass) {
        const float j = pass ? .07f : 0.f;
        const float a = pass ? .45f : .95f;
        L(-3.4f+j,-2.f, -3.4f+j,1.2f, c.C(0), a);
        L(1.4f+j,-2.f, 1.4f+j,1.2f, c.C(0), a);
        L(-3.9f+j,1.2f, -1.f+j,3.4f, c.C(0), a);
        L(-1.f+j,3.4f, 1.9f+j,1.2f, c.C(0), a);
        L(-3.4f+j,-2.f, 1.4f+j,-2.f, c.C(0), a);
        L(-1.6f+j,-2.f, -1.6f+j,-.2f, c.C(2), a);   // door
        L(-.4f+j,-2.f, -.4f+j,-.2f, c.C(2), a);
        L(-1.6f+j,-.2f, -.4f+j,-.2f, c.C(2), a);
      }
      c.ringFace(3.8f, 3.2f, 0, .75f, .88f, c.C(0), .95f);
      for (int i = 0; i < 8; ++i) {
        const float a = lp::kTau * float(i) / 8.f + t * .15f;
        L(3.8f + std::cos(a) * 1.05f, 3.2f + std::sin(a) * 1.05f,
          3.8f + std::cos(a) * 1.45f, 3.2f + std::sin(a) * 1.45f, c.C(0), .9f);
      }
      // Stick figure waving on the beat.
      const float wave = std::sin(t * 3.f) * .5f * (0.4f + beat);
      c.ringFace(3.6f, .6f, 0, .34f, .44f, c.C(0), .95f);
      L(3.6f,.15f, 3.6f,-1.1f, c.C(0));
      L(3.6f,-1.1f, 3.0f,-2.f, c.C(0)); L(3.6f,-1.1f, 4.2f,-2.f, c.C(0));
      L(3.6f,-.2f, 2.9f,-.8f, c.C(0));
      L(3.6f,-.2f, 4.3f, .3f + wave, c.C(2));
      L(-6.f,-2.f, 6.f,-2.f, c.C(3), .8f);
      c.particles(Ctx::ParticleMode::Sparkle, 6.f, 6.f, .06f, 0, 2);
      break;
    }
    case 10: {  // Neon Highway: road to a synthwave sun, neon pillars
      c.disc(0, 3.4f, 9.f, 3.0f, c.C(0), .9f, .3f);
      for (int i = 0; i < 4; ++i)
        c.box(0, 1.5f + float(i) * .8f, 8.8f, 6.4f, .22f, .1f, c.C(3), .9f);
      c.box(0, -2.3f, 1.f, 7.f, .18f, 16.f, c.C(3));
      for (int i = 0; i < 6; ++i) {
        const float z = 7.f - float(i) * 2.8f;
        const float flow = std::fmod(t * 6.f, 2.8f);
        c.box(0, -2.15f, z - flow + 2.8f, .35f, .1f, 1.5f, c.C(1), 1.f, 0, 0,
              0, true);
        c.box(-3.6f, .4f, z, .22f, 5.2f, .22f, c.C(i % 2 ? 0 : 2), 1.f, 0, 0,
              0, true);
        c.box(3.6f, .4f, z, .22f, 5.2f, .22f, c.C(i % 2 ? 2 : 0), 1.f, 0, 0,
              0, true);
      }
      c.line(-3.5f, -2.1f, -7.f, -3.5f, -2.1f, 9.f, .14f, c.C(0), .95f);
      c.line(3.5f, -2.1f, -7.f, 3.5f, -2.1f, 9.f, .14f, c.C(1), .95f);
      c.particles(Ctx::ParticleMode::Sparkle, 7.f, 7.f, .07f, 0, 1);
      break;
    }
    case 11: {  // Disco Orbit: faceted mirror ball, beams, dance rings
      const Color alt = c.C(1);
      const float spin = t * .7f;
      Transform ball = c.at(0, 1.2f + c.bob(1.2f, .25f), 0, spin);
      // Finer facets by tier + terminator shading across the mirror ball.
      c.b.sphereTerminator(ball, {}, 1.9f,
                           lp::segmentsFor(c.tier, 16, 24, 36, 48),
                           lp::segmentsFor(c.tier, 8, 12, 16, 20), c.C(0),
                           c.C(3), c.alpha, 1.f, &alt);
      c.line(0, 7.f, 0, 0, 3.2f, 0, .06f, c.C(0), .7f);
      for (int i = 0; i < 6; ++i) {
        const float a = lp::kTau * float(i) / 6.f + t * .9f;
        c.lineFade(0, 1.2f, 0, std::cos(a) * 7.f, -2.6f, std::sin(a) * 4.f,
                   .10f, c.C(i % 3), .55f + .4f * beat, 0.f);
      }
      c.ringFlat(0, -2.7f, 0, 3.2f, 3.5f, c.C(1), .6f + .4f * beat);
      c.ringFlat(0, -2.7f, 0, 4.6f, 4.85f, c.C(2), .5f);
      c.particles(Ctx::ParticleMode::Sparkle, 7.f, 7.f, .09f, 0, 1);
      break;
    }
    case 12: {  // Golden Carousel: canopy, pole, rotating horses, bulbs
      c.cone(0, 4.4f, 0, 4.6f, 2.2f, c.C(1));
      c.sphereS(0, 5.8f, 0, .45f, c.C(0), 1.f, true);
      c.cyl(0, 1.2f, 0, .35f, 6.4f, c.C(0));
      c.cyl(0, -2.1f, 0, 4.3f, .5f, c.C(3));
      const int horses = lp::segmentsFor(c.tier, 3, 5, 7, 8);
      // Extruded horse silhouette (body, neck, head, legs, tail).
      static const std::vector<std::array<float, 2>> kHorse{
          {-.78f,.28f},{-.55f,.40f},{.12f,.44f},{.42f,.78f},{.70f,.92f},
          {.88f,.74f},{.64f,.50f},{.56f,.12f},{.64f,-.58f},{.46f,-.58f},
          {.34f,-.04f},{-.24f,-.04f},{-.36f,-.58f},{-.54f,-.58f},
          {-.50f,.06f},{-.88f,-.28f},{-.90f,.12f}};
      for (int i = 0; i < horses; ++i) {
        const float a = lp::kTau * float(i) / float(horses) + t * .55f;
        const float x = std::cos(a) * 3.3f, z = std::sin(a) * 3.3f;
        const float y = -.4f + std::sin(t * 2.2f + float(i) * 1.7f) * .45f;
        c.line(x, 3.4f, z, x, y + .5f, z, .07f, c.C(2), .8f);
        c.extrudeAt(x, y, z, kHorse, .34f, c.C(i % 2 ? 2 : 0), 1.f,
                    -a - lp::kPi / 2);
        c.bevel(x, y + .48f, z, .55f, .18f, .5f, .05f, c.goldMat(), .95f,
                -a - lp::kPi / 2, true);  // saddle
      }
      for (int i = 0; i < 10; ++i) {
        const float a = lp::kTau * float(i) / 10.f;
        c.sphereS(std::cos(a) * 4.45f, 3.45f, std::sin(a) * 4.45f, .17f,
                  c.C(2), .95f, true);
      }
      c.particles(Ctx::ParticleMode::Sparkle, 6.f, 6.f, .07f, 0, 2);
      break;
    }
    case 13: {  // Midnight Mirror: ring of tall mirrors around the player
      const int n = lp::segmentsFor(c.tier, 6, 8, 10, 12);
      for (int i = 0; i < n; ++i) {
        const float a = lp::kTau * float(i) / float(n) + t * .06f;
        const float x = std::cos(a) * 13.f, z = std::sin(a) * 13.f;
        const float tilt = std::sin(t * .7f + float(i) * 1.3f) * .08f;
        c.panel(std::cos(a) * 12.8f, 2.2f, std::sin(a) * 12.8f, 2.7f, 6.8f,
                c.silverMat(.9f), .55f + .25f * beat, -a + lp::kPi / 2, true);
        c.bevel(x, 2.2f, z, 3.0f, 7.2f, .14f, .06f, c.C(3), .9f,
                -a + lp::kPi / 2);
        (void)tilt;
        c.mote(x, 6.1f, z, .16f, c.C(2), .9f);
      }
      c.ringFlat(0, -1.4f, 0, 9.4f, 9.7f, c.C(0), .55f);
      c.disc(0, 6.5f, 6.f, 1.1f, c.C(1), .7f, .2f);
      c.particles(Ctx::ParticleMode::Sparkle, 7.f, 6.f, .07f, 0, 1);
      break;
    }
    case 14: {  // Bloom Field: flower field ringing the player, sun
      const int n = lp::segmentsFor(c.tier, 14, 24, 36, 48);
      for (int i = 0; i < n; ++i) {
        const float h1 = c.hash(uint32_t(i * 3)), h2 = c.hash(uint32_t(i * 3 + 1));
        const float a = h1 * lp::kTau;
        const float r = 6.f + h2 * 12.f;  // bloom ring 6..18 blocks
        const float x = std::cos(a) * r, z = std::sin(a) * r;
        const float h = .9f + h2 * 1.1f + beat * .25f;
        const float sway = std::sin(t * 1.6f + h1 * 12.f) * .16f;
        c.line(x, -0.4f, z, x + sway, -0.4f + h, z, .07f, c.C(2), .95f);
        for (int p = 0; p < 5; ++p) {
          const float pa = lp::kTau * float(p) / 5.f + t * .4f;
          c.mote(x + sway + std::cos(pa) * .30f, -0.4f + h + std::sin(pa) * .30f,
                 z, .17f, c.C(i % 2 ? 0 : 1), .95f);
        }
        c.mote(x + sway, -0.4f + h, z, .15f, c.C(1), 1.f);
      }
      c.disc(6.f, 6.f, 9.f, 1.6f, c.C(1), .8f, .15f);
      c.particles(Ctx::ParticleMode::Fall, 8.f, 6.f, .09f, 0, 1, .7f);
      break;
    }
    case 15: {  // Starlight Dance: tiled floor, string lights, moon
      for (int ix = -3; ix <= 3; ++ix)
        for (int iz = 0; iz < 4; ++iz) {
          const float lift = beat * .12f *
              ((ix + iz) % 2 ? 1.f : .3f);
          c.box(float(ix) * 1.55f, -2.3f + lift, 3.5f - float(iz) * 1.55f,
                1.45f, .16f, 1.45f, c.C((ix + iz) & 1 ? 0 : 3), .92f, 0, 0, 0,
                beat > .35f && ((ix + iz) & 1));
        }
      for (int row = 0; row < 3; ++row) {
        const float z = 3.f - float(row) * 2.6f;
        for (int i = 0; i < 9; ++i) {
          const float x = -5.6f + float(i) * 1.4f;
          const float sag = std::sin(float(i) / 8.f * lp::kPi) * -.7f;
          c.mote(x, 3.6f + sag, z, .15f, c.C(i % 2 ? 1 : 2), .95f);
          if (i < 8)
            c.line(x, 3.6f + sag, z, x + 1.4f,
                   3.6f + std::sin(float(i + 1) / 8.f * lp::kPi) * -.7f, z,
                   .035f, c.C(3), .8f);
        }
      }
      c.disc(-4.8f, 5.2f, 7.f, 1.2f, c.C(1), .85f, .2f);
      c.stars(lp::segmentsFor(c.tier, 10, 18, 28, 40), 13.f, 1.f, .08f);
      c.particles(Ctx::ParticleMode::Sparkle, 6.f, 5.f, .07f, 1, 2);
      break;
    }
    case 16: {  // Rainy Piano: piano under a cloud, rain, puddle rings
      c.piano(0, -1.7f, 0, 4.4f, 0.25f);
      c.sphere(-1.6f, 4.3f, 1.f, 1.7f, c.C(3), .92f);
      c.sphere(.4f, 4.7f, 1.f, 2.1f, c.C(3), .92f);
      c.sphere(2.3f, 4.3f, 1.f, 1.5f, c.C(2), .9f);
      for (int i = 0; i < 4; ++i) {
        const float ph = std::fmod(t * .8f + float(i) * .27f, 1.f);
        c.ringFlat(-3.5f + float(i) * 2.3f, -1.85f, -1.5f + float(i % 2),
                   .3f + ph * 1.1f, .42f + ph * 1.1f, c.C(1),
                   .7f * (1.f - ph));
      }
      c.particles(Ctx::ParticleMode::Rain, 7.f, 8.f, .055f, 1, 0, 1.2f);
      break;
    }
    case 17: {  // Fallen Kingdom: ruined castle, broken crown, banners
      c.box(0, .4f, 3.f, 5.5f, 5.2f, 2.2f, c.C(0));
      c.latheAt(-4.4f, -2.3f, 3.f,
                {{1.7f,0},{1.35f,2.5f},{1.5f,5.5f},{1.8f,7.f}}, c.segS, c.C(0));
      c.latheAt(4.4f, -2.3f, 3.f,
                {{1.7f,0},{1.35f,2.2f},{1.5f,4.6f},{1.75f,6.f}}, c.segS, c.C(0));
      c.cone(-4.4f, 5.9f, 3.f, 1.9f, 2.4f, c.C(2));
      c.cone(4.4f, 4.6f, 3.f, 1.9f, 1.6f, c.C(2), .9f, .35f);  // broken spire
      for (int i = 0; i < 5; ++i)
        c.box(-2.4f + float(i) * 1.2f, 3.3f, 1.95f, .8f, .7f, .3f, c.C(0));
      c.panel(0, .8f, 1.85f, 1.5f, 2.6f, c.C(3), .95f);        // gate shadow
      c.panel(-2.6f, 1.8f, 1.85f, .8f, 2.2f, c.C(2), .95f);    // banner
      c.panel(2.6f, 1.8f, 1.85f, .8f, 2.2f, c.C(2), .95f);
      // Tilted crown hovering over the keep, sinking on the beat.
      const float cy = 6.3f - beat * .35f + c.bob(.7f, .18f);
      c.ringFlat(0, cy, 3.f, 1.15f, 1.45f, c.C(1), .95f, .22f, .3f);
      for (int i = 0; i < 5; ++i) {
        const float a = lp::kTau * float(i) / 5.f;
        c.cone(std::cos(a) * 1.3f, cy + .55f, 3.f + std::sin(a) * 1.3f, .26f,
               1.0f, c.C(1), 1.f, .3f, true);
      }
      c.particles(Ctx::ParticleMode::Ember, 7.f, 7.f, .07f, 1, 2, .6f);
      break;
    }
    case 18: {  // Star Vault: dome arcs over the player + dense stars
      const int arcs = lp::segmentsFor(c.tier, 4, 6, 8, 10);
      for (int i = 0; i < arcs; ++i) {
        const float a = lp::kTau * float(i) / float(arcs);
        const float dx = std::cos(a), dz = std::sin(a);
        const int steps = 7;
        for (int s = 0; s < steps; ++s) {
          const float e0 = lp::kPi * float(s) / float(steps);
          const float e1 = lp::kPi * float(s + 1) / float(steps);
          c.line(dx * std::cos(e0) * 18.f, std::sin(e0) * 11.f,
                 dz * std::cos(e0) * 18.f, dx * std::cos(e1) * 18.f,
                 std::sin(e1) * 11.f, dz * std::cos(e1) * 18.f, .07f,
                 c.C(i % 2 ? 2 : 0), .55f + .35f * beat);
        }
      }
      c.ringFlat(0, 10.6f, 0, 2.2f, 2.5f, c.C(1), .8f);
      c.stars(lp::segmentsFor(c.tier, 22, 40, 64, 92), 20.f, 0.f, .10f);
      c.particles(Ctx::ParticleMode::Sparkle, 9.f, 8.f, .08f, 1, 0);
      break;
    }
    case 19: {  // Ember Heart: beating heart, ember ring, cracks of light
      const float pulse = 1.f + .16f * beat;
      std::vector<std::array<float, 2>> heart;
      for (int i = 0; i < 16; ++i) {
        const float u = lp::kTau * float(i) / 16.f;
        const float sx = std::sin(u);
        heart.push_back({16.f * sx * sx * sx * .135f * pulse,
                         (13.f * std::cos(u) - 5.f * std::cos(2 * u) -
                          2.f * std::cos(3 * u) - std::cos(4 * u)) *
                             .135f * pulse});
      }
      c.extrudeAt(0, .55f, 0, heart, 1.15f, c.C(0), 1.f);
      c.extrudeAt(0, .55f, -.62f, heart, .18f, c.C(1), .55f, 0, true);
      c.lineFade(-.7f, 1.5f, -1.15f, -.1f, .3f, -1.3f, .10f, c.C(1),
                 .9f, .3f);
      c.lineFade(.8f, 1.7f, -1.1f, .25f, .5f, -1.3f, .10f, c.C(1), .9f, .3f);
      c.ringFace(0, .6f, .8f, 3.0f, 3.22f, c.C(1), .45f + .5f * beat, t * .2f);
      c.particles(Ctx::ParticleMode::Ember, 5.5f, 7.f, .09f, 1, 0, 1.1f);
      break;
    }
    case 20: {  // Pain Forge: anvil, hammer strikes, flame cone, sparks
      c.box(0, -1.9f, 0, 3.4f, .7f, 2.2f, c.C(3));
      c.box(0, -1.15f, 0, 1.1f, .9f, 1.1f, c.C(2));
      c.bevel(0, -.45f, 0, 3.6f, .55f, 1.3f, .14f, c.silverMat(.55f));
      c.cone(2.45f, -.45f, 0, .42f, 1.5f, c.C(2), 1.f, -lp::kPi / 2);
      const float swing = std::pow(std::max(0.f, std::sin(t * 2.4f)), 3.f);
      const float hy = 1.6f - swing * 1.55f;
      c.box(-.4f, hy, 0, 1.7f, .85f, .85f, c.C(3), 1.f, 0, 0, -.25f * swing);
      c.cyl(.75f, hy + .75f, 0, .11f, 2.2f, c.C(2), 1.f, 0, .9f);
      c.sphereS(0, -.05f, 0, .42f, c.C(0), .95f, true);  // hot workpiece
      c.cone(-3.6f, -.6f, 1.5f, 1.15f, 3.2f + beat * 1.2f, c.C(0), .85f, 0,
             true);
      c.cone(3.8f, -.9f, 1.8f, .9f, 2.5f + beat, c.C(1), .8f, 0, true);
      if (swing > .92f)
        for (int i = 0; i < 6; ++i) {
          const float a = c.hash(uint32_t(i)) * lp::kTau;
          c.lineFade(0, 0, 0, std::cos(a) * 2.2f, 1.2f + c.hash(uint32_t(i+9)),
                     std::sin(a) * 1.4f, .06f, c.C(1), 1.f, 0.f);
        }
      c.particles(Ctx::ParticleMode::Ember, 6.f, 7.f, .08f, 0, 1, 1.3f);
      break;
    }
    case 21: {  // Paper Sky: paper planes circling clouds
      for (int i = 0; i < 4; ++i) {
        const float x = -6.f + float(i) * 4.f, y = -1.5f + (i % 2) * 1.4f;
        c.sphere(x, y, 3.5f, 1.7f, c.C(0), .92f);
        c.sphere(x + 1.4f, y - .3f, 3.5f, 1.25f, c.C(0), .88f);
      }
      const int planes = lp::segmentsFor(c.tier, 4, 6, 8, 10);
      for (int i = 0; i < planes; ++i) {
        const float a = lp::kTau * float(i) / float(planes) + t * .45f;
        const float x = std::cos(a) * 5.2f, z = std::sin(a) * 3.f;
        const float y = 1.6f + std::sin(t * 1.3f + float(i) * 2.f) * .8f;
        const float heading = -a;
        const float dx = std::sin(heading), dz = std::cos(heading);
        const float px = dz, pz = -dx;
        c.tri(x + dx * .8f, y, z + dz * .8f, x - dx * .6f + px * .65f,
              y + .22f, z - dz * .6f + pz * .65f, x - dx * .45f, y - .12f,
              z - dz * .45f, c.C(0), .98f);
        c.tri(x + dx * .8f, y, z + dz * .8f, x - dx * .45f, y - .12f,
              z - dz * .45f, x - dx * .6f - px * .65f, y + .22f,
              z - dz * .6f - pz * .65f, c.C(i % 2 ? 2 : 1), .95f);
        c.lineFade(x - dx * 1.6f, y - .1f, z - dz * 1.6f, x - dx * .6f,
                   y - .05f, z - dz * .6f, .05f, c.C(1), 0.f, .7f);
      }
      c.disc(5.5f, 4.5f, 7.f, 1.4f, c.C(2), .6f, .1f);
      c.particles(Ctx::ParticleMode::Sparkle, 7.f, 6.f, .07f, 0, 1);
      break;
    }
    case 22: {  // Lost City: foggy towers, lone hooded figure, moon
      const int towers = lp::segmentsFor(c.tier, 6, 9, 12, 14);
      for (int i = 0; i < towers; ++i) {
        const float h1 = c.hash(uint32_t(i * 5));
        const float x = -9.f + 18.f * float(i) / float(towers - 1);
        const float h = 4.5f + h1 * 6.5f;
        const float z = 4.f + h1 * 3.5f;
        if (c.tier >= 1) c.bevel(x, -2.4f + h / 2, z, 1.9f, h, 1.9f, .2f,
                                 c.C(3), .96f);
        else c.box(x, -2.4f + h / 2, z, 1.9f, h, 1.9f, c.C(3), .96f);
        for (int wy = 0; wy < 3; ++wy)
          if (c.hash(uint32_t(i * 7 + wy)) > .45f)
            c.mote(x + (c.hash(uint32_t(i + wy)) - .5f), -1.f + float(wy) * 2.f,
                   z - 1.0f, .13f, c.C(0), .85f);
      }
      // Hooded figure on a rooftop ledge.
      c.box(0, -2.3f, -1.f, 4.6f, .4f, 2.6f, c.C(2));
      c.cone(0, -.9f, -1.f, .62f, 2.3f, c.C(3));
      c.sphereS(0, .45f, -1.f, .42f, c.C(3));
      c.mote(-.14f, .5f, -1.42f, .06f, c.C(0), 1.f);
      c.mote(.14f, .5f, -1.42f, .06f, c.C(0), 1.f);
      c.disc(-5.f, 5.5f, 8.f, 1.5f, c.C(1), .75f, .2f);
      c.particles(Ctx::ParticleMode::Fall, 8.f, 8.f, .07f, 1, 0, .55f);
      break;
    }
    case 23: {  // Desert Road: road, cacti, mesas, low sun
      c.disc(0, 2.6f, 10.f, 2.6f, c.C(0), .92f, .25f);
      c.bevel(-7.5f, -.6f, 7.f, 5.f, 3.6f, 2.5f, .5f, c.C(3));
      c.bevel(7.8f, -.9f, 8.f, 4.4f, 3.0f, 2.5f, .45f, c.C(3));
      c.box(0, -2.45f, 1.f, 15.f, .25f, 17.f, c.C(1), .95f);
      c.box(0, -2.3f, 1.f, 3.4f, .16f, 17.f, c.C(3));
      for (int i = 0; i < 6; ++i) {
        const float flow = std::fmod(t * 5.f, 3.f);
        c.box(0, -2.18f, 8.f - float(i) * 3.f - flow, .28f, .08f, 1.4f,
              c.C(1), 1.f, 0, 0, 0, true);
      }
      for (int i = 0; i < 5; ++i) {
        const float side = i % 2 ? 1.f : -1.f;
        const float x = side * (3.6f + c.hash(uint32_t(i)) * 2.5f);
        const float z = 6.f - float(i) * 3.1f;
        const float h = 1.8f + c.hash(uint32_t(i + 20)) * 1.2f;
        c.cyl(x, -2.3f + h / 2, z, .26f, h, c.C(2));
        c.cyl(x + side * .45f, -2.3f + h * .62f, z, .17f, h * .45f, c.C(2));
        c.cyl(x + side * .28f, -2.3f + h * .45f, z, .15f, .55f, c.C(2), 1.f,
              0, lp::kPi / 2);
      }
      c.particles(Ctx::ParticleMode::Sparkle, 8.f, 5.f, .06f, 1, 0);
      break;
    }
    case 24: {  // Ice Palace: crystal spires, arch, snow
      const int spires = lp::segmentsFor(c.tier, 5, 7, 9, 11);
      for (int i = 0; i < spires; ++i) {
        const float x = -7.5f + 15.f * float(i) / float(spires - 1);
        const float h = 5.f + (1.f - std::abs(x) / 8.f) * 5.5f +
                        c.hash(uint32_t(i)) * 1.5f;
        c.cone(x, -2.4f + h / 2, 3.5f, 1.15f, h, c.C(i % 2 ? 0 : 2), .92f);
        c.mote(x, -2.4f + h + .3f, 3.5f, .14f, c.C(1), .95f);
      }
      c.box(0, -.4f, 2.2f, 4.6f, 4.2f, 1.6f, c.C(0), .9f);
      c.ringFace(0, .6f, 1.3f, 1.25f, 1.5f, c.C(1), .9f, 0, lp::kPi, lp::kPi);
      c.panel(0, -.9f, 1.35f, 2.2f, 3.2f, c.C(3), .85f, 0, true);
      c.ringFlat(0, -2.35f, 0, 4.2f, 4.5f, c.C(1), .6f + .35f * beat);
      c.particles(Ctx::ParticleMode::Fall, 8.f, 9.f, .09f, 1, 0, .7f);
      break;
    }
    case 25: {  // Coral Stage: coral fans, seaweed, bubbles around player
      const int n = lp::segmentsFor(c.tier, 8, 12, 16, 20);
      for (int i = 0; i < n; ++i) {
        const float a = lp::kTau * float(i) / float(n) + c.hash(uint32_t(i)) * .3f;
        const float r = 10.f + c.hash(uint32_t(i + 40)) * 6.f;  // coral 10..16
        const float x = std::cos(a) * r, z = std::sin(a) * r;
        const float h = 1.6f + c.hash(uint32_t(i + 80)) * 2.2f;
        if (i % 3 == 0) {  // branching coral
          c.cyl(x, -1.4f + h / 2, z, .16f, h, c.C(0));
          c.cyl(x + .4f, -1.4f + h * .75f, z, .11f, h * .55f, c.C(0), 1.f, 0,
                -.6f);
          c.cyl(x - .4f, -1.4f + h * .8f, z, .11f, h * .5f, c.C(2), 1.f, 0,
                .6f);
          c.sphereS(x, -1.4f + h, z, .24f, c.C(2), .95f, true);
        } else if (i % 3 == 1) {  // seaweed ribbon
          const float sway = std::sin(t * 1.4f + float(i)) * .4f;
          c.panel(x + sway * .5f, -1.4f + h / 2, z, .55f, h, c.C(1), .8f, -a);
        } else {  // anemone disc
          c.sphereS(x, -1.1f, z, .55f, c.C(2), .92f);
          c.mote(x, -.45f, z, .16f, c.C(0), .95f);
        }
      }
      c.ringFlat(0, -1.55f, 0, 7.6f, 7.9f, c.C(1), .5f);
      c.particles(Ctx::ParticleMode::Rise, 7.5f, 7.f, .10f, 1, 2, .8f);
      break;
    }
    case 26: {  // Magic Carpet: wavy carpet, palace domes, stars
      const int cols = lp::segmentsFor(c.tier, 6, 8, 10, 12);
      const float cy = -.6f + c.bob(1.1f, .3f) + beat * .25f;
      for (int i = 0; i < cols; ++i) {
        const float x = -3.6f + 7.2f * float(i) / float(cols - 1);
        const float wave = std::sin(t * 2.2f + x * 1.1f) * .28f;
        c.box(x, cy + wave, 0, 7.2f / float(cols) + .06f, .14f, 3.4f,
              c.C(i % 2 ? 2 : 0), .97f, 0, 0,
              std::cos(t * 2.2f + x * 1.1f) * .16f);
      }
      c.box(0, cy + .1f, 0, 5.6f, .1f, 2.2f, c.C(1), .9f, 0, 0, 0, true);
      for (int i = -1; i <= 1; ++i) {
        const float x = float(i) * 6.5f;
        c.box(x, -2.2f, 6.5f, 3.2f, 3.4f, 2.4f, c.C(3));
        c.sphere(x, .2f, 6.5f, 1.55f, c.C(0), .95f);
        c.cone(x, 2.2f, 6.5f, .3f, 1.4f, c.C(1), 1.f, 0, true);
      }
      c.disc(-5.5f, 4.8f, 8.f, 1.15f, c.C(1), .8f, .15f);
      c.stars(lp::segmentsFor(c.tier, 10, 18, 28, 40), 14.f, 0.f, .08f);
      c.particles(Ctx::ParticleMode::Sparkle, 7.f, 6.f, .08f, 1, 2);
      break;
    }
    case 27: {  // Marigold Bridge: arched bridge, flower garlands, candles
      const int steps = lp::segmentsFor(c.tier, 9, 13, 17, 21);
      for (int i = 0; i < steps; ++i) {
        const float u = float(i) / float(steps - 1);
        const float x = -7.f + u * 14.f;
        const float y = -2.2f + std::sin(u * lp::kPi) * 2.6f;
        c.box(x, y, 1.5f, 14.f / float(steps) + .08f, .32f, 2.6f, c.C(3),
              .97f, 0, 0, std::cos(u * lp::kPi) * .5f);
        if (i % 2 == 0) {
          c.mote(x, y + .55f, .35f, .20f, c.C(i % 4 ? 0 : 2), .98f);
          c.mote(x, y + .55f, 2.65f, .20f, c.C(i % 4 ? 1 : 0), .98f);
        }
      }
      for (int i = 0; i < 7; ++i) {
        const float x = -6.f + float(i) * 2.f;
        const float flicker = .75f + .25f * std::sin(t * 7.f + float(i) * 2.4f);
        c.cyl(x, -2.5f, -1.6f, .14f, .7f, c.C(1), .9f);
        c.mote(x, -1.95f, -1.6f, .13f, c.C(1), flicker);
      }
      c.ringFace(0, 3.6f, 5.5f, 2.2f, 2.45f, c.C(0), .55f + .35f * beat,
                 t * .15f);
      c.particles(Ctx::ParticleMode::Fall, 7.f, 7.f, .10f, 0, 1, .75f);
      break;
    }
    case 28: {  // Casita Rooms: house facade, glowing doors, roof tiles
      c.bevel(0, .6f, 3.f, 9.5f, 5.6f, 2.0f, .35f, c.C(0));
      c.prism(0, 4.3f, 3.f, 3.0f, 2.2f, 10.6f, c.C(3), 1.f, lp::kPi / 2);
      for (int i = 0; i < 8; ++i)
        c.box(-4.4f + float(i) * 1.26f, 5.15f, 1.75f, 1.1f, .22f, .5f,
              c.C(2), .95f, 0, .5f);
      const int doors = 5;
      for (int i = 0; i < doors; ++i) {
        const float x = -3.6f + float(i) * 1.8f;
        const float glowPulse = .55f + .45f *
            std::abs(std::sin(t * 1.8f + float(i) * 1.26f + beat * 2.f));
        c.panel(x, -.9f, 1.95f, 1.15f, 2.9f, c.C(1), glowPulse, 0, true);
        c.box(x, .75f, 1.9f, 1.35f, .28f, .18f, c.C(3));
        c.mote(x + .38f, -.9f, 1.85f, .08f, c.C(2), 1.f);
        c.panel(x, 2.35f, 1.95f, .95f, 1.1f, c.C(2), .75f, 0, true);
      }
      c.tree(-6.4f, -2.2f, 1.5f, 5.5f, c.C(1));
      c.tree(6.4f, -2.2f, 1.5f, 6.2f, c.C(1));
      c.particles(Ctx::ParticleMode::Sparkle, 7.f, 7.f, .08f, 2, 1);
      break;
    }
    case 29: {  // Golden Stage: sun disc, pillars, steps, sparkle rain
      c.disc(0, 3.4f, 6.f, 2.7f, c.C(0), .95f, .2f);
      c.ringFace(0, 3.4f, 5.8f, 3.0f, 3.3f, c.C(1), .7f + .3f * beat, t * .25f);
      for (int i = 0; i < 12; ++i) {
        const float a = lp::kTau * float(i) / 12.f + t * .12f;
        c.lineFade(std::cos(a) * 3.5f, 3.4f + std::sin(a) * 3.5f, 5.8f,
                   std::cos(a) * 4.6f, 3.4f + std::sin(a) * 4.6f, 5.8f, .12f,
                   c.C(1), .9f, 0.f);
      }
      c.column(-4.8f, -2.2f, 1.f, 6.2f, .4f, c.C(2));
      c.column(4.8f, -2.2f, 1.f, 6.2f, .4f, c.C(2));
      c.column(-6.6f, -2.2f, 3.f, 5.0f, .34f, c.C(0));
      c.column(6.6f, -2.2f, 3.f, 5.0f, .34f, c.C(0));
      for (int i = 0; i < 3; ++i)
        c.box(0, -2.35f + float(i) * .42f, -1.2f + float(i) * 1.1f,
              9.f - float(i) * 1.6f, .42f, 1.3f, c.C(i % 2 ? 0 : 3), .97f);
      c.particles(Ctx::ParticleMode::Fall, 7.f, 8.f, .09f, 1, 0, .9f);
      break;
    }
    case 30:  // Incursion: Beta9 sky event, built in renderScene
      break;
    default:
      break;
  }
}

// Variant dressing: cave crystals / underwater bubbles, compact ring.
// Beta10: alphaMul carries the compact blend + kind crossfade, and
// each element near-fades by its radius so dressing never fills the
// face while the compact blend is still arriving.
inline void buildVariant(Ctx& c, Variant variant, float alphaMul = 1.f) {
  if (variant == Variant::Normal || alphaMul <= .004f) return;
  const float alpha0 = c.alpha, glow0 = c.glow;
  c.alpha *= alphaMul;
  c.glow *= alphaMul;
  if (variant == Variant::Cave) {
    const int crystals = lp::segmentsFor(c.tier, 5, 6, 7, 7);
    for (int i = 0; i < crystals; ++i) {
      const float a = lp::kTau * float(i) / float(crystals) + .4f;
      const float x = std::cos(a) * 6.8f, z = std::sin(a) * 5.f;
      c.coneS(x, -2.2f, z, .5f, 2.4f + c.hash(uint32_t(i)) * 1.6f,
              Color{.55f, .85f, .95f},
              .85f * compactNearFade01(std::hypot(x, z), c.compact01),
              lp::segmentsFor(c.tier, 5, 7, 9, 11), .18f, true);
    }
    c.particles(Ctx::ParticleMode::Sparkle, 6.f, 5.f, .06f, 1, 0);
  } else if (variant == Variant::Underwater) {
    c.particles(Ctx::ParticleMode::Rise, 6.5f, 7.f, .11f, 1, 0, 1.1f);
    c.ringFlat(0, 3.8f, 0, 3.4f, 3.65f, Color{.6f, .95f, 1.f},
               .35f * compactNearFade01(3.5f, c.compact01));
  }
  c.alpha = alpha0;
  c.glow = glow0;
}


// Beta2 luxury detail pass: runs after the hero scene, inside the quad
// reserve particles held back. Every motif gets living detail; the named
// heroes (piano/planet/moon/ice/ship/carpet/disco/carousel/city/stage)
// get their specific upgrades. Depth layers: backdrop (far) + hero +
// companions (mid) + glitter/particles (front).
inline void buildLuxury(Ctx& c, int index) {
  const float beat = c.beat, t = c.t;
  // Beta3: the domain dome replaces the Beta2 backdrop arc; the hero
  // floor reflection is replaced by the domain sheen. Both return when
  // the domain is off (Beta2-like hero-only presentation).
  if (!c.domainOn) c.backdrop();
  switch (index) {
    case 0: case 1: case 16: {  // pianos: candelabra, sheet glow, gold ring
      c.candle(-2.9f, -1.7f, -1.2f, 1.5f);
      c.candle(2.9f, -1.7f, -1.2f, 1.5f);
      c.candle(-3.3f, -1.7f, -.6f, 1.1f);
      c.candle(3.3f, -1.7f, -.6f, 1.1f);
      c.gradPanel(0, .9f, -.9f, 1.7f, 1.15f, c.silver(), .5f, .08f);
      c.ringFlat(0, -1.78f, 0, 4.0f, 4.18f, c.gold(), .45f + .35f * beat);
      if (index == 0) {  // moon phase shadow sweeping the disc
        const float ph = std::sin(t * .11f) * 2.2f;
        c.disc(3.2f + ph, 4.6f, 5.8f, 2.45f, c.C(3), .5f, 0.f);
        for (int i = 0; i < 5; ++i)
          c.mote(2.2f + c.hash(uint32_t(i * 3)) * 2.f,
                 3.8f + c.hash(uint32_t(i * 3 + 1)) * 1.7f, 5.7f, .16f,
                 c.silver(), .5f);
      }
      break;
    }
    case 6: {  // Lunar Orbit: more craters + phase terminator + halo
      for (int i = 0; i < 6; ++i) {
        const float a = c.hash(uint32_t(i * 5)) * lp::kTau;
        const float r = .7f + c.hash(uint32_t(i * 5 + 1)) * 1.5f;
        c.sphereS(std::cos(a) * r, std::sin(a) * r, -2.25f,
                  .22f + c.hash(uint32_t(i)) * .3f, c.C(3), .5f);
      }
      const float ph = std::sin(t * .09f + 1.f) * 1.9f;
      c.disc(ph, 0, -2.45f, 2.35f, c.C(3), .42f, 0.f);
      c.ringFace(0, 0, .6f, 2.85f, 3.15f, c.silver(), .30f + .2f * beat);
      break;
    }
    case 7: {  // Planet Drift: atmosphere shell + layered rings
      c.sphere(0, 0, 0, 3.08f, c.crystal(), .16f, true);
      c.sphere(0, 0, 0, 3.35f, c.glass(), .08f, true);
      c.ringFlat(0, 0, 0, 3.9f, 4.35f, c.gold(), .55f, .38f, -.15f);
      c.ringFlat(0, 0, 0, 4.75f, 5.05f, c.silver(), .45f, .38f, -.15f);
      c.ringFlat(0, 0, 0, 6.3f, 6.55f, c.crystal(), .30f, .38f, -.15f);
      break;
    }
    case 3:  // Event Horizon: photon ring shimmer + infall arcs
      c.ringFace(0, 0, -.5f, 1.86f, 1.98f, c.gold(), .6f + .4f * beat,
                 t * .8f, lp::kPi * 1.5f, t * .5f);
      c.ringFlat(0, 0, 0, 2.6f, 2.85f, c.silver(), .4f, .42f, .18f);
      break;
    case 4: {  // Storm Deck: extra sails, lantern string, hull trim
      const float billow = .5f + .5f * std::sin(t * 1.4f + 1.f);
      c.tri(-3.2f, 3.3f, .2f, .5f, 3.3f, .2f, -1.4f, .9f, -billow * .7f,
            c.C(1), .88f);
      c.tri(1.1f, 2.9f, .2f, 3.7f, 2.9f, .2f, 2.4f, .7f, -billow * .6f,
            c.C(0), .85f);
      for (int i = 0; i < 6; ++i) {
        const float u = float(i) / 5.f;
        c.lantern(-3.4f + u * 7.f, 3.9f - std::sin(u * lp::kPi) * .8f, -.6f,
                  .20f, c.gold());
      }
      c.line(-4.1f, -.35f, -1.55f, 4.1f, -.35f, -1.55f, .12f, c.gold(), .8f);
      break;
    }
    case 24: {  // Ice Palace: side towers, bridge, crystal shards
      for (int side = -1; side <= 1; side += 2) {
        c.latheAt(float(side) * 6.4f, -2.4f, 2.6f,
                  {{1.3f,0},{.95f,1.8f},{1.1f,4.2f},{.8f,5.6f}}, c.segS,
                  c.crystalMat(), .92f);
        c.cone(float(side) * 6.4f, 4.3f, 2.6f, 1.45f, 2.6f, c.C(1), .95f,
               0, true);
        c.mote(float(side) * 6.4f, 5.9f, 2.6f, .18f, c.silver(), .95f);
        c.candle(float(side) * 4.9f, -2.4f, .4f, 1.0f);
      }
      for (int i = 0; i < 9; ++i) {  // arched bridge to the gate
        const float u = float(i) / 8.f;
        c.box(-4.4f + u * 8.8f, -2.15f + std::sin(u * lp::kPi) * .8f, -.6f,
              1.15f, .22f, 1.5f, c.glass(), .9f, 0, 0,
              std::cos(u * lp::kPi) * .32f);
      }
      for (int i = 0; i < 7; ++i) {  // shards rooted at the palace base
        const float shardH = 1.1f + c.hash(uint32_t(i)) * .9f;
        c.cone(-5.5f + float(i) * 1.8f, -2.5f + shardH * .5f, -1.6f, .30f,
               shardH, c.crystal(), .85f,
               (c.hash(uint32_t(i + 9)) - .5f) * .5f, true);
      }
      break;
    }
    case 26: {  // Magic Carpet: tassels + glowing border following wave
      const float cy = -.6f + c.bob(1.1f, .3f) + beat * .25f;
      for (int i = 0; i < 8; ++i) {
        const float x = -3.6f + 7.2f * float(i) / 7.f;
        const float wave = std::sin(t * 2.2f + x * 1.1f) * .28f;
        c.lineFade(x, cy + wave - .05f, -1.75f, x - .25f,
                   cy + wave - .75f, -2.15f, .07f, c.gold(), .9f, 0.f);
        c.lineFade(x, cy + wave - .05f, 1.75f, x - .25f,
                   cy + wave - .75f, 2.15f, .07f, c.gold(), .9f, 0.f);
        c.mote(x, cy + wave + .16f, -1.68f, .09f, c.gold(), .95f);
        c.mote(x, cy + wave + .16f, 1.68f, .09f, c.gold(), .95f);
        if (i < 7) {  // woven border lines following the wave
          const float x1 = -3.6f + 7.2f * float(i + 1) / 7.f;
          const float w1 = std::sin(t * 2.2f + x1 * 1.1f) * .28f;
          c.line(x, cy + wave + .14f, -1.45f, x1, cy + w1 + .14f, -1.45f,
                 .06f, c.goldMat(), .9f);
          c.line(x, cy + wave + .14f, 1.45f, x1, cy + w1 + .14f, 1.45f,
                 .06f, c.goldMat(), .9f);
        }
        c.mote(x, cy + wave + .18f, 0, .11f, c.C(1), .9f);  // centre motif
      }
      break;
    }
    case 11: {  // Disco Orbit: facet sparkles pinned to the ball
      const float spin = t * .7f;
      const int facets = lp::segmentsFor(c.tier, 14, 26, 42, 60);
      for (int i = 0; i < facets; ++i) {
        const float a = c.hash(uint32_t(i * 3)) * lp::kTau + spin;
        const float el = (c.hash(uint32_t(i * 3 + 1)) - .5f) * 2.4f;
        const float r = 1.92f;
        c.mote(std::cos(a) * std::cos(el) * r,
               1.2f + c.bob(1.2f, .25f) + std::sin(el) * r,
               std::sin(a) * std::cos(el) * r, .10f,
               i % 3 ? c.silver() : c.C(1),
               .35f + .65f * std::abs(std::sin(t * 3.f + float(i) * 1.7f)));
      }
      break;
    }
    case 12: {  // Golden Carousel: horse legs + manes + jewel ring
      const int horses = lp::segmentsFor(c.tier, 3, 5, 7, 8);
      for (int i = 0; i < horses; ++i) {
        const float a = lp::kTau * float(i) / float(horses) + t * .55f;
        const float x = std::cos(a) * 3.3f, z = std::sin(a) * 3.3f;
        const float y = -.4f + std::sin(t * 2.2f + float(i) * 1.7f) * .45f;
        const float dx = -std::sin(a), dz = std::cos(a);
        for (int leg = -1; leg <= 1; leg += 2) {
          const float lx = x + dx * .45f * float(leg);
          const float lz = z + dz * .45f * float(leg);
          const float gallop = std::sin(t * 4.4f + float(i) * 1.7f +
                                        float(leg)) * .35f;
          c.line(lx, y - .3f, lz, lx + dx * gallop, y - 1.05f,
                 lz + dz * gallop, .09f, c.silver(), .9f);
        }
        c.cone(x - dx * .55f, y + .62f, z - dz * .55f, .16f, .7f,
               c.C(1), .95f, .5f, true);  // mane
      }
      c.ringFlat(0, -1.82f, 0, 4.45f, 4.68f, c.gold(), .5f + .3f * beat);
      break;
    }
    case 22: case 28: case 10: {  // cities: windows toggling over time
      const int wins = lp::segmentsFor(c.tier, 12, 22, 34, 48);
      const int bucket = int(t * .7f);
      for (int i = 0; i < wins; ++i) {
        const float h1 = c.hash(uint32_t(i * 11 + bucket * 131));
        if (h1 < .38f) continue;  // dark window this bucket
        const float x = (c.hash(uint32_t(i * 11 + 1)) - .5f) * 16.f;
        const float y = -1.6f + c.hash(uint32_t(i * 11 + 2)) * 6.2f;
        c.mote(x, y, 3.2f + c.hash(uint32_t(i * 11 + 3)) * 3.f, .12f,
               (i + bucket) % 4 ? c.goldMat(.85f) : c.crystalMat(.85f),
               .55f + .45f * h1);  // alternating lit windows
      }
      break;
    }
    case 8: case 29: case 2: case 13: {  // stages: valance + spotlights
      for (int i = 0; i < 7; ++i) {
        const float x = -4.8f + float(i) * 1.6f;
        c.gradPanel(x, 5.1f, -.4f, 1.55f, 1.7f, index == 13 ? c.silver()
                                                           : c.C(0),
                    .95f, .25f);
        c.mote(x, 4.2f, -.5f, .11f, c.gold(), .9f);
      }
      const float sweep = std::sin(t * .9f) * 2.6f;
      const float floorY = sceneInfo(index).baseY + .06f;  // land on base
      c.lineFade(-5.4f, 5.8f, -.2f, sweep, floorY, -.2f, .20f, c.gold(),
                 .5f + .3f * beat, .04f);
      c.lineFade(5.4f, 5.8f, -.2f, -sweep, floorY, -.2f, .20f, c.silver(),
                 .5f + .3f * beat, .04f);
      c.lineFade(0, 6.4f, .6f, 0, floorY, -.2f, .26f, c.C(1),
                 .38f + .25f * beat, .03f);
      break;
    }
    case 27:  // Marigold: extra candle rows + garland swags
      for (int i = 0; i < 9; ++i) {
        const float x = -6.4f + float(i) * 1.6f;
        c.candle(x, -2.9f, -2.7f, .65f);
        if (i < 8)
          c.line(x, 1.9f, .2f, x + 1.6f, 1.9f, .2f, .05f, c.C(0), .7f);
      }
      break;
    case 17:  // Fallen Kingdom: window glow + banner trim
      for (int i = 0; i < 8; ++i)
        c.mote(-3.6f + float(i % 4) * 2.4f, .2f + float(i / 4) * 2.2f,
               1.8f, .13f, c.gold(),
               .5f + .5f * std::abs(std::sin(t * 1.6f + float(i) * 2.1f)));
      c.line(-3.0f, 2.9f, 1.8f, 3.0f, 2.9f, 1.8f, .09f, c.gold(), .8f);
      break;
    case 20:  // Pain Forge: bellows glow + chain + ingots
      c.ringFace(0, 3.4f, 1.f, 1.5f, 1.68f, c.gold(), .4f + .35f * beat,
                 t * .4f);
      for (int i = 0; i < 4; ++i)
        c.box(-3.2f + float(i) * .8f, -2.15f, -1.4f, .62f, .28f, .4f,
              c.gold(), .95f, float(i) * .4f, 0, 0, true);
      break;
    case 19:  // Ember Heart: gold halo + orbiting embers ring
      c.ringFace(0, .7f, .9f, 3.5f, 3.68f, c.gold(), .35f + .4f * beat,
                 -t * .3f);
      break;
    case 15:  // Starlight Dance: mirror ball mini + floor sheen ring
      c.sphereS(0, 4.9f, 1.f, .55f, c.silver(), .95f, true);
      c.ringFlat(0, -2.18f, 1.f, 4.9f, 5.15f, c.gold(), .4f + .3f * beat);
      break;
    case 5: {  // Rising Tide: lathe buoys + foam rings + crest glow
      for (int i = -1; i <= 1; ++i) {
        const float x = float(i) * 5.2f;
        const float bobY = -1.9f + std::sin(t * 1.6f + float(i) * 2.1f) *
                                       (.25f + .3f * beat);
        c.latheAt(x, bobY, -2.2f,
                  {{.55f,0},{.38f,.5f},{.18f,1.05f},{.34f,1.3f}}, c.segS,
                  c.C(2), .95f);
        c.mote(x, bobY + 1.55f, -2.2f, .16f, c.goldMat(.9f), .8f + .2f * beat);
        c.ringFlat(x, bobY + .08f, -2.2f, .8f, .95f, c.C(1), .45f);
      }
      for (int i = 0; i < 7; ++i) {
        const float x = -7.5f + float(i) * 2.5f;
        c.lineFade(x, .6f + std::sin(t * 1.2f + x * .55f) * .5f, 2.6f,
                   x + 1.8f, .6f + std::sin(t * 1.2f + (x + 1.8f) * .55f) * .5f,
                   2.6f, .09f, c.C(1), .7f, .7f);
      }
      break;
    }
    case 9: {  // Sketch World: outline silhouette strokes + pencil
      c.outlineLocal({{-3.4f,-2.f,.25f},{1.4f,-2.f,.25f},{1.4f,1.2f,.25f},
                      {-1.f,3.4f,.25f},{-3.4f,1.2f,.25f}},
                     .07f, c.C(2), .85f, true);
      c.outlineLocal({{2.6f,-2.f,.2f},{4.6f,-2.f,.2f},{4.6f,.2f,.2f},
                      {2.6f,.2f,.2f}}, .06f, c.C(0), .7f, true);
      const float px = 5.6f + std::sin(t * 1.3f) * .5f;
      const float py = 2.6f + std::cos(t * 1.7f) * .4f;
      c.extrudeAt(px, py, .3f,
                  {{0,-.9f},{.28f,-.35f},{.28f,1.1f},{-.28f,1.1f},{-.28f,-.35f}},
                  .3f, c.C(2), .95f, .5f, true);  // pencil
      c.lineFade(px, py - .9f, .3f, px - 1.6f, py - 1.7f, .3f, .06f, c.C(0),
                 .8f, 0.f);
      break;
    }
    case 14: {  // Bloom Field: lathe flower heads + orbiting bees
      for (int i = 0; i < 6; ++i) {
        const float a = lp::kTau * float(i) / 6.f + .5f;
        const float x = std::cos(a) * 8.5f, z = std::sin(a) * 8.5f;
        c.latheAt(x, -.4f, z,
                  {{.12f,0},{.09f,1.1f},{.5f,1.55f},{.62f,1.85f}}, c.segS,
                  c.C(i % 2 ? 0 : 1), .95f);
        c.mote(x, 1.55f, z, .18f, c.goldMat(.9f), .9f);
      }
      for (int i = 0; i < 5; ++i) {
        const float a = t * (0.9f + .13f * float(i)) + float(i) * 1.7f;
        c.mote(std::cos(a) * (4.f + float(i)), 1.6f + std::sin(t * 3.f +
               float(i) * 2.f) * .5f, std::sin(a) * (4.f + float(i)), .13f,
               c.goldMat(.95f), .95f);
      }
      break;
    }
    case 18: {  // Star Vault: constellation outlines + central crystal
      for (int k = 0; k < 3; ++k) {
        std::vector<Vec> pts;
        for (int i = 0; i < 5; ++i) {
          const float a = float(k) * 2.1f + float(i) * .55f;
          pts.push_back({std::cos(a) * 13.f,
                         4.5f + c.hash(uint32_t(k * 9 + i)) * 4.5f,
                         std::sin(a) * 13.f});
        }
        c.outlineLocal(pts, .05f, c.silverMat(.9f), .55f + .3f * beat);
        for (const Vec& v : pts) c.mote(v.x, v.y, v.z, .15f, c.C(1), .95f);
      }
      c.latheAt(0, 0.02f, 0,  // centre crystal stands on the floor (baseY=0)
                {{.2f,0},{.85f,1.4f},{.5f,2.8f},{.05f,4.2f}}, c.segS,
                c.crystalMat(), .9f, true);
      break;
    }
    case 21: {  // Paper Sky: hero extruded plane + loop trails
      const float a = t * .45f;
      const float x = std::cos(a) * 2.2f, z = std::sin(a) * 1.4f;
      const float y = 3.4f + std::sin(t * 1.3f) * .6f;
      c.extrudeAt(x, y, z,
                  {{1.3f,0},{-.9f,.75f},{-.45f,0},{-.9f,-.75f}}, .16f,
                  c.C(0), .98f, -a);
      for (int i = 0; i < 8; ++i) {
        const float u0 = float(i) / 8.f, u1 = float(i + 1) / 8.f;
        auto trail = [&](float u) {
          const float aa = a - u * 2.4f;
          return Vec{std::cos(aa) * 2.2f,
                     3.4f + std::sin((t - u * 1.2f) * 1.3f) * .6f,
                     std::sin(aa) * 1.4f};
        };
        const Vec p0 = trail(u0), p1 = trail(u1);
        c.lineFade(p0.x, p0.y, p0.z, p1.x, p1.y, p1.z, .05f, c.C(1),
                   .75f * (1.f - u0), .75f * (1.f - u1));
      }
      break;
    }
    case 23: {  // Desert Road: sun ring, rolling tumbleweed, road glow
      c.ringFace(0, 2.6f, 9.6f, 2.85f, 3.1f, c.goldMat(), .5f + .35f * beat,
                 t * .2f);
      const float tw = std::fmod(t * 1.4f, 14.f) - 7.f;
      c.sphereS(tw, -1.75f + std::abs(std::sin(t * 5.f)) * .35f, -3.2f, .5f,
                c.C(1), .85f);
      c.line(-1.75f, -2.15f, -7.f, -1.75f, -2.15f, 9.f, .09f, c.C(0), .8f);
      c.line(1.75f, -2.15f, -7.f, 1.75f, -2.15f, 9.f, .09f, c.C(0), .8f);
      break;
    }
    case 25: {  // Coral Stage: lathe coral towers + extruded fish
      for (int i = 0; i < 6; ++i) {
        const float a = lp::kTau * float(i) / 6.f + .35f;
        const float x = std::cos(a) * 12.5f, z = std::sin(a) * 12.5f;
        c.latheAt(x, -1.5f, z,
                  {{.7f,0},{.42f,1.2f},{.6f,2.3f},{.3f,3.2f}}, c.segS,
                  c.C(i % 2 ? 0 : 2), .92f);
        c.mote(x, 2.f, z, .17f, c.C(1), .9f);
      }
      for (int i = 0; i < 5; ++i) {
        const float a = t * .5f + float(i) * 1.26f;
        const float x = std::cos(a) * 8.f, z = std::sin(a) * 8.f;
        c.extrudeAt(x, .8f + std::sin(t * 1.8f + float(i)) * .5f, z,
                    {{.65f,0},{.1f,.3f},{-.45f,.42f},{-.3f,0},{-.45f,-.42f},
                     {.1f,-.3f}},
                    .14f, c.C(i % 2 ? 2 : 1), .95f, -a, true);
      }
      break;
    }
    case 30:  // Incursion: Beta9 sky event, no hero luxury pass
      break;
    default:
      break;  // all 31 motifs have specific detail above (no fallback)
  }
  if (!c.domainOn && c.global.floorReflection &&
      sceneInfo(index).placement == Placement::Stage)
    c.floorReflection();
}

// Beta4 hero detail (hero share): layered halo rings, material trim,
// group secondary animation and varied companion ornaments in three
// shells around the hero, filling the hero share to its target.
// Beat-phase lag ripples the shells into the next beat; chorus lifts
// and brightens them; secondary breathing swells them slowly.
inline void buildHeroDetail(Ctx& c, int index) {
  const float t = c.t, beat = c.beat;
  const bool grounded = heroGrounded(index);
  // Beta22: the generic 3-layer halo + radial spokes are removed
  // (they ate the hero share every scene identically); one thin
  // material ring remains at High/Ultra, scene-specific group
  // detail below is kept.
  const float baseY = sceneInfo(index).baseY;
  if (c.tier >= 2) {
    const float r = 4.6f + c.secondary * .18f + .16f * beat;
    float haloY = -.2f + c.chorus * .5f;
    if (grounded)
      haloY = std::max(haloY, baseY + r * std::sin(.38f) + .12f);
    c.b.ring(c.at(0, haloY, .4f, 0, .38f, t * .12f), {}, r - .07f,
             r + .07f, std::max(10, c.seg / 3),
             c.materialMat(index, .65f),
             c.glow * .26f * (0.7f + .6f * beat) * c.luxury, true);
  }
  // Group secondary: piano key-light waves / sky orbit rings / stage
  // footlight row / surround segment ring / journey trail arcs.
  switch (motifGroup(index)) {
    case MotifGroup::Piano: {
      for (int i = 0; i < 3; ++i) {
        const float ph = std::fmod(t * .45f + float(i) / 3.f, 1.f);
        c.ringFlat(0, baseY + .25f + ph * 1.6f, 0, 2.2f + ph * 3.4f,
                   2.38f + ph * 3.4f, c.materialMat(i, .75f),
                   (1.f - ph) * (.38f + .55f * beat) * c.luxury);
      }
      // Key-light pillars flanking the piano, lagged on the beat phase.
      const int pillars = lp::segmentsFor(c.tier, 2, 4, 6, 8);
      for (int i = 0; i < pillars; ++i) {
        const float side = i % 2 ? 1.f : -1.f;
        const float x = side * (3.1f + float(i / 2) * .85f);
        const float lag = c.beatPhase >= 0.f
            ? .5f + .5f * std::sin((c.beatPhase - float(i) * .09f) *
                                   lp::kTau)
            : .5f;
        c.lineFade(x, baseY + .1f, -1.4f, x,
                   baseY + 2.6f + lag * 1.6f + beat * .8f, -1.4f, .07f,
                   c.materialMat(i, .8f),
                   (.25f + .65f * lag) * c.luxury, .04f);
        c.layeredMote(x, baseY + 2.7f + lag * 1.6f + beat * .8f, -1.4f,
                      .13f, c.C(1), (.4f + .6f * lag) * c.luxury);
      }
      break;
    }
    case MotifGroup::Sky: {
      c.ringFlat(0, .4f, 0, 5.6f, 5.85f, c.crystalMat(.8f),
                 .48f + .38f * beat, .55f, t * .22f);
      c.ringFlat(0, .4f, 0, 6.5f, 6.68f, c.goldMat(.8f),
                 .38f + .32f * c.prePulse, -.38f, -t * .16f);
      // Satellites riding the orbit ring, swelling into the beat.
      const int sats = lp::segmentsFor(c.tier, 3, 5, 7, 9);
      for (int i = 0; i < sats; ++i) {
        const float a = lp::kTau * float(i) / float(sats) + t * .35f;
        const float rr = 5.72f + .25f * std::sin(t * 1.4f + float(i) * 2.f);
        c.layeredMote(std::cos(a) * rr,
                      .4f + std::sin(a) * rr * std::sin(.55f) +
                          .3f * c.prePulse,
                      std::sin(a) * rr * std::cos(.55f), .15f,
                      c.materialMat(i, .85f),
                      (.45f + .55f * beat) * c.luxury);
      }
      break;
    }
    case MotifGroup::Surround: {
      const int segs = lp::segmentsFor(c.tier, 8, 12, 18, 26);
      for (int i = 0; i < segs; ++i) {
        const float a = lp::kTau * float(i) / float(segs) + t * .05f;
        const float lag = c.beatPhase >= 0.f
            ? .5f + .5f * std::sin((c.beatPhase - float(i) * .06f) *
                                   lp::kTau)
            : .5f;
        c.layeredMote(std::cos(a) * 11.5f,
                      2.6f + std::sin(t * 1.2f + float(i)) * .5f +
                          lag * .45f,
                      std::sin(a) * 11.5f, .17f,
                      c.materialMat(i, .75f),
                      (.45f + .55f * lag) * c.luxury);
        // Floor spoke from the inner disc out to each surround prop,
        // rooted at the motif base so the ring reads as one floor.
        if (i % 2 == 0)
          c.lineFade(std::cos(a) * 3.4f, baseY + .14f,
                     std::sin(a) * 3.4f, std::cos(a) * 11.2f,
                     baseY + .14f, std::sin(a) * 11.2f, .06f,
                     c.materialMat(i + 1, .7f),
                     (.18f + .50f * lag) * c.luxury, .04f);
      }
      break;
    }
    case MotifGroup::Journey: {
      for (int i = 0; i < 3; ++i)
        c.ringFace(0, .8f, 1.f, 4.8f + float(i) * .7f, 5.0f + float(i) * .7f,
                   c.materialMat(i + 3, .7f),
                   (.36f + .40f * beat) * c.luxury, t * (.2f + .1f * float(i)),
                   lp::kPi * 1.25f, t * .5f + float(i) * 2.1f);
      // Road chevrons streaming toward the hero on the beat phase,
      // rooted just above the road/ground plane (baseY).
      const int chevrons = lp::segmentsFor(c.tier, 3, 5, 7, 9);
      for (int i = 0; i < chevrons; ++i) {
        const float u = std::fmod(
            (c.beatPhase >= 0.f ? c.beatPhase : t * .5f) +
                float(i) / float(chevrons),
            1.f);
        const float z = -5.5f + u * 11.f;
        const float w = 1.1f + u * 1.3f;
        c.lineFade(-w, baseY + .22f, z, 0, baseY + .22f, z + .8f, .09f,
                   c.materialMat(i, .85f),
                   (.25f + .70f * u) * c.luxury, .1f);
        c.lineFade(w, baseY + .22f, z, 0, baseY + .22f, z + .8f, .09f,
                   c.materialMat(i + 2, .85f),
                   (.25f + .70f * u) * c.luxury, .1f);
      }
      break;
    }
    case MotifGroup::Incursion: {
      // Segmented vertical crack spokes + bridge light chase.
      const int spokes2 = lp::segmentsFor(c.tier, 8, 12, 18, 26);
      for (int i = 0; i < spokes2; ++i) {
        const float x = -8.f + 16.f * float(i) / float(spokes2 - 1);
        const float lag = c.beatPhase >= 0.f
            ? .5f + .5f * std::sin((c.beatPhase - float(i) * .05f) *
                                   lp::kTau)
            : .5f;
        c.lineFade(x, baseY + .15f, 3.2f,
                   x + (c.hash(uint32_t(900 + i)) - .5f) * 1.2f,
                   baseY + 2.2f + lag * 2.6f + beat * .8f, 3.2f, .05f,
                   i % 2 ? c.C(2) : c.C(1),
                   (.25f + .65f * lag) * c.luxury, .03f);
        if (i % 2 == 0)
          c.layeredMote(x, baseY + 2.3f + lag * 2.6f, 3.1f, .12f,
                        c.C(1), (.4f + .6f * lag) * c.luxury);
      }
      for (int i = 0; i < 11; ++i) {
        const float u = float(i) / 10.f;
        c.layeredMote(-5.f + u * 10.f,
                      -.62f + std::sin(u * lp::kPi) * .55f, .4f, .13f,
                      i % 2 ? c.C(2) : c.C(1),
                      (.4f + .6f * std::abs(std::sin(t * 2.6f - u * 10.f))) *
                          c.luxury);
      }
      break;
    }
    case MotifGroup::Stage: {
      const int lights = lp::segmentsFor(c.tier, 5, 7, 11, 15);
      for (int i = 0; i < lights; ++i) {
        const float x = -5.4f + 10.8f * float(i) / float(lights - 1);
        const float chase = .5f + .5f * std::sin(
            (c.beatPhase >= 0.f ? c.beatPhase : t * .4f) * lp::kTau -
            float(i) * .7f);
        // Footlights sit on the stage base (baseY), never under it.
        c.layeredMote(x, baseY + .18f, -2.6f, .16f,
                      c.materialMat(i, .55f + .4f * chase),
                      (.42f + .68f * chase) * c.luxury);
        if (c.tier >= 2 && i % 3 == 0)
          c.lineFade(x, baseY + .2f, -2.6f, x * .82f,
                     baseY + 3.4f + chase * 1.2f, -2.2f, .05f,
                     c.materialMat(i + 1, .7f),
                     (.20f + .45f * chase) * c.luxury, .03f);
      }
      break;
    }
  }
  // Companion ornament fill: varied multi-quad companions (orbs,
  // crystals, jewel boxes, lathe vases, halo rings, lanterns, candles,
  // star crosses) in three shells until the hero share is filled.
  // Grounded heroes keep companions above the floor; sky heroes get a
  // full spherical shell. Alpha scales with luxury so glowLuxury=0
  // genuinely thins the layer instead of backfilling it.
  int attempts = 0;
  for (int i = 0; int(c.b.quads.size()) < c.heroTarget && attempts < 260;
       ++i, ++attempts) {
    const float h1 = c.hash(uint32_t(8100 + i * 7));
    const float h2 = c.hash(uint32_t(8101 + i * 7));
    const float h3 = c.hash(uint32_t(8102 + i * 7));
    const float shell = float(i % 3);
    const float a = float(i) * 2.39996f + t * (.05f + .03f * shell);
    const float r = 4.4f + shell * 1.35f + h2 * 1.2f;
    const float lag = c.beatPhase >= 0.f
        ? std::sin((c.beatPhase - float(i) * .035f) * lp::kTau) : 0.f;
    const float x = std::cos(a) * r, z = std::sin(a) * r * .72f + .6f;
    float y = grounded ? -1.7f + shell * 1.9f + h3 * 2.6f
                       : -2.4f + shell * 2.2f + h3 * 3.4f;
    y += std::sin(t * 1.25f + float(i) * 1.7f) * (.18f + .30f * c.mid) +
         lag * (.12f + .28f * c.prePulse) + c.chorus * .7f +
         c.secondary * .22f;
    if (grounded) y = std::max(y, baseY + .95f);  // never through floor
    const Color mat = c.materialMat(i + index, .40f + .45f * h1);
    const float sz = .30f + .30f * h3;
    switch (i % 8) {
      case 0: c.sphereS(x, y, z, sz, mat, .95f * c.luxury, true);
              c.ringFlat(x, y, z, sz * 1.45f, sz * 1.65f, mat,
                         .55f * c.luxury, .5f, a); break;
      case 1: c.coneS(x, y, z, sz * .8f, sz * 3.2f, mat, .9f * c.luxury,
                      c.segS, .22f * std::sin(t + h1 * 8.f), true);
              c.layeredMote(x, y + sz * 1.9f, z, .12f, mat, .8f); break;
      case 2: c.bevel(x, y, z, sz * 1.5f, sz * 1.5f, sz * 1.5f, sz * .4f,
                      mat, .95f * c.luxury, t * .5f + float(i), true);
              c.layeredMote(x, y, z, .15f, c.C(1), .65f); break;
      case 3: c.latheAt(x, y - sz * 1.4f, z,
                        {{sz,0},{sz*.55f,sz*1.2f},{sz*.35f,sz*2.2f},
                         {sz*.75f,sz*2.8f}},
                        c.segS, mat, .95f * c.luxury);
              c.layeredMote(x, y + sz * 1.7f, z, .12f, c.goldMat(.9f),
                            .85f); break;
      case 4: c.ringFace(x, y, z, sz * 1.1f, sz * 1.35f, mat,
                         .8f * c.luxury, t * .8f + float(i)); break;
      case 5: c.lantern(x, y, z, .30f, mat); break;
      case 6: c.candle(x, y - .45f, z, .85f); break;
      default: c.starCross(x, y, z, .40f, mat, .85f * c.luxury);
               c.layeredMote(x, y, z, .13f, c.C(1), .7f); break;
    }
  }
}

// ---- Beta9 Incursion Impact sky event -------------------------------
// Built in the domainRoot frame (player at origin, +X right, +Y up,
// +Z locked bearing) at scale 1, bypassing hero/domain/composition/
// fx entirely. Budget 3600 is allocated planet surfaces ~1250,
// clouds/atmo/rings/moon ~450, sky/crack/wash ~550, impact ~800,
// surroundings ~350, reserve ~200 (unspent, HUD/lyric headroom); a
// crossfade budgetOverride degrades every allocation proportionally.
// Timeline (continuous in song progress, preview = .5 impact):
// planet A descends from far left-top, planet B rises from far
// right-bottom (asymmetric two directions, trails sampled from the
// same trajectory); angular diameter grows ~4 -> 7 -> 14 -> 28 ->
// ~51/43 degrees at chorus contact (perspective scale cheat: centres
// stay ~85 -> ~59 blocks out, inside fog range); fracture/shards
// after impact; bridge debris; ending wreck approaches the player
// (centres ~39 blocks, silhouette fills the view) and a short,
// segmented, alpha-capped flashbang fires at the very end as if the
// wreck hit the player's planet, then everything cleans up. The
// flash envelope is fixed-duration when durationSec is known
// (rise .85 s, peak, fall .35 s, once only, never strobing) and
// progress-based otherwise. All large geometry stays segmented so
// per-corner lyric protection remains fine-grained; flash alpha is
// bounded by the capped scene alpha (0.82 * intensity).
struct SkyEventResult {
  float planetRadius = 0, planetSeparation = 0, impact = 0;
  float skyRadius = 0, collisionDistance = 0, lowestLimbY = 0;
  float angularDiameter = 0, approach = 0, ending = 0, flash = 0;
  float fracture = 0, endingDistance = 0;
  Vec collisionWorld{}, centreA{}, centreB{};
  int planetQuads = 0, skyQuads = 0, impactQuads = 0;
  int surroundingsQuads = 0;
  int lineQuads = 0;  // Beta10: must stay 0 (no lines between planets)
};

inline SkyEventResult buildIncursionSkyEvent(Ctx& c, float progress,
                                             bool compact, int budget,
                                             float durationSec = 0.f) {
  SkyEventResult res;
  const float S = compact ? kIncursionCompactScale : 1.f;
  const float p = std::clamp(progress, 0.f, 1.f);
  const float t = c.t;
  const float beat = std::clamp(c.beat, 0.f, 1.2f);
  const float pulse = std::clamp(beat * .7f + c.bass * .6f, 0.f, 1.2f);
  auto smooth = [](float a, float b, float x) {
    const float u = std::clamp((x - a) / std::max(1e-5f, b - a), 0.f, 1.f);
    return u * u * (3.f - 2.f * u);
  };
  // Keyframed cinematic timeline. Centres are player-frame blocks
  // (unscaled); grow is the perspective radius factor (peak radii
  // 28/24 at chorus). A: left-top descending; B: right-bottom rising.
  struct Key { float p; Vec a, b, coll; float grow; };
  static constexpr Key kKeys[] = {
      {0.f,   {-66, 40, 40}, {64, 26, 48},   {0, 33, 44},    .11f},
      {.10f,  {-58, 38, 44}, {56, 26, 50},   {0, 32, 47},    .18f},
      {.25f,  {-46, 36, 46}, {44, 27, 50},   {0, 31.5f, 48}, .33f},
      {.40f,  {-33, 33, 45}, {32, 28, 49},   {0, 30.5f, 47}, .58f},
      {.50f,  {-23.5f, 31, 44}, {23.5f, 29, 48}, {0, 30, 46}, 1.f},
      {.68f,  {-20, 30, 44}, {20, 29, 46},   {0, 29.5f, 45}, .97f},
      {.85f,  {-17, 29, 42}, {17, 28, 43},   {0, 28.5f, 42.5f}, .92f},
      {.93f,  {-14, 25, 35}, {14, 24, 36},   {0, 24.5f, 35.5f}, .88f},
      {.985f, {-12, 22, 30}, {12, 21, 31},   {0, 21.5f, 30.5f}, .84f},
      {1.f,   {-12, 22, 30}, {12, 21, 31},   {0, 21.5f, 30.5f}, .84f},
  };
  auto timelineAt = [&](float pp, Vec& a, Vec& b, Vec& coll,
                        float& grow) {
    pp = std::clamp(pp, 0.f, 1.f);
    int i = 0;
    while (i < 8 && pp > kKeys[i + 1].p) ++i;
    const Key& k0 = kKeys[i];
    const Key& k1 = kKeys[i + 1];
    const float u = smooth(k0.p, k1.p, pp);
    a = (k0.a + (k1.a - k0.a) * u) * S;
    b = (k0.b + (k1.b - k0.b) * u) * S;
    coll = (k0.coll + (k1.coll - k0.coll) * u) * S;
    grow = k0.grow + (k1.grow - k0.grow) * u;
  };
  Vec centreA, centreB, coll;
  float grow = .11f;
  timelineAt(p, centreA, centreB, coll, grow);
  const float approach =
      std::clamp((grow - .11f) / .89f, 0.f, 1.f);  // 0 far .. 1 chorus
  const float rA = kIncursionPlanetRadius * grow * S;
  const float rB = kIncursionPlanetRadiusB * grow * S;
  const float ending = smooth(.85f, .985f, p);
  const float fracture = p < .5f ? 0.f
      : p < .68f ? .28f * smooth(.5f, .68f, p)
      : p < .85f ? .28f + .20f * smooth(.68f, .85f, p)
                 : .48f + .37f * ending;
  float impact = 0.f;
  if (p < .34f) impact = .10f * smooth(0.f, .34f, p);
  else if (p < .5f) impact = .10f + .90f * smooth(.34f, .5f, p);
  else if (p < .68f) impact = 1.f - .38f * smooth(.5f, .68f, p);
  else if (p < .85f) impact = .62f - .37f * smooth(.68f, .85f, p);
  else impact = .25f + .40f * ending;  // wreck, below chorus peak
  // Ending flashbang: once, short, clean. Fixed seconds when the
  // caller knows the duration; progress envelope otherwise.
  float flash = 0.f;
  if (durationSec > 20.f) {
    const float toEnd = (1.f - p) * durationSec;  // seconds left
    // Rise as toEnd falls 1.20 -> .35 s; fall .35 -> 0 s.
    flash = (toEnd >= 1.20f) ? 0.f
        : toEnd >= .35f ? smooth(0.f, .85f, 1.20f - toEnd)
                        : std::clamp(toEnd / .35f, 0.f, 1.f);
    flash = flash * flash * (3.f - 2.f * flash);
  } else {
    flash = p < .978f ? 0.f
        : p < .990f ? smooth(.978f, .990f, p)
                    : std::clamp((1.f - p) / .010f, 0.f, 1.f);
  }
  const float impactGlow =
      std::clamp(impact + c.chorus * .30f + flash * .5f, 0.f, 1.f);
  const float skyR = kIncursionSkyRadius * S;
  res.planetRadius = kIncursionPlanetRadius * S;  // peak radius
  res.planetSeparation = lp::length(centreB - centreA);
  res.impact = impact;
  res.skyRadius = skyR;
  res.collisionDistance = lp::length(coll);
  res.collisionWorld = c.P(coll.x, coll.y, coll.z);
  res.lowestLimbY = c.domainRoot.pos.y +
                    std::min(centreA.y - rA, centreB.y - rB);
  res.approach = approach;
  res.ending = ending;
  res.flash = flash;
  res.fracture = fracture;
  res.endingDistance =
      std::min(lp::length(centreA), lp::length(centreB));
  res.centreA = centreA;
  res.centreB = centreB;
  res.angularDiameter =
      2.f * std::atan2(rA, std::max(1.f, lp::length(centreA))) *
      180.f / lp::kPi;

  // Allocations (proportional degrade on budgetOverride).
  const float bScale = std::clamp(float(budget) / 3600.f, 0.f, 1.f);
  const int reserve = int(200.f * bScale);
  const int allocSky = int(550.f * bScale);
  const int allocSurface = int(1250.f * bScale);
  const int allocExtras = int(450.f * bScale);
  const int allocImpact = int(800.f * bScale);
  const int allocSurround =
      std::max(0, budget - reserve - allocSky - allocSurface -
                      allocExtras - allocImpact);
  const float segScale =
      std::clamp(std::pow(bScale, .65f), .22f, 1.f);
  auto segN = [&](int full, int lo) {
    return std::max(lo, int(std::lround(float(full) * segScale)));
  };
  // Clean finish: after the flash the wreck fades out before the
  // track truly ends so no giant geometry leaks into the next song.
  const float cleanFade = 1.f - .85f * smooth(.992f, 1.f, p);
  const float alpha = c.alpha * cleanFade;  // capped scene alpha
  const float glowF = alpha * (.45f + .55f *
      std::clamp(c.luxury, 0.f, 1.f));
  // Surroundings transform builds with the approach, not instantly.
  const float surroundF = .30f + .70f * std::max(approach, ending);
  const Color zoneA = c.C(0), zoneB = c.C(2), seam = c.C(1),
              deep = c.C(3);
  // World-space helpers in the player frame (root = domainRoot).
  auto W = [&](Vec v) { return c.P(v.x, v.y, v.z); };
  auto moteW = [&](Vec pos, float size, Color col, float a) {
    const Vec ctr = W(pos);
    const Vec r = c.root.right * size, u = c.root.up * size;
    c.b.quad(ctr - r - u, ctr + r - u, ctr + r + u, ctr - r + u, col, a,
             true, true);
  };
  auto shardW = [&](Vec pos, float size, float rot, Color col, float a) {
    const Vec ctr = W(pos);
    const Vec r = (c.root.right * std::cos(rot) +
                   c.root.up * std::sin(rot)) * size;
    const Vec u = (c.root.up * std::cos(rot) -
                   c.root.right * std::sin(rot)) * size;
    c.b.tri(ctr + u, ctr - r - u * .6f, ctr + r - u * .6f, col, a, true,
            true);
  };
  // Beta10: NO line geometry anywhere in the sky event (Ana: the
  // lines between the planets read as wires). lineW is kept only as
  // a counter so the smoke can assert lineQuads == 0; every former
  // line (tidal streams, crack rays, trails, horizon/zenith seam,
  // shockwave ring segments) is now soft plume motes, gas clouds,
  // shards or segmented bands.
  auto lineW = [&](Vec, Vec, float, Color, float, float) {
    ++res.lineQuads;
  };
  (void)lineW;  // counter only; no call sites by design (Beta10)
  auto zoneCol = [&](float x) {
    const float u = std::clamp(x / (14.f * S) * .5f + .5f, 0.f, 1.f);
    return lp::blendColor(zoneA, zoneB, u);
  };
  int sectionStart = 0;
  auto beginSection = [&](int alloc) {
    sectionStart = int(c.b.quads.size());
    c.b.budget = sectionStart + alloc;
  };
  auto sectionQuads = [&]() {
    return int(c.b.quads.size()) - sectionStart;
  };

  // ---- Sky / crack / ground wash (~550) -------------------------------
  beginSection(allocSky);
  {
    const int az = segN(44, 16);
    const int bands = bScale > .75f ? 7 : bScale > .35f ? 5 : 4;
    for (int band = 0; band < bands; ++band) {
      const float el0 = -.10f + 1.55f * float(band) / float(bands);
      const float el1 = -.10f + 1.55f * float(band + 1) / float(bands);
      const float aBand0 = alpha * surroundF *
          (.40f - .30f * float(band) / bands) *
          (.72f + .50f * impactGlow + .18f * pulse);
      const float aBand1 = alpha * surroundF *
          (.40f - .30f * float(band + 1) / bands) *
          (.72f + .50f * impactGlow + .18f * pulse);
      for (int i = 0; i < az; ++i) {
        const float az0 = lp::kTau * float(i) / float(az);
        const float az1 = lp::kTau * float(i + 1) / float(az);
        auto Pt = [&](float a, float el) {
          return Vec{std::cos(a) * std::cos(el) * skyR,
                     std::sin(el) * skyR,
                     std::sin(a) * std::cos(el) * skyR};
        };
        const Vec mid = Pt((az0 + az1) * .5f, (el0 + el1) * .5f);
        Color col = lp::blendColor(zoneCol(mid.x), deep,
                                   .25f + .55f * float(band) / bands);
        // Seam brightening where the two zones meet (x ~ 0 plane).
        const float seamU = std::clamp(
            1.f - std::abs(mid.x) / (skyR * .30f), 0.f, 1.f);
        col = lp::blendColor(col, seam, seamU * seamU *
                                           (.35f + .45f * impactGlow));
        c.b.quadAlpha(W(Pt(az0, el0)), W(Pt(az1, el0)), W(Pt(az1, el1)),
                      W(Pt(az0, el1)), col, {aBand0, aBand0, aBand1, aBand1},
                      true, true);
      }
    }
    // Ground light wash: segmented annulus sectors (no floor disc,
    // no centre), two-zone coloured, brighter toward the planets.
    const int washAz = segN(44, 20);
    const float washR[5] = {3.f, 8.f, 15.f, 24.f, 36.f};
    const int washRings = bScale > .35f ? 4 : 3;
    for (int ring = 0; ring < washRings; ++ring)
      for (int i = 0; i < washAz; ++i) {
        if (c.hash(uint32_t(3100 + ring * 131 + i)) < .12f) continue;
        const float a0 = lp::kTau * float(i) / float(washAz);
        const float a1 = lp::kTau * float(i + 1) / float(washAz);
        auto Pt = [&](float a, float r) {
          return Vec{std::cos(a) * r * S, .07f, std::sin(a) * r * S};
        };
        const Vec mid = Pt((a0 + a1) * .5f,
                           (washR[ring] + washR[ring + 1]) * .5f);
        const float front = std::clamp(mid.z / (30.f * S), -1.f, 1.f);
        const float a = alpha * surroundF * (.34f - .07f * float(ring)) *
                        (.55f + .45f * impactGlow + .25f * pulse) *
                        (.65f + .35f * front);
        c.b.quadAlpha(W(Pt(a0, washR[ring])), W(Pt(a1, washR[ring])),
                      W(Pt(a1, washR[ring + 1])),
                      W(Pt(a0, washR[ring + 1])), zoneCol(mid.x),
                      {a, a, a * .45f, a * .45f}, true, true);
      }
    // Horizon fault: a jagged chain of soft glow motes (Beta10:
    // no line ring), brighter with impact, in every azimuth.
    const int crackSegs = segN(56, 24);
    for (int i = 0; i < crackSegs; ++i) {
      const float a = lp::kTau * float(i) / float(crackSegs);
      const float jag = (c.hash(uint32_t(3200 + i)) - .5f) * 3.2f * S;
      const Vec pt{std::cos(a) * skyR * .94f,
                   (2.4f * S + jag) * (1.f + .35f * impactGlow),
                   std::sin(a) * skyR * .94f};
      const float aMain = glowF * (.30f + .60f * impactGlow) *
                          (.75f + .35f * pulse);
      moteW(pt, (1.1f + .9f * impactGlow) * S,
            lp::blendColor(zoneCol(pt.x), seam, .45f), aMain);
      if (i % 3 == 0)
        moteW(Vec{pt.x * .985f, pt.y + 1.8f * S, pt.z * .985f},
              .8f * S, zoneCol(pt.x), aMain * .5f);
    }
    // Zenith boundary: sparse soft motes along the overhead arc
    // where the two universe zones meet (no seam line).
    const int seamSegs = segN(20, 10);
    for (int i = 0; i <= seamSegs; ++i) {
      const float u = float(i) / float(seamSegs);
      const float ang = -1.25f + u * 2.5f;
      const Vec pt{(c.hash(uint32_t(3300 + i)) - .5f) * 3.5f * S,
                   std::cos(ang) * skyR * .96f,
                   std::sin(ang) * skyR * .96f};
      moteW(pt, (1.4f + 1.2f * impactGlow) * S, seam,
            glowF * (.16f + .34f * impactGlow));
    }
    // Fill: two-zone stars pinned to the dome.
    for (int i = 0; sectionQuads() < allocSky - 2 && i < allocSky * 2;
         ++i) {
      const float h1 = c.hash(uint32_t(3400 + i * 3));
      const float h2 = c.hash(uint32_t(3401 + i * 3));
      const float a = h1 * lp::kTau, el = .06f + h2 * 1.25f;
      const Vec pos{std::cos(a) * std::cos(el) * skyR * .92f,
                    std::sin(el) * skyR * .92f,
                    std::sin(a) * std::cos(el) * skyR * .92f};
      moteW(pos, (.16f + .22f * h2) * S,
            lp::blendColor(zoneCol(pos.x), seam, .5f),
            glowF * (.30f + .60f * std::abs(std::sin(t * 1.9f +
                                                     h1 * 21.f))));
    }
  }
  res.skyQuads = sectionQuads();

  // ---- Planet surfaces (~1250, LOD by angular size) -------------------
  c.b.lightDir = lp::normalized(c.root.right * -.35f + c.root.up * .75f +
                                   c.root.forward * .55f,
                               {0, 1, 0});
  auto planetTransform = [&](Vec centre, float yaw, float pitch,
                             float roll) {
    Transform tr;
    tr.pos = W(centre);
    tr.right = c.root.right; tr.up = c.root.up;
    tr.forward = c.root.forward;
    tr.yaw = yaw; tr.pitch = pitch; tr.roll = roll;
    return tr;
  };
  using PlanetSpec = Builder::PlanetSpec;
  PlanetSpec specA, specB;
  specA.ocean = lp::blendColor(seam, Color{.05f, .25f, .85f}, .55f);
  specA.oceanDeep = lp::blendColor(deep, Color{.02f, .08f, .40f}, .6f);
  specA.land = lp::blendColor(zoneA, Color{.15f, .70f, .45f}, .45f);
  specA.landHi = lp::blendColor(seam, Color{.95f, .90f, .70f}, .55f);
  specA.night = lp::blendColor(deep, Color{.03f, .04f, .14f}, .6f);
  specA.city = lp::blendColor(seam, Color{1.f, .85f, .55f}, .4f);
  specA.lava = lp::blendColor(zoneB, Color{1.f, .40f, .08f}, .55f);
  specA.seed = 101; specA.seaLevel = -.05f;
  specA.moisture = .35f;  // greener/forested world
  specB.ocean = lp::blendColor(zoneB, Color{.30f, .08f, .55f}, .55f);
  specB.oceanDeep = lp::blendColor(deep, Color{.10f, .02f, .28f}, .6f);
  specB.land = lp::blendColor(zoneB, Color{.90f, .45f, .25f}, .45f);
  specB.landHi = lp::blendColor(zoneA, Color{1.f, .85f, .60f}, .5f);
  specB.night = lp::blendColor(deep, Color{.10f, .03f, .12f}, .6f);
  specB.city = lp::blendColor(zoneB, Color{1.f, .80f, .50f}, .4f);
  specB.lava = lp::blendColor(seam, Color{1.f, .45f, .10f}, .45f);
  specB.seed = 733; specB.seaLevel = .12f;
  specB.moisture = -.45f;  // drier/desert world
  const float lavaU = std::clamp(impactGlow * 1.15f, 0.f, 1.f);
  // Far planets are faint points; alpha grows with angular size.
  specA.alpha = specB.alpha = alpha * (.35f + .65f * approach);
  specA.impact = specB.impact = lavaU;
  specA.fracture = specB.fracture = fracture;
  specA.impactDir = lp::normalized(W(coll) - W(centreA), c.root.right);
  specB.impactDir = lp::normalized(W(coll) - W(centreB), -c.root.right);
  beginSection(allocSurface);
  {
    // Approach trails: sampled from the same trajectory at earlier
    // progress, so each planet visibly arrives from its own
    // direction (A left-top descending, B right-bottom rising).
    for (int k = 4; k >= 1; --k) {
      Vec pa, pb, pc; float pg = grow;
      timelineAt(p - .011f * float(k), pa, pb, pc, pg);
      const float ta = glowF * (.16f + .50f * approach) *
                       (1.f - .16f * float(k));
      // Beta10: soft afterglow motes only, no trail lines.
      moteW(pa, std::max(.22f, rA * .16f) * (1.f - .12f * float(k)),
            seam, ta * .55f);
      moteW(pb, std::max(.22f, rB * .16f) * (1.f - .12f * float(k)),
            zoneB, ta * .55f);
    }
    // LOD follows angular size: 16x10 tiny/far -> 48x26 at chorus.
    const int pSeg = segN(int(std::lround(16.f + 32.f * approach)), 12);
    const int pRings = segN(int(std::lround(10.f + 16.f * approach)), 7);
    // Separate spin + pole tilt per planet.
    c.b.planetSphere(planetTransform(centreA, t * .050f, .10f, .32f), {},
                     rA, pSeg, pRings, specA);
    c.b.planetSphere(
        planetTransform(centreB, 2.1f - t * .037f, .18f, -.48f), {}, rB,
        pSeg, pRings, specB);
    // Fill: limb glow motes hugging both silhouettes (capped while
    // the planets are still tiny so filler cannot dwarf them).
    const int surfaceFillCap =
        std::min(allocSurface - 2,
                 sectionQuads() + int(140.f * approach) + 24);
    for (int i = 0; sectionQuads() < surfaceFillCap &&
                    i < allocSurface * 2; ++i) {
      const bool isA = (i & 1) == 0;
      const Vec ctr = isA ? centreA : centreB;
      const float rr = (isA ? rA : rB) * 1.015f;
      const float a = c.hash(uint32_t(3500 + i)) * lp::kTau;
      moteW(Vec{ctr.x + std::cos(a) * rr, ctr.y + std::sin(a) * rr,
                ctr.z},
            std::max(.08f, .30f * grow) * S, isA ? seam : zoneB,
            glowF * (.25f + .45f * impactGlow));
    }
  }
  const int surfaceQuads = sectionQuads();

  // ---- Clouds / atmosphere / rings / moon (~450) -----------------------
  beginSection(allocExtras);
  {
    // Cloud shells: separate rotation + poles from the surfaces.
    PlanetSpec cloudA = specA, cloudB = specB;
    cloudA.clouds = cloudB.clouds = true;
    cloudA.cloud = lp::blendColor(seam, Color{1, 1, 1}, .65f);
    cloudB.cloud = lp::blendColor(zoneB, Color{1, 1, 1}, .60f);
    cloudA.seed = 211; cloudB.seed = 947;
    cloudA.cloudCover = .50f; cloudB.cloudCover = .56f;
    cloudA.alpha = cloudB.alpha =
        alpha * .85f * (.35f + .65f * approach);
    cloudA.fracture = cloudB.fracture = fracture * .7f;
    const int cSeg = segN(int(std::lround(12.f + 12.f * approach)), 9);
    const int cRings = segN(int(std::lround(6.f + 6.f * approach)), 5);
    c.b.planetSphere(planetTransform(centreA, .7f + t * .073f, .06f,
                                     .38f),
                     {}, rA * 1.025f, cSeg, cRings, cloudA);
    c.b.planetSphere(planetTransform(centreB, 3.4f - t * .058f, .22f,
                                     -.55f),
                     {}, rB * 1.025f, cSeg, cRings, cloudB);
    // Two-colour atmosphere rims (opposite limbs, opposite universes).
    const int atmoSeg = segN(36, 14);
    const float atmoA = glowF * (.55f + .45f * impactGlow) *
                        (1.f + .25f * pulse);
    c.b.atmosphereRim(W(centreA), rA * 1.01f, atmoSeg, 2, seam, zoneB,
                      c.root.right, atmoA);
    c.b.atmosphereRim(W(centreB), rB * 1.01f, atmoSeg, 2, seam, zoneB,
                      c.root.right, atmoA);
    // Rings: broad tilted ring on B, faint ring on A, segmented bands
    // with fractured gaps (worse after impact).
    auto planetRing = [&](Vec ctr, float rIn, float rOut, int segs,
                          int bands, float tilt, Color col, float a) {
      for (int band = 0; band < bands; ++band) {
        const float rr0 = rIn + (rOut - rIn) * float(band) / bands;
        const float rr1 = rIn + (rOut - rIn) * float(band + 1) / bands;
        for (int i = 0; i < segs; ++i) {
          if (c.hash(uint32_t(3600 + band * 197 + i)) <
              .10f + .25f * impact)
            continue;
          const float a0 = lp::kTau * float(i) / float(segs) + t * .03f;
          const float a1 = lp::kTau * float(i + 1) / float(segs) +
                           t * .03f;
          auto Pt = [&](float ang, float rr) {
            return Vec{ctr.x + std::cos(ang) * rr,
                       ctr.y + std::sin(ang) * rr * std::sin(tilt),
                       ctr.z + std::sin(ang) * rr * std::cos(tilt)};
          };
          c.b.quadAlpha(W(Pt(a0, rr0)), W(Pt(a1, rr0)), W(Pt(a1, rr1)),
                        W(Pt(a0, rr1)), col,
                        {a, a, a * .4f, a * .4f}, true, true);
        }
      }
    };
    planetRing(centreB, rB * 1.30f, rB * 1.85f, segN(48, 18), 2, -.42f,
               lp::blendColor(zoneB, seam, .35f),
               alpha * (.38f + .25f * impactGlow));
    planetRing(centreA, rA * 1.22f, rA * 1.48f, segN(36, 14), 1, .30f,
               lp::blendColor(seam, zoneA, .35f),
               alpha * (.20f + .15f * impactGlow));
    // Moon orbiting planet A (own surface, terminator, lava facing).
    const float moonAng = t * .16f + .8f;
    const Vec moon{centreA.x + std::cos(moonAng) * rA * 1.55f,
                   centreA.y + rA * .72f + std::sin(t * .4f) * S,
                   centreA.z + std::sin(moonAng) * rA * .55f};
    PlanetSpec specM;
    specM.ocean = lp::blendColor(zoneA, Color{.45f, .48f, .60f}, .6f);
    specM.oceanDeep = lp::blendColor(deep, Color{.12f, .12f, .20f}, .6f);
    specM.land = lp::blendColor(seam, Color{.70f, .72f, .78f}, .55f);
    specM.landHi = Color{.95f, .96f, 1.f};
    specM.night = deep; specM.city = seam;
    specM.lava = specA.lava; specM.seed = 389; specM.seaLevel = .3f;
    specM.alpha = alpha * (.35f + .65f * approach);
    specM.impact = lavaU * .7f; specM.fracture = fracture * .5f;
    specM.impactDir = lp::normalized(W(coll) - W(moon), c.root.right);
    c.b.planetSphere(planetTransform(moon, t * .09f, 0.f, .2f), {},
                     std::max(.35f, 3.4f * grow) * S, segN(12, 8),
                     segN(8, 5), specM);
    // Fill: ring dust + moon trail motes (approach-capped).
    const int extrasFillCap =
        std::min(allocExtras - 2,
                 sectionQuads() + int(120.f * approach) + 20);
    for (int i = 0; sectionQuads() < extrasFillCap &&
                    i < allocExtras * 2; ++i) {
      const float h1 = c.hash(uint32_t(3700 + i * 3));
      const float a = h1 * lp::kTau + t * .05f;
      const float rr = rB * (1.32f + .5f * c.hash(uint32_t(3701 + i * 3)));
      moteW(Vec{centreB.x + std::cos(a) * rr,
                centreB.y + std::sin(a) * rr * std::sin(-.42f),
                centreB.z + std::sin(a) * rr * std::cos(-.42f)},
            std::max(.06f, .18f * grow) * S, i & 1 ? zoneB : seam,
            glowF * (.30f + .50f * impactGlow));
    }
  }
  res.planetQuads = surfaceQuads + sectionQuads();

  // ---- Impact: shockwave / ballistic debris / streams (~800) ----------
  beginSection(allocImpact);
  {
    const float age = std::max(0.f, p - .5f);
    const float shockR = std::min(56.f, 5.f + age * 190.f) * S *
                         (1.f + .05f * pulse);
    // Contact flash: segmented fan facing the player.
    {
      const int fan = segN(40, 16);
      const float fr = (4.5f + 9.f * impactGlow) * S *
                       (1.f + .18f * pulse);
      for (int i = 0; i < fan; ++i) {
        const float a0 = lp::kTau * float(i) / float(fan);
        const float a1 = lp::kTau * float(i + 1) / float(fan);
        const Vec p0{coll.x + std::cos(a0) * fr, coll.y + std::sin(a0) * fr,
                     coll.z - 1.f * S};
        const Vec p1{coll.x + std::cos(a1) * fr, coll.y + std::sin(a1) * fr,
                     coll.z - 1.f * S};
        const float a = glowF * (.25f + .75f * impactGlow);
        c.b.quadAlpha(W(p0), W(p1), W(coll), W(coll),
                      i & 1 ? seam : Color{1.f, .92f, .80f},
                      {a * .08f, a * .08f, a, a}, true, true);
      }
    }
    // Shockwave rings expanding from the collision point (precursor
    // rings before contact, quiet rings in the bridge, shatter ring
    // in the outro via impactGlow).
    const int shockRings = bScale > .3f ? 3 : 2;
    for (int ring = 0; ring < shockRings; ++ring) {
      const float rr = shockR * (.55f + .28f * float(ring)) +
                       float(ring) * 2.f * S;
      const int segs = segN(64, 24);
      for (int i = 0; i < segs; ++i) {
        if ((i + ring * 2) % 7 == 6) continue;  // fractured gaps
        const float a0 = lp::kTau * float(i) / float(segs) +
                         t * .04f * float(ring + 1);
        const float a1 = lp::kTau * float(i + 1) / float(segs) +
                         t * .04f * float(ring + 1);
        auto Pt = [&](float a) {
          return Vec{coll.x + std::cos(a) * rr,
                     coll.y + std::sin(a) * rr * .82f,
                     coll.z + std::sin(a) * rr * .30f};
        };
        const float a = glowF * (.18f + .82f * impactGlow) *
                        (1.f - .22f * float(ring)) *
                        (.75f + .40f * pulse);
        // Beta10: soft band segment, not a line segment.
        const float bw = (.55f - .10f * float(ring)) * S *
                         (1.f + .35f * pulse);
        const Vec q0 = Pt(a0), q1 = Pt(a1);
        const Vec mid{(q0.x + q1.x) * .5f, (q0.y + q1.y) * .5f,
                      (q0.z + q1.z) * .5f};
        moteW(mid, bw, i & 1 ? zoneB : seam, a * .8f);
      }
    }
    // Beta10: no crack rays / tidal stream lines between the
    // planets. Instead: an atmosphere plume -- soft layered gas
    // motes torn from both surfaces and swelling through the
    // contact zone, plus ejecta shards. Natural, volumetric,
    // strongest on approach and at impact.
    {
      const int plumes = segN(90, 30);
      const float plumeA = glowF * (.30f + .70f * impactGlow);
      for (int i = 0; i < plumes; ++i) {
        const float h1 = c.hash(uint32_t(3900 + i * 3));
        const float h2 = c.hash(uint32_t(3901 + i * 3));
        const float h3 = c.hash(uint32_t(3902 + i * 3));
        const float u = std::fmod(h1 + t * .045f * (.6f + h2), 1.f);
        const Vec from{centreA.x + rA * .80f,
                       centreA.y + (h2 - .5f) * rA * 1.15f,
                       centreA.z + (h3 - .5f) * rA * .55f};
        const Vec to{centreB.x - rB * .80f,
                     centreB.y + (h3 - .5f) * rB * 1.15f,
                     centreB.z + (h2 - .5f) * rB * .55f};
        const Vec mid{coll.x + (h2 - .5f) * 7.f * S,
                      coll.y + (h1 - .5f) * 11.f * S +
                          std::sin(t * .9f + h3 * 9.f) * 1.5f * S,
                      coll.z + (h3 - .5f) * 6.f * S};
        const Vec pos = from * ((1.f - u) * (1.f - u)) +
                        mid * (2.f * (1.f - u) * u) + to * (u * u);
        const float swell = std::sin(u * lp::kPi);
        moteW(pos, (.55f + 1.5f * swell * grow) * S *
                       (.7f + .6f * h3),
              u < .5f ? seam : zoneB,
              plumeA * (.18f + .55f * swell) *
                  (.7f + .3f * std::sin(t * 2.f + h1 * 17.f)));
        if (i % 5 == 0)
          shardW(pos, (.3f + .5f * h2) * S, t * .5f + h1 * 6.f,
                 u < .5f ? zoneA : zoneB, alpha * .7f);
      }
    }
    // Ballistic debris: flung from the contact point after impact
    // (gravity arc), drifting quietly in the bridge, second shatter
    // burst in the outro; before contact it streams inward.
    const int debris = segN(120, 36);
    for (int i = 0; i < debris; ++i) {
      const float h1 = c.hash(uint32_t(4000 + i * 5));
      const float h2 = c.hash(uint32_t(4001 + i * 5));
      const float h3 = c.hash(uint32_t(4002 + i * 5));
      const float ang = h1 * lp::kTau;
      const Vec dir{std::cos(ang), std::sin(ang) * .85f,
                    (h3 - .5f) * .9f};
      float dist;
      if (p < .5f) {  // inward stream toward the contact point
        const float u = std::fmod(h2 + t * .05f, 1.f);
        dist = (1.f - u) * 30.f * S;
      } else {
        const float speed = (26.f + 60.f * h2) * S;
        dist = speed * age * 2.2f +
               (p > .85f ? (p - .85f) * 90.f * S * h3 : 0.f);
      }
      Vec pos = coll + dir * dist;
      pos.y -= age * age * 160.f * S * (.4f + h3);  // gravity arc
      pos.x += std::sin(t * .7f + h1 * 17.f) * .5f * S;
      const float sz = (.35f + .85f * h3) * S;
      shardW(pos, sz, t * (.4f + h2) + h1 * 6.f,
             pos.x < 0 ? zoneA : zoneB,
             alpha * (.55f + .45f * impactGlow));
      if (i & 1)  // soft afterglow, no motion-trail line (Beta10)
        moteW(pos - dir * (1.6f * S), .34f * S,
              pos.x < 0 ? seam : zoneB,
              glowF * (.16f + .34f * impactGlow));
    }
    // Shockwave shell: segmented expanding dome bands around the
    // collision point (not just rings), strongest at chorus/ending.
    if (impactGlow > .18f) {
      const int shellAz = segN(36, 16), shellBands = 3;
      const float shellR = shockR * .92f;
      for (int band = 0; band < shellBands; ++band) {
        const float el0 = -.25f + 1.35f * float(band) / shellBands;
        const float el1 = -.25f + 1.35f * float(band + 1) / shellBands;
        for (int i = 0; i < shellAz; ++i) {
          if ((i + band) % 5 == 4) continue;  // fractured shell gaps
          const float a0 = lp::kTau * float(i) / float(shellAz);
          const float a1 = lp::kTau * float(i + 1) / float(shellAz);
          auto Pt = [&](float a, float el) {
            return Vec{coll.x + std::cos(a) * std::cos(el) * shellR,
                       coll.y + std::sin(el) * shellR * .82f,
                       coll.z + std::sin(a) * std::cos(el) * shellR *
                                    .45f};
          };
          const float a = glowF * impactGlow * .30f *
                          (1.f - .25f * float(band)) *
                          (.75f + .45f * pulse);
          c.b.quadAlpha(W(Pt(a0, el0)), W(Pt(a1, el0)), W(Pt(a1, el1)),
                        W(Pt(a0, el1)), i & 1 ? zoneB : seam,
                        {a, a, a * .35f, a * .35f}, true, true);
        }
      }
    }
    // Wreck shards orbiting both fractured planets (ending-weighted).
    if (fracture > .05f) {
      const int shards = segN(56, 18);
      for (int i = 0; i < shards; ++i) {
        const bool isA = (i & 1) == 0;
        const Vec ctr = isA ? centreA : centreB;
        const float rr = (isA ? rA : rB) * (1.08f + .55f *
            c.hash(uint32_t(4450 + i * 3)));
        const float a = c.hash(uint32_t(4451 + i * 3)) * lp::kTau +
                        t * (.05f + .04f * c.hash(uint32_t(4452 + i)));
        const Vec pos{ctr.x + std::cos(a) * rr,
                      ctr.y + std::sin(a) * rr * .62f,
                      ctr.z + std::sin(a) * rr * .38f};
        shardW(pos, (.35f + 1.1f * fracture) * S *
                        (.5f + c.hash(uint32_t(4453 + i))),
               t * .5f + a, isA ? zoneA : zoneB,
               alpha * (.45f + .55f * fracture));
      }
    }
    // Ending flashbang veil: segmented shell around the player
    // (never one fullscreen quad), alpha bounded by the capped
    // scene alpha so intensity still controls peak brightness and
    // per-corner lyric protection keeps lyrics readable.
    if (flash > .01f) {
      const int veilAz = segN(36, 18), veilBands = 5;
      const float veilR = 9.f * S;
      for (int band = 0; band < veilBands; ++band) {
        const float el0 = -.30f + 1.75f * float(band) / veilBands;
        const float el1 = -.30f + 1.75f * float(band + 1) / veilBands;
        for (int i = 0; i < veilAz; ++i) {
          const float a0 = lp::kTau * float(i) / float(veilAz);
          const float a1 = lp::kTau * float(i + 1) / float(veilAz);
          auto Pt = [&](float a, float el) {
            return Vec{std::cos(a) * std::cos(el) * veilR,
                       std::sin(el) * veilR + 1.6f * S,
                       std::sin(a) * std::cos(el) * veilR};
          };
          const float va = alpha * flash *
              (.55f + .45f * std::sin(lp::kPi * float(band) /
                                      float(veilBands)));
          c.b.quadAlpha(W(Pt(a0, el0)), W(Pt(a1, el0)), W(Pt(a1, el1)),
                        W(Pt(a0, el1)), Color{1.f, .97f, .92f},
                        {va, va, va, va}, true, true);
        }
      }
    }
    // Fill: ejecta motes inside the shockwave volume.
    const int impactFillCap =
        std::min(allocImpact - 2,
                 sectionQuads() + int(160.f * std::max(approach,
                                                        ending)) + 30);
    for (int i = 0; sectionQuads() < impactFillCap &&
                    i < allocImpact * 2; ++i) {
      const float h1 = c.hash(uint32_t(4100 + i * 3));
      const float h2 = c.hash(uint32_t(4101 + i * 3));
      const float a = h1 * lp::kTau;
      const float rr = shockR * std::sqrt(h2) * 1.05f;
      const Vec pos{coll.x + std::cos(a) * rr,
                    coll.y + std::sin(a) * rr * .82f,
                    coll.z + (h2 - .5f) * 10.f * S};
      moteW(pos, (.14f + .22f * h2) * S, i & 1 ? zoneB : seam,
            glowF * (.25f + .65f * impactGlow) *
                (.6f + .4f * std::abs(std::sin(t * 2.6f + h1 * 19.f))));
    }
  }
  res.impactQuads = sectionQuads();

  // ---- Surroundings: all-azimuth debris + particles (~350) -------------
  beginSection(allocSurround);
  {
    const int debris = segN(150, 40);
    for (int i = 0; i < debris; ++i) {
      const float h1 = c.hash(uint32_t(4200 + i * 5));
      const float h2 = c.hash(uint32_t(4201 + i * 5));
      const float h3 = c.hash(uint32_t(4202 + i * 5));
      const float a = h1 * lp::kTau + t * .012f * (i & 1 ? 1.f : -1.f);
      const float rr = (13.f + 40.f * h2) * S;
      const Vec pos{std::cos(a) * rr,
                    (.6f + 17.f * h3) * S +
                        std::sin(t * .8f + h1 * 23.f) * .6f * S +
                        impactGlow * 1.2f * S * h2,
                    std::sin(a) * rr};
      shardW(pos, (.30f + .80f * h3) * S, t * .3f + h1 * 6.f,
             lp::blendColor(zoneCol(pos.x), deep, .25f),
             alpha * surroundF * (.50f + .40f * impactGlow));
      if (i % 3 == 0)
        moteW(pos, .16f * S, pos.x < 0 ? seam : zoneB,
              glowF * (.35f + .55f * pulse));
    }
    // Two-colour particle volume around the player.
    const int parts = segN(210, 50);
    for (int i = 0; i < parts; ++i) {
      const float h1 = c.hash(uint32_t(4300 + i * 5));
      const float h2 = c.hash(uint32_t(4301 + i * 5));
      const float h3 = c.hash(uint32_t(4302 + i * 5));
      const float a = h1 * lp::kTau + t * .03f;
      const float rr = (5.f + 34.f * std::sqrt(h2)) * S;
      const float rise = std::fmod(h3 + t * .02f * (.6f + h1), 1.f);
      const Vec pos{std::cos(a) * rr, (.3f + 15.f * rise) * S,
                    std::sin(a) * rr};
      moteW(pos, (.09f + .13f * h3) * S * (1.f + .35f * pulse),
            pos.x < 0 ? seam : zoneB,
            glowF * (.30f + .60f * std::abs(std::sin(t * 2.2f +
                                                     h1 * 25.f))) *
                std::sin(rise * lp::kPi));
    }
    // Fill: distant two-zone specks (approach-capped).
    const int surroundFillCap =
        std::min(allocSurround - 2,
                 sectionQuads() + int(110.f * std::max(approach,
                                                        ending)) + 24);
    for (int i = 0; sectionQuads() < surroundFillCap &&
                    i < allocSurround * 2; ++i) {
      const float h1 = c.hash(uint32_t(4400 + i * 3));
      const float h2 = c.hash(uint32_t(4401 + i * 3));
      const float a = h1 * lp::kTau;
      const float rr = (30.f + 34.f * h2) * S;
      const Vec pos{std::cos(a) * rr, (2.f + 26.f * h2) * S,
                    std::sin(a) * rr};
      moteW(pos, .20f * S, pos.x < 0 ? seam : zoneB,
            glowF * (.25f + .55f * impactGlow));
    }
  }
  res.surroundingsQuads = sectionQuads();
  c.b.budget = budget;  // reserve stays unspent
  return res;
}

// Particle/fx phase (20% share): intro reveal + title, chorus burst,
// deferred hero particles/stars, domain particle volume, companions.
inline void buildFx(Ctx& c, int index) {
  c.root = c.heroRoot;
  c.introReveal();
  if (c.global.intro && c.introAge < 4.2f) {
    // Title glyphs keep their authored size at the monument (the
    // monument root scale would make them span the whole sky).
    const Transform monumentRoot = c.root;
    c.root.scale = {c.monumentUnit, c.monumentUnit, c.monumentUnit};
    const float fadeIn = std::clamp(c.introAge / .7f, 0.f, 1.f);
    const float fadeOut = std::clamp((4.2f - c.introAge) / 1.1f, 0.f, 1.f);
    c.titleGlyphs(kCatalog[size_t(index)].environment.data(),
                  std::min(fadeIn, fadeOut) * .95f);
    c.root = monumentRoot;
  }
  c.chorusBurst(index);
  c.replayFx();
  if (c.domainOn) {
    c.root = c.domainRoot;
    c.domainParticles(index);
    c.root = c.heroRoot;
  }
  c.companions(index);
  // Beta22 per-scene atmosphere fill (replaces the generic particle
  // fill): zoned colours (azimuth sector -> palette role, descriptor
  // accent every 5th) and motion/shape from the descriptor
  // atmosphere kind -- falling petals/snow/confetti, rising
  // bubbles/embers/sparks, rain/infall streaks, orbiting dust,
  // fog/sand drift. Scaled by particle density via particleTarget.
  {
    const WorldDescriptor& d = worldDescriptor(index);
    enum class Motion { Fall, Rise, Streak, Orbit, Drift };
    Motion motion = Motion::Drift;
    float speed = .05f;
    switch (d.atmosphere) {
      case AtmosphereKind::Petals: case AtmosphereKind::MarigoldPetals:
      case AtmosphereKind::Snow: case AtmosphereKind::Ash:
      case AtmosphereKind::Confetti: case AtmosphereKind::PaperBits:
      case AtmosphereKind::Pollen:
        motion = Motion::Fall; speed = .045f; break;
      case AtmosphereKind::Bubbles: case AtmosphereKind::Embers:
      case AtmosphereKind::Sparks: case AtmosphereKind::Plankton:
      case AtmosphereKind::StarLanterns: case AtmosphereKind::Bells:
        motion = Motion::Rise; speed = .055f; break;
      case AtmosphereKind::Rain: case AtmosphereKind::StormRain:
      case AtmosphereKind::NeonStreaks: case AtmosphereKind::Infall:
        motion = Motion::Streak; speed = .16f; break;
      case AtmosphereKind::MoonMotes: case AtmosphereKind::OrbitDust:
      case AtmosphereKind::AsteroidDust:
      case AtmosphereKind::ShardGlints:
      case AtmosphereKind::DoorSparkles:
        motion = Motion::Orbit; speed = .10f; break;
      default: break;
    }
    const bool flake = d.atmosphere == AtmosphereKind::Petals ||
        d.atmosphere == AtmosphereKind::MarigoldPetals ||
        d.atmosphere == AtmosphereKind::Confetti ||
        d.atmosphere == AtmosphereKind::PaperBits;
    int attempts = 0;
    for (int i = 0; int(c.b.quads.size()) < c.particleTarget &&
                    attempts < 1400; ++i, ++attempts) {
      c.fillUnit(int(c.b.quads.size()), c.particleTarget);
      const float h1 = c.hash(uint32_t(9100 + i * 7));
      const float h2 = c.hash(uint32_t(9101 + i * 7));
      const float h3 = c.hash(uint32_t(9102 + i * 7));
      const float tw = .30f + .70f * std::abs(std::sin(
          c.t * 2.3f + h1 * 23.f +
          (c.beatPhase >= 0.f ? c.beatPhase * lp::kTau : 0.f)));
      const bool inDomain = c.domainOn && (i & 1);
      c.root = inDomain ? c.domainRoot : c.heroRoot;
      // 1.9.10: worldRadius is the sky radius; the fill dresses
      // the surrounding world, sizes scaled by worldF (below).
      const float maxR = inDomain ? c.worldRadius * .80f : 8.5f;
      const float maxY = inDomain
          ? std::min(34.f, c.worldRadius * .48f) : 7.f;
      const float baseY = inDomain ? .3f : -2.f;
      const float fxS = inDomain ? std::max(1.f, c.worldF * 2.6f)
                                 : 1.f;
      float a = h1 * lp::kTau + d.bearing;
      float r = maxR * (inDomain ? .20f + .80f * std::sqrt(h2)
                                 : std::sqrt(h2));  // face-clear
      const float cycle = std::fmod(
          h3 + c.t * speed * (0.6f + 0.8f * h1), 1.f);
      float y = baseY + maxY * h3 + c.chorus * .6f;
      switch (motion) {
        case Motion::Fall:
          y = baseY + maxY * (1.f - cycle);
          a += std::sin(c.t * 1.3f + h1 * 9.f) * .06f;
          break;
        case Motion::Rise:
          y = baseY + maxY * cycle;
          a += std::sin(c.t * 1.1f + h1 * 7.f) * .05f;
          break;
        case Motion::Orbit:
          a += c.t * speed * (0.5f + h2);
          y = baseY + maxY * (.25f + .6f * h3) +
              std::sin(c.t + h1 * 6.f) * .3f;
          break;
        case Motion::Streak:
          y = baseY + maxY * (1.f - std::fmod(cycle * 3.f, 1.f));
          break;
        case Motion::Drift:
          a += c.t * .03f;
          y = baseY + maxY * (.15f + .7f * h3);
          break;
      }
      const float x = std::cos(a) * r, z = std::sin(a) * r;
      const float wrapFade =
          motion == Motion::Fall || motion == Motion::Rise
              ? cycleFade01(cycle)
              : motion == Motion::Streak
                    ? cycleFade01(std::fmod(cycle * 3.f, 1.f))
                    : 1.f;
      const float fadeMul = wrapFade *
          (inDomain ? compactNearFade01(r, c.compact01) : 1.f);
      const int sector = int(std::floor(
          std::fmod(a - d.bearing + lp::kTau, lp::kTau) /
          (lp::kPi * .5f)));
      const Color col = (i % 5 == 4)
          ? c.materialMat(d.accent, .85f) : c.C(sector % 3);
      if (motion == Motion::Streak) {
        const float len = (.8f + h3 * .9f) * fxS;
        if (d.atmosphere == AtmosphereKind::Infall)
          c.line(x, y, z, x * .72f, y + len * .4f, z * .72f, .045f * fxS,
                 col, tw * fadeMul * .8f);
        else if (d.atmosphere == AtmosphereKind::NeonStreaks)
          c.line(x, y, z, x - std::sin(a) * len, y,
                 z + std::cos(a) * len, .05f * fxS, col, tw * fadeMul * .85f);
        else
          c.line(x, y, z, x + .14f * fxS, y + len, z, .04f * fxS,
                 col, tw * fadeMul * .7f);
      } else if (flake) {
        c.box(x, y, z, (.16f + .12f * h3) * fxS, .035f * fxS,
              (.12f + .1f * h2) * fxS, col,
              tw * fadeMul * .9f, c.t * 1.7f + h1 * 9.f, c.t + h2 * 7.f, 0,
              true);
      } else if (i % 11 == 1) {
        c.layeredMote(x, y, z, .11f * fxS, col, tw * fadeMul * .85f);
      } else {
        const float sz = d.atmosphere == AtmosphereKind::FogMotes
            ? .20f + .16f * h3 : .06f + .08f * h3;
        c.mote(x, y, z, sz * fxS * (1.f + .3f * c.beat), col,
               tw * fadeMul * .8f);
      }
    }
    c.unitAlpha = 1.f;
    c.root = c.heroRoot;
  }
}

}  // namespace detail

// Render one special scene through the emit callback. Respecting the
// budget is guaranteed by the Builder hard cap; report.dropped tells the
// parent how much particle detail was shed (diagnostics).
inline SceneReport renderScene(const SceneParams& p, const lp::EmitFn& emit) {
  const int index = std::clamp(p.index, 0, kCount - 1);
  const SceneInfo& info = sceneInfo(index);
  const bool incursion = isIncursion(index);
  EnvSettings set = clampSettings(p.settings);
  GlobalSettings global = clampGlobal(p.global);
  // Beta8 Incursion sky event: always Ultra regardless of p.tier,
  // preview included. Only the local copies are locked/floored;
  // stored settings (p.settings / p.global) are never mutated.
  const int tier = incursion ? kIncursionTier : std::clamp(p.tier, 0, 3);
  if (incursion) {
    // Stored size/distance do not shrink or pull in the planets;
    // festivity/density floors keep it from rendering thin.
    // Intensity, speed, beat and colour stay respected.
    set.size = 100;
    set.distance = 100;
    set.particleDensity =
        std::max(set.particleDensity, kIncursionDensityFloor);
    global.festivity =
        std::max(global.festivity, kIncursionFestivityFloor);
  }
  // Beta6: untouched radius/hero resolve to the per-quality default
  // for this scene tier; explicit user values always win. Everything
  // downstream (anchor, domain, gate, stones) sees effective percents.
  // Incursion ignores stored global distance entirely and reports
  // the locked percents; radius/hero blocks are overridden below.
  const int effDomainPct = incursion
      ? kIncursionLockedPct
      : effectiveDomainRadiusPct(global, tier);
  const int effHeroPct = incursion
      ? kIncursionLockedPct
      : effectiveHeroDistancePct(global, tier);
  global.domainRadius = effDomainPct;
  global.heroDistance = effHeroPct;
  // Budget: scene keeps 88% of the ambient cap per quality (other
  // environments are force-suppressed); split hero/domain/particle
  // 40/40/20 below. Crossfade callers halve via budgetOverride, which
  // splits the shared domain cost across both scenes. Incursion
  // takes the full 3600 Ultra cap (not the 88% 3168) when no
  // override is given; an override is respected, capped at 3600.
  const int budget = p.budgetOverride >= 0
                         ? std::min(p.budgetOverride,
                                    incursion ? kIncursionBudget
                                              : lp::quadCap(tier))
                         : incursion ? kIncursionBudget
                                     : lp::sceneQuadBudget(tier);

  // Exact optimisation: fade 0 emits only zero-alpha quads, which
  // every consumer drops. Skip the whole scene build (anchor state
  // freezes, exactly as the caller's fade<=.004 skip already did).
  if (std::clamp(p.fade, 0.f, 1.f) <= 0.f) {
    SceneReport report;
    report.budget = budget;
    report.motif = info.motif;
    report.anchorPos = p.anchor;
    report.domainCenter = p.anchor;
    report.qualityTier = tier;
    report.incursion = incursion;
    report.skyEvent = incursion;
    report.effectiveDomainRadiusPct = effDomainPct;
    report.effectiveHeroDistancePct = effHeroPct;
    report.phase = phase2For(p.progress, std::clamp(p.energy, 0.f, 1.f),
                             p.playing || p.preview);
    return report;
  }
  detail::Ctx c;
  c.b = Builder(p.eye, budget);
  c.b.flipWinding = true;  // right=cross(forward,up): determinant -1 basis
  c.pal = paletteFor(index, set.color, p.variant);
  // Cover colour is excluded for Incursion: its two-universe
  // signature palette is never tinted by cover art.
  if (!incursion && global.coverColor && p.hasCover) {
    // Cover-art palette accent: signature stays dominant, cover tints it.
    c.pal[2] = lp::blendColor(c.pal[2], p.coverAccent, .45f);
    c.pal[0] = lp::blendColor(c.pal[0], p.coverAccent, .16f);
  }
  c.set = set;
  c.global = global;
  c.tier = tier;
  c.seg = lp::segmentsFor(tier, 10, 16, 24, 36);
  c.segD = lp::segmentsFor(tier, 10, 16, 26, 38);
  c.segS = lp::segmentsFor(tier, 8, 12, 16, 24);
  c.rings = lp::segmentsFor(tier, 4, 6, 8, 10);
  c.seed = 0x9E3779B9U ^ uint32_t(index * 7919 + 17);
  c.reserve = budget * (tier == 0 ? 12 : 22) / 100;
  c.t = p.time * float(set.speed) / 100.f * float(global.animSpeed) / 100.f;
  c.bass = std::clamp(p.bass, 0.f, 1.f);
  c.mid = std::clamp(p.mid, 0.f, 1.f);
  c.treble = std::clamp(p.treble, 0.f, 1.f);
  // Beat anticipation: pre-pulse swelling into the predicted next beat.
  c.prePulse = p.beatPhase >= 0.f
                   ? std::clamp((p.beatPhase - .78f) / .22f, 0.f, 1.f)
                   : 0.f;
  c.prePulse *= c.prePulse;
  c.beatPhase = p.beatPhase;
  c.secondary = .5f + .5f * std::sin(c.t * .55f + float(index));
  c.beat = std::clamp(p.beat, 0.f, 1.f) * float(set.beat) / 100.f;
  c.beat = std::clamp(c.beat + .35f * c.prePulse * float(set.beat) / 100.f,
                      0.f, 1.5f);
  c.energy = std::clamp(p.energy, 0.f, 1.f);

  // Anchor: caller-owned state locks the domain on the player and the
  // hero ahead of it (world/follow/orbit); stateless callers place the
  // domain on p.anchor with the hero at the same offset.
  AnchorState::Output anchorOut;
  bool anchored = false;
  if (p.anchorState) {
    AnchorState::Input in;
    in.index = index;
    in.player = p.anchor;
    in.camera = p.hasCamera ? p.camera : p.eye;
    in.hasCamera = true;
    in.forward = p.forward;
    in.dt = p.dt;
    in.playing = p.playing;
    in.preview = p.preview;
    in.previewVerse = p.previewVerse;
    in.previewProgress = p.previewProgress;
    in.worldReset = p.worldReset;
    in.variant = p.variant;
    in.lyricDistance = p.lyricDistance;
    in.envDistancePct = set.distance;
    in.progress = p.progress;
    in.energy = c.energy;
    in.global = global;
    anchorOut = p.anchorState->update(in);
    anchored = true;
    c.intro = anchorOut.intro;
    c.introAge = p.anchorState->introAge;
    c.chorus = anchorOut.chorus;
    c.phase2 = anchorOut.phase;
    // Beta4: ordinary scenes use the smoothed phase (chorus swells
    // over ~0.9s instead of stepping); Incursion keeps the exact
    // discrete scale and never reads phaseSmooth/chorus01.
    c.phase = incursion
        ? std::clamp(phase2Scale(anchorOut.phase), .4f, 1.4f)
        : std::clamp(anchorOut.phaseSmooth, .4f, 1.4f);
    c.chorus01 = incursion ? 0.f : anchorOut.chorus01;
    c.compact01 = incursion
        ? (p.variant != Variant::Normal ? 1.f : 0.f)
        : anchorOut.compact01;
  } else {
    // Beta10 stateless preview representative (ordinary): verse
    // preview reads progress .25 / energy .3, chorus .5 / floored.
    const float effP = p.preview && !incursion &&
            p.previewProgress >= 0.f
        ? std::clamp(p.previewProgress, 0.f, 1.f)
        : p.preview && !incursion
        ? (p.previewVerse ? .25f : .5f) : p.progress;
    const float effE = p.preview && !incursion &&
            p.previewProgress >= 0.f
        ? previewEnergyForProgress(effP)
        : p.preview && !incursion
        ? (p.previewVerse ? .3f : std::max(c.energy, .55f))
        : c.energy;
    c.phase2 = phase2For(effP, effE, p.playing || p.preview);
    c.compact01 = p.variant != Variant::Normal ? 1.f : 0.f;
    // Stateless: honour the caller's phaseScale, but let a chorus
    // estimate grow the domain even when phaseScale is left at 1.
    // Incursion phases must stay distinct (radius/scale/fill), so it
    // uses the Phase2 scale directly, like the anchored path.
    // Preview representative phase is exact (verse preview must
    // not inherit a chorus phaseScale from the caller, or reverse).
    c.phase = incursion || p.preview
        ? phase2Scale(c.phase2)
        : std::clamp(std::max(p.phaseScale, phase2Scale(c.phase2)),
                     .4f, 1.4f);
    // Stateless ordinary: init-at-target, chorus01 from that phase.
    c.chorus01 = incursion ? 0.f : chorus01ForPhaseSmooth(c.phase);
    c.intro = 1.f;
    c.introAge = 99.f;
  }

  if (!incursion) {
    // Beta10 compact palette blend: variant tint arrives with the
    // compact blend instead of stepping on the variant flip.
    // Stateless compact01 is 0/1 (exact legacy palette); cover
    // accent re-applied after the blend, as before.
    const auto palNormal = paletteFor(index, set.color, Variant::Normal);
    auto palVariant = paletteFor(index, set.color, p.variant);
    // Beta11: cave <-> underwater palette follows the dressing
    // kind crossfade instead of stepping on the raw variant flip
    // (anchored ordinary only; stateless/Incursion exact legacy).
    if (anchored && anchorOut.variantPrevKind != Variant::Normal &&
        anchorOut.variantKindBlend < 1.f) {
      const auto palPrev =
          paletteFor(index, set.color, anchorOut.variantPrevKind);
      const auto palKind =
          paletteFor(index, set.color, anchorOut.variantKind);
      for (size_t i = 0; i < palVariant.size(); ++i)
        palVariant[i] = lp::blendColor(palPrev[i], palKind[i],
                                       anchorOut.variantKindBlend);
    }
    for (size_t i = 0; i < c.pal.size(); ++i)
      c.pal[i] = lp::blendColor(palNormal[i], palVariant[i],
                                c.compact01);
    if (global.coverColor && p.hasCover) {
      c.pal[2] = lp::blendColor(c.pal[2], p.coverAccent, .45f);
      c.pal[0] = lp::blendColor(c.pal[0], p.coverAccent, .16f);
    }
  }
  if (incursion && p.preview) {
    // Beta9 preview = the impact moment (progress .5, chorus).
    c.phase2 = Phase2::Chorus;
    c.phase = phase2Scale(Phase2::Chorus);
  }
  const float fade = std::clamp(p.fade, 0.f, 1.f);
  // Beta10 single crossfade curve + alpha-first density (ordinary
  // only; Incursion alpha/density use the raw fade, exactly legacy).
  const float fadeEff = incursion ? fade : crossfadeCurve01(fade);
  const float density01 = incursion ? 1.f : crossfadeDensity01(fade);
  const float intensity = float(set.intensity) / 100.f;
  // Alpha cap: scene never exceeds 0.82 * intensity (lyric protection).
  const float alphaCap = std::min(1.f, .82f * intensity);
  const float introAlpha = .25f + .75f * c.intro;
  // Quiet verse: ordinary alpha 0.86x in verse, opening to 1x chorus.
  const float verseA = incursion ? 1.f : verseAlpha01(c.chorus01);
  c.alpha = fadeEff * alphaCap * introAlpha * verseA *
            (anchored ? anchorOut.dip : 1.f);
  const float luxury = std::clamp(float(global.glowLuxury) / 100.f, 0.f, 1.5f);
  c.luxury = luxury;
  c.glow = fadeEff * std::min(1.f, alphaCap * (0.8f + 0.45f * c.beat +
                                             0.35f * c.chorus)) *
           luxury * introAlpha * verseA;
  // Ordinary worlds: glow never exceeds the lyric-protection alpha
  // cap (luxury/beat could push it to 1.0). Incursion untouched.
  if (!incursion) c.glow = std::min(c.glow, fadeEff * alphaCap);

  const Vec up{0, 1, 0};
  Vec fwd = anchored ? anchorOut.fwd
                     : lp::normalized(Vec{p.forward.x, 0, p.forward.z},
                                      {0, 0, 1});
  const Vec right = lp::normalized(lp::cross(fwd, up), {1, 0, 0});
  // Beta5: stateless callers calibrate instantly from this frame's
  // camera (anchored callers use the stored/smoothed offset).
  const float eyeOffset = anchored
      ? anchorOut.eyeOffset
      : EyeOffsetCalibrator::instantOffset(
            p.anchor, p.hasCamera ? p.camera : p.eye);
  const Vec domainCenter = anchored
      ? anchorOut.domainCenter
      : Vec{p.anchor.x, p.anchor.y - eyeOffset, p.anchor.z};
  // 1.9.10: no near hero position; the monument is placed from
  // the world frame below (anchor supplies centre + bearing).

  const bool compact = p.variant != Variant::Normal;
  // Particle-count factor blends with compact01 (Incursion/stateless
  // compact01 is 0/1, exact legacy 0.55/1).
  c.compact = 1.f - .45f * c.compact01;

  if (incursion) {
    // Beta9 sky event: bypass hero/domain/composition/fx entirely.
    // The bearing-locked anchor supplies direction (fwd) and the
    // player centre with vertical follow (domainCenter); the domain
    // on/off toggle and suppressDomain are ignored -- the sky event
    // always shows. Preview forces progress .5 (impact moment).
    c.domainOn = true;
    c.domainR = kIncursionSkyRadius *
                (compact ? kIncursionCompactScale : 1.f);
    c.heroLocal = heroOffset(index, p.variant, p.lyricDistance,
                             set.distance,
                             global.heroDistance);  // diag only
    c.domainRoot.pos = domainCenter;
    c.domainRoot.right = right;
    c.domainRoot.up = up;
    c.domainRoot.forward = fwd;
    c.domainRoot.scale = {1, 1, 1};
    c.root = c.domainRoot;
    c.deferFx = false;
    const float effProgress = p.preview ? .5f : p.progress;
    const detail::SkyEventResult sky = detail::buildIncursionSkyEvent(
        c, effProgress, compact, budget,
        p.preview ? 0.f : p.durationSec);
    c.heroRoot.pos = sky.collisionWorld;
    c.heroRoot.right = right;
    c.heroRoot.up = up;
    c.heroRoot.forward = fwd;
    c.heroRoot.scale = {sky.planetRadius, sky.planetRadius,
                        sky.planetRadius};
    SceneReport report;
    report.budget = budget;
    report.dropped = c.b.dropped;
    report.motif = info.motif;
    report.anchorPos = sky.collisionWorld;
    report.playerDistance = lp::length(
        sky.collisionWorld -
        Vec{p.anchor.x, p.anchor.y - eyeOffset, p.anchor.z});
    report.eyeOffset = eyeOffset;
    report.eyeCalibrated = anchored ? anchorOut.eyeCalibrated
        : EyeOffsetCalibrator::firstPersonish(
              p.anchor, p.hasCamera ? p.camera : p.eye);
    report.heroBaseY = sky.lowestLimbY;
    report.innerFloorQuads = 0;
    report.steppingStoneQuads = 0;
    report.qualityTier = tier;
    report.heroScale = sky.planetRadius;
    report.incursion = true;
    report.skyEvent = true;
    report.planetRadius = sky.planetRadius;
    report.planetSeparation = sky.planetSeparation;
    report.impact = sky.impact;
    report.planetQuads = sky.planetQuads;
    report.skyQuads = sky.skyQuads;
    report.impactQuads = sky.impactQuads;
    report.surroundingsQuads = sky.surroundingsQuads;
    report.angularDiameter = sky.angularDiameter;
    report.approach = sky.approach;
    report.ending = sky.ending;
    report.flash = sky.flash;
    report.fracture = sky.fracture;
    report.endingDistance = sky.endingDistance;
    report.incursionLineQuads = sky.lineQuads;
    report.planetCentreA = sky.centreA;
    report.planetCentreB = sky.centreB;
    report.effectiveDomainRadiusPct = effDomainPct;
    report.effectiveHeroDistancePct = effHeroPct;
    report.sceneAlpha = c.alpha;
    report.intro = c.intro;
    report.chorus = c.chorus;
    report.phase = c.phase2;
    report.domainCenter = domainCenter;
    report.domainRadius = sky.skyRadius;
    report.heroQuads = sky.planetQuads;
    report.domainQuads = sky.skyQuads + sky.surroundingsQuads;
    report.particleQuads = sky.impactQuads;
    report.emitted = c.b.flush(emit);
    return report;
  }
  // Domain radius: grows through the intro, full at chorus, shrinks in
  // the outro (phase factor); compact variants cap at ~6-7 blocks.
  const bool domainOn = global.domain && !p.suppressDomain;
  const float phaseFactor =
      std::clamp(.58f + .42f * (c.phase - .65f) / .51f, .58f, 1.02f);
  const float introGrow = .62f + .38f * c.intro;
  // Beta4: domain widens per quality tier (Low compact 11, Medium 16,
  // High 21, Ultra 27 blocks at chorus/intro-complete, before the
  // domainRadius setting). Compact cave/underwater stays chamber-fit.
  float domainR = lp::domainRadiusForTier(tier) *
                  domainScaleForPct(global.domainRadius) * phaseFactor *
                  introGrow;
  // (Incursion returned above as a sky event; no domain radius.)
  // Beta10 compact blend: domain radius interpolates normal ->
  // chamber-fit with compact01 (stateless 0/1 = exact legacy).
  {
    const float normalR = std::min(domainR, kDomainRadiusCap);
    const float compactR = std::clamp(domainR, 5.6f, 6.8f);
    domainR = normalR + (compactR - normalR) * c.compact01;
  }
  c.domainOn = domainOn;
  c.domainR = domainOn ? domainR : 0.f;
  // Beta22 world envelope (ordinary scenes only; Incursion returned
  // above). Beta10: anchored progress/worldU are seek-smoothed
  // (tau 0.6s, new song/preview immediate); preview representative
  // is chorus .5 or verse .25. Stateless is exact legacy.
  if (anchored) {
    c.progress01 = anchorOut.progressSmooth;
    c.worldU = anchorOut.worldU;
  } else {
    c.progress01 = p.preview
        ? (p.previewVerse ? .25f : .5f)
        : std::clamp(p.progress, 0.f, 1.f);
    c.worldU = worldUForProgress(c.progress01);
  }
  c.worldCompact = c.compact01 > .5f;
  // World frame first: the monument placement below is derived
  // from the mega distance/bearing, so motif and mega compose as
  // one surrounding world instead of hero-in-front-of-backdrop.
  const detail::Ctx::WorldFrame frame = c.worldFrame(index);
  if (anchored) {
    c.ripples = anchorOut.ripples.data();
    c.rippleCount = anchorOut.rippleCount;
  }

  // Monument scale: breathing + bass + chorus swell + intro, at
  // world scale. The authored motif is a far elevated monument on
  // the mega bearing, integrated into the mega silhouette -- not
  // a stage hero at the lyric plane, and never grounded on a
  // floor (there is no floor/plinth/stepping path any more).
  const float breathe = 1.f + .018f * std::sin(c.t * .9f) +
                        .012f * std::sin(c.t * .37f + 1.3f) + .03f * c.bass +
                        .020f * c.chorus * std::sin(c.t * 1.8f);
  const float pulse = (1.f + 0.05f * c.beat) * breathe *
                      (.82f + .18f * c.intro);
  const bool surround = info.placement == Placement::Surround;
  // Journey motifs are authored deep (road/highway/carpet run
  // toward the viewer): smaller + farther so they never reach
  // the lyric plane when scaled to monument size.
  const bool journey = motifGroup(index) == MotifGroup::Journey;
  const float monumentMulNormal =
      (surround ? 1.55f : journey ? 1.55f : 2.70f) * frame.f;
  const float monumentMulCompact = surround ? .30f : .40f;
  const float monumentMul = monumentMulNormal +
      (monumentMulCompact - monumentMulNormal) * c.compact01;
  float scale = info.scale * float(set.size) / 100.f * monumentMul *
                pulse * (0.82f + 0.18f * c.phase);
  const float distF = std::clamp(
      std::pow(float(global.heroDistance) / 250.f, .35f) *
          std::pow(float(set.distance) / 100.f, .30f),
      .50f + .30f * c.compact01, 1.15f - .10f * c.compact01);
  const float monumentDistFNormal =
      surround ? .62f : journey ? .80f : .68f;
  const float monumentDist = frame.dist *
      (monumentDistFNormal +
       (.72f - monumentDistFNormal) * c.compact01) * distF;
  const float bearing = worldDescriptor(index).bearing;
  const Vec monumentDir = right * std::sin(bearing) +
                          fwd * std::cos(bearing);
  // Elevation guarantees the authored base floats above the feet
  // plane at every tier/size (deep-base motifs at Low included).
  const float elevationNormal = frame.megaS * .46f +
      (motifGroup(index) == MotifGroup::Sky
           ? frame.megaS * .14f : 0.f) +
      frame.megaS * .05f * c.chorus;
  const float elevation = std::max(
      elevationNormal + (1.5f - elevationNormal) * c.compact01,
      -info.baseY * scale +
          (1.5f * frame.f +
           (.6f - 1.5f * frame.f) * c.compact01));
  c.heroLocal = {std::sin(bearing) * monumentDist, elevation,
                 std::cos(bearing) * monumentDist};
  c.monumentUnit = 1.15f * frame.f +
      (.55f - 1.15f * frame.f) * c.compact01;
  c.heroRoot.pos = domainCenter + monumentDir * monumentDist +
                   up * (elevation + std::sin(c.t * .7f) * .07f *
                                         frame.f);
  c.heroRoot.right = right;
  c.heroRoot.up = up;
  c.heroRoot.forward = fwd;
  c.heroRoot.scale = {scale, scale, scale};
  c.domainRoot.pos = domainCenter;
  c.domainRoot.right = right;
  c.domainRoot.up = up;
  c.domainRoot.forward = fwd;
  c.domainRoot.scale = {1, 1, 1};

  // Budget phases (1.9.10): the surrounding world is the scene.
  // Monument ~15% (Low 18%), world takes everything except the
  // particle share (~69% of budget, >=62% of emitted at chorus),
  // particles keep their Beta22 share. Beta10: world off (domain
  // toggle / suppressDomain) caps the monument at 38% of budget
  // (was hero+domain ~84%): still far/elevated, still no floor,
  // worldQuads/domainQuads stay 0, and the unspent share stays
  // headroom instead of bloating the monument. Fill targets scale
  // with festivity/phase/intro and with alpha-first crossfade
  // density (exactly 1 at fade 1).
  const lp::BudgetSplit split = lp::budgetSplit(budget);
  const int heroCap = domainOn
      ? budget * (tier == 0 ? 18 : 15) / 100
      : budget * 38 / 100;
  const float festF = .50f + .50f * std::min(1.f, c.festivity());
  const float phaseF = .80f + .20f * std::clamp(c.phase / 1.16f, 0.f, 1.f);
  const float introF = .72f + .28f * c.intro;
  const float fillF = .92f * festF * phaseF * introF;
  // Per-unit fade reveal: smoothed fill fraction vs current target
  // (anchored only; stateless reveal is 1, exact legacy alpha).
  c.fillReveal01 = anchored
      ? std::clamp(anchorOut.fillSmooth01 /
                       std::max(.01f, std::min(.96f, fillF + .04f)),
                   0.f, 1.f)
      : 1.f;
  c.heroTarget = int(float(heroCap) * std::min(.88f, fillF) *
                     density01);
  c.deferFx = true;
  c.root = c.heroRoot;
  c.b.budget = heroCap;
  {
    // Authored-large monuments tessellate at descriptor
    // heroSegScale so they fit the smaller monument share
    // untruncated; world tessellation is restored afterwards.
    // Monument alpha sits a step under the scene cap: it is part
    // of the world silhouette, never a bright stage object
    // competing with lyrics/HUD.
    const float hs = std::min(worldDescriptor(index).heroSegScale,
                              tier == 0 ? .80f : .62f);
    const int seg0 = c.seg, segS0 = c.segS, rings0 = c.rings;
    if (hs < 1.f) {
      c.seg = std::max(8, int(float(c.seg) * hs));
      c.segS = std::max(6, int(float(c.segS) * hs));
      c.rings = std::max(3, int(float(c.rings) * hs));
    }
    const float alpha0 = c.alpha, glow0 = c.glow;
    c.alpha *= .84f;
    c.glow *= .88f;
    detail::buildScene(c, index);
    detail::buildLuxury(c, index);
    if (!domainOn && c.compact01 > .004f) {
      // Compact dressing fades with the blend + kind crossfade.
      if (anchored && anchorOut.variantKindBlend < 1.f &&
          anchorOut.variantPrevKind != Variant::Normal)
        detail::buildVariant(
            c, anchorOut.variantPrevKind,
            c.compact01 * (1.f - anchorOut.variantKindBlend));
      detail::buildVariant(
          c, anchored ? anchorOut.variantKind : p.variant,
          c.compact01 *
              (anchored ? anchorOut.variantKindBlend : 1.f));
    }
    detail::buildHeroDetail(c, index);
    c.alpha = alpha0;
    c.glow = glow0;
    c.seg = seg0; c.segS = segS0; c.rings = rings0;
  }
  const int heroQuads = int(c.b.quads.size());

  c.root = c.domainRoot;
  if (domainOn) {
    // The whole surrounding world, and nothing else: sky/horizon,
    // mega structure, model detail, ground wash, atmosphere. No
    // buildDomain -- no inner floor, stepping stones, plinth,
    // gate, composition clusters or perimeter ring exist in the
    // ordinary path any more (their counters stay exactly 0).
    const int worldCap = std::max(
        0, budget - heroCap - split.particle);
    const float compactWorldFTarget =
        tier == 0 ? .98f : tier == 1 ? .88f : tier == 2 ? .90f
                                                          : .97f;
    const float compactWorldF = 1.f +
        (compactWorldFTarget - 1.f) * c.compact01;
    const int worldTarget = std::max(
        0, int(float(worldCap) *
               std::min(.96f, fillF + .04f) * compactWorldF *
               density01));
    c.domainTarget = heroQuads + worldTarget;
    c.b.budget = c.domainTarget;
    c.luxuryWorldTransform(index, worldTarget);
    if (c.compact01 > .004f) {
      // Cave/water dressing inside the compact world envelope,
      // lifted to chamber height (authored around y=-2.2), faded
      // by the compact blend + kind crossfade.
      c.root = c.domainRoot;
      c.root.pos.y += 2.0f * c.compact01;
      if (anchored && anchorOut.variantKindBlend < 1.f &&
          anchorOut.variantPrevKind != Variant::Normal)
        detail::buildVariant(
            c, anchorOut.variantPrevKind,
            c.compact01 * (1.f - anchorOut.variantKindBlend));
      detail::buildVariant(
          c, anchored ? anchorOut.variantKind : p.variant,
          c.compact01 *
              (anchored ? anchorOut.variantKindBlend : 1.f));
      c.root = c.domainRoot;
    }
  }
  const int domainQuads = int(c.b.quads.size()) - heroQuads;

  c.reserve = 0;
  const float densityF =
      std::clamp(float(set.particleDensity) / 100.f, 0.f, 1.15f);
  c.particleTarget = heroQuads + domainQuads +
      int(float(split.particle) *
          std::min(tier == 0 ? .65f : .80f,
                   .92f * densityF * phaseF * introF + .03f) *
          density01);
  c.b.budget = c.particleTarget;
  detail::buildFx(c, index);
  const int particleQuads = int(c.b.quads.size()) - heroQuads - domainQuads;

  SceneReport report;
  report.budget = budget;
  report.dropped = c.b.dropped;
  report.motif = info.motif;
  report.anchorPos = c.heroRoot.pos;
  report.playerDistance = lp::length(
      c.heroRoot.pos - Vec{p.anchor.x, p.anchor.y - eyeOffset, p.anchor.z});
  report.eyeOffset = eyeOffset;
  report.eyeCalibrated = anchored ? anchorOut.eyeCalibrated
      : EyeOffsetCalibrator::firstPersonish(
            p.anchor, p.hasCamera ? p.camera : p.eye);
  report.heroBaseY = c.heroRoot.pos.y + info.baseY * c.heroRoot.scale.y;
  report.innerFloorQuads = c.innerFloorQuads;
  report.steppingStoneQuads = c.steppingStoneQuads;
  report.qualityTier = tier;  // Incursion: always 3, any p.tier
  report.heroScale = c.heroRoot.scale.y;
  report.incursion = incursion;
  report.effectiveDomainRadiusPct = effDomainPct;
  report.effectiveHeroDistancePct = effHeroPct;
  report.compositionClusters = c.compClusters;
  report.compositionQuads = c.compQuads;
  report.compositionQuadrants = c.compQuadrants;
  if (c.compClusters > 0) {
    report.compositionSpread = c.compRadiusSum / float(c.compClusters);
    report.compositionBackShare =
        float(c.compQuadrants[2] + c.compQuadrants[3]) /
        float(c.compClusters);
  }
  if (c.compFront > 0 && c.compBack > 0)
    report.compositionFocus =
        (c.compFrontScale / float(c.compFront)) /
        (c.compBackScale / float(c.compBack));
  report.sceneAlpha = c.alpha;
  report.intro = c.intro;
  report.chorus = c.chorus;
  report.phase = c.phase2;
  report.compact01 = c.compact01;
  report.previewVerse = p.preview && p.previewVerse;
  report.chorus01 = c.chorus01;
  report.signatureQuads = c.signatureQuads;
  report.signatureKind = c.signatureKind;
  report.worldQuads = c.worldQuads;
  report.skyQuads = c.skyTransformQuads;
  report.megaQuads = c.megaQuads;
  report.groundQuads = c.groundQuads;
  report.atmosphereQuads = c.atmosphereQuads;
  report.detailQuads = c.detailQuads;
  report.movingQuads = c.movingQuads;
  report.monumentQuads = heroQuads;
  report.worldRadius = domainOn ? c.worldRadius : 0.f;
  report.monumentDistance = monumentDist;
  report.worldU = domainOn ? c.worldU : 0.f;
  report.megaAngularDeg = domainOn ? c.megaAngularDeg : 0.f;
  report.domainCenter = domainCenter;
  // domainRadius now reports the surrounding-world sky radius
  // (there is no floor disc); 0 when the world is toggled off.
  report.domainRadius = domainOn ? c.worldRadius : 0.f;
  report.heroQuads = heroQuads;
  report.domainQuads = domainQuads;
  report.particleQuads = particleQuads;
  report.emitted = c.b.flush(emit);
  return report;
}

}  // namespace lyra_special
