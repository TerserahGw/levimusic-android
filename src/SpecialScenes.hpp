#pragma once
// Aurelis Lyra 1.9.9 Beta1: the 30 Special Environment scenes.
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
  MagicCarpet, MarigoldBridge, CasitaRooms, GoldenStage
};
enum class Placement { Stage, Surround, Overhead };
enum class Variant { Normal, Cave, Underwater };

struct SceneInfo {
  Motif motif;
  std::array<Color, 4> palette;  // primary, secondary, accent, deep
  Placement placement;
  float distance;  // base anchor distance ahead (Stage/Overhead)
  float height;    // base anchor height above player feet
  float scale;     // base scene scale
};

// Palettes are signature looks (color setting 0); every primary differs.
inline constexpr std::array<SceneInfo, kCount> kScenes{{
    {Motif::MoonlightPiano, {{{.62f,.72f,1.f},{.92f,.95f,1.f},{.35f,.45f,.85f},{.10f,.12f,.28f}}}, Placement::Stage, 16, 3.2f, 1.0f},
    {Motif::SakuraPiano, {{{1.f,.62f,.78f},{1.f,.88f,.92f},{.55f,.85f,.55f},{.30f,.16f,.22f}}}, Placement::Stage, 15, 3.0f, 1.0f},
    {Motif::WeddingAisle, {{{1.f,.90f,.72f},{1.f,.98f,.94f},{.95f,.55f,.60f},{.42f,.30f,.22f}}}, Placement::Stage, 17, 2.6f, 1.05f},
    {Motif::EventHorizon, {{{1.f,.58f,.18f},{1.f,.85f,.45f},{.65f,.35f,1.f},{.02f,.02f,.05f}}}, Placement::Overhead, 20, 8.0f, 1.25f},
    {Motif::StormDeck, {{{.25f,.55f,.75f},{.85f,.92f,.95f},{.55f,.38f,.22f},{.08f,.14f,.22f}}}, Placement::Stage, 18, 2.4f, 1.15f},
    {Motif::RisingTide, {{{.20f,.75f,.80f},{.65f,.95f,.95f},{.15f,.45f,.85f},{.04f,.18f,.30f}}}, Placement::Stage, 17, 2.2f, 1.1f},
    {Motif::LunarOrbit, {{{.85f,.88f,.95f},{1.f,.80f,.45f},{.45f,.60f,1.f},{.08f,.10f,.24f}}}, Placement::Overhead, 18, 7.0f, 1.1f},
    {Motif::PlanetDrift, {{{.95f,.55f,.35f},{.55f,.75f,1.f},{.90f,.85f,.65f},{.10f,.08f,.20f}}}, Placement::Overhead, 19, 7.5f, 1.15f},
    {Motif::OperaStage, {{{.72f,.12f,.22f},{.95f,.75f,.35f},{.98f,.92f,.85f},{.20f,.05f,.10f}}}, Placement::Stage, 17, 3.4f, 1.1f},
    {Motif::SketchWorld, {{{.96f,.96f,.94f},{.25f,.25f,.30f},{.85f,.30f,.35f},{.55f,.58f,.62f}}}, Placement::Stage, 15, 3.0f, 1.0f},
    {Motif::NeonHighway, {{{1.f,.20f,.65f},{.15f,.85f,1.f},{.55f,.25f,1.f},{.05f,.04f,.16f}}}, Placement::Stage, 16, 2.2f, 1.1f},
    {Motif::DiscoOrbit, {{{.80f,.85f,1.f},{1.f,.45f,.85f},{.40f,.95f,.90f},{.16f,.10f,.30f}}}, Placement::Overhead, 15, 6.5f, 1.05f},
    {Motif::GoldenCarousel, {{{.98f,.72f,.25f},{.85f,.25f,.35f},{1.f,.92f,.70f},{.35f,.18f,.10f}}}, Placement::Stage, 16, 2.8f, 1.05f},
    {Motif::MidnightMirror, {{{.45f,.55f,.95f},{.85f,.90f,1.f},{.65f,.40f,.95f},{.06f,.07f,.18f}}}, Placement::Surround, 0, 0.6f, 1.0f},
    {Motif::BloomField, {{{.95f,.45f,.75f},{1.f,.80f,.35f},{.45f,.85f,.40f},{.16f,.32f,.14f}}}, Placement::Surround, 0, 0.4f, 1.05f},
    {Motif::StarlightDance, {{{.55f,.70f,1.f},{1.f,.85f,.55f},{.95f,.65f,.85f},{.10f,.12f,.30f}}}, Placement::Stage, 15, 1.8f, 1.0f},
    {Motif::RainyPiano, {{{.45f,.60f,.85f},{.80f,.88f,.98f},{.30f,.35f,.55f},{.12f,.15f,.26f}}}, Placement::Stage, 15, 2.8f, 1.0f},
    {Motif::FallenKingdom, {{{.75f,.68f,.55f},{.95f,.80f,.35f},{.55f,.20f,.25f},{.22f,.20f,.18f}}}, Placement::Stage, 19, 3.0f, 1.2f},
    {Motif::StarVault, {{{.70f,.60f,1.f},{1.f,.95f,.75f},{.35f,.65f,1.f},{.05f,.05f,.18f}}}, Placement::Surround, 0, 0.4f, 1.15f},
    {Motif::EmberHeart, {{{.95f,.30f,.18f},{1.f,.60f,.20f},{.65f,.12f,.20f},{.16f,.04f,.06f}}}, Placement::Stage, 15, 3.6f, 1.0f},
    {Motif::PainForge, {{{1.f,.45f,.10f},{.95f,.75f,.30f},{.45f,.45f,.52f},{.10f,.09f,.10f}}}, Placement::Stage, 15, 2.6f, 1.05f},
    {Motif::PaperSky, {{{.98f,.95f,.88f},{.65f,.82f,1.f},{1.f,.65f,.55f},{.35f,.45f,.65f}}}, Placement::Overhead, 16, 6.0f, 1.05f},
    {Motif::LostCity, {{{.35f,.80f,.85f},{.85f,.90f,.95f},{.25f,.35f,.55f},{.08f,.12f,.20f}}}, Placement::Stage, 18, 2.8f, 1.15f},
    {Motif::DesertRoad, {{{.98f,.62f,.30f},{.95f,.82f,.55f},{.35f,.65f,.40f},{.40f,.22f,.14f}}}, Placement::Stage, 17, 2.2f, 1.1f},
    {Motif::IcePalace, {{{.65f,.90f,1.f},{.92f,.98f,1.f},{.45f,.70f,1.f},{.14f,.28f,.48f}}}, Placement::Stage, 17, 3.0f, 1.15f},
    {Motif::CoralStage, {{{1.f,.50f,.45f},{.30f,.90f,.80f},{1.f,.80f,.35f},{.05f,.25f,.35f}}}, Placement::Surround, 0, 1.6f, 1.05f},
    {Motif::MagicCarpet, {{{.55f,.30f,.85f},{.95f,.75f,.30f},{.85f,.25f,.40f},{.16f,.10f,.34f}}}, Placement::Stage, 16, 3.4f, 1.1f},
    {Motif::MarigoldBridge, {{{1.f,.55f,.08f},{1.f,.78f,.20f},{.85f,.25f,.45f},{.28f,.10f,.16f}}}, Placement::Stage, 17, 2.6f, 1.1f},
    {Motif::CasitaRooms, {{{.95f,.55f,.30f},{.30f,.80f,.65f},{.95f,.80f,.35f},{.35f,.20f,.14f}}}, Placement::Stage, 16, 3.0f, 1.1f},
    {Motif::GoldenStage, {{{1.f,.78f,.22f},{1.f,.95f,.65f},{.90f,.55f,.15f},{.32f,.20f,.06f}}}, Placement::Stage, 16, 3.2f, 1.1f},
}};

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
  return g;
}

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

enum class MotifGroup { Piano, Sky, Stage, Surround, Journey };
inline MotifGroup motifGroup(int index) {
  switch (std::clamp(index, 0, kCount - 1)) {
    case 0: case 1: case 16: return MotifGroup::Piano;
    case 3: case 6: case 7: case 11: case 18: case 21:
      return MotifGroup::Sky;
    case 13: case 14: case 25: return MotifGroup::Surround;
    case 10: case 23: case 26: return MotifGroup::Journey;
    default: return MotifGroup::Stage;
  }
}

// World-locked anchor state, owned by the caller (one per shown/leaving
// slot so special-to-special transitions crossfade between two anchors).
// The scene locks at scene start relative to the player (pos + yaw);
// the camera is then free -- nothing here reads per-frame camera forward
// except the initial lock and follow/orbit modes the user selected.
struct AnchorState {
  bool ready = false;
  int index = -1;
  Vec origin{};       // player position the lock is relative to
  Vec lockedFwd{0, 0, 1};
  Vec pos{};          // smoothed scene root (world)
  Vec fwd{0, 0, 1};   // smoothed scene forward (horizontal)
  Vec prevPlayer{};
  bool hasPrev = false;
  float introAge = 0;     // seconds since this scene became shown
  float chorusPulse = 0;  // 1 on chorus entry, decays
  float reanchor = 0;     // 1 during teleport/transition glide (alpha dip)
  float orbitAngle = 0;
  Phase2 phase = Phase2::Intro;

  void reset() { *this = AnchorState{}; }

  struct Input {
    int index = 0;
    Vec player{};
    Vec forward{0, 0, 1};  // player facing at lock / follow target
    float dt = 0;
    bool playing = true;
    bool preview = false;
    bool worldReset = false;  // world/player identity changed
    Variant variant = Variant::Normal;
    float lyricDistance = 2.8f;  // auto safe distance from lyric plane
    int envDistancePct = 100;
    float progress = 0, energy = 0;
    GlobalSettings global{};
  };
  struct Output {
    Vec pos{}, fwd{0, 0, 1};
    float intro = 1;        // reveal 0..1
    float chorus = 0;       // chorus-moment pulse 0..1
    float dip = 1;          // re-anchor alpha dip 0.55..1
    float playerDistance = 0;
    Phase2 phase = Phase2::Intro;
  };

  // Desired root for a lock relative to `base` facing `dir`.
  Vec desired(const Input& in, Vec base, Vec dir, float journeyAngle) const {
    const SceneInfo& info = sceneInfo(in.index);
    const bool compact = in.variant != Variant::Normal;
    const Vec up{0, 1, 0};
    const Vec right = lp::normalized(lp::cross(dir, up), {1, 0, 0});
    if (info.placement == Placement::Surround)
      return base + up * (compact ? std::min(info.height, 1.4f) : info.height);
    // Auto safe distance: never inside the lyric/instrument plane.
    float dist = std::max(info.distance * float(in.envDistancePct) / 100.f,
                          in.lyricDistance + 6.f);
    float height = info.height;
    float lateral = 1.6f;  // centre of screen stays clean
    switch (motifGroup(in.index)) {
      case MotifGroup::Piano: height = std::max(height, 1.7f); lateral = 1.2f; break;
      case MotifGroup::Sky: height += 2.0f; lateral = 2.2f; break;
      case MotifGroup::Journey: lateral = 0.f; break;
      default: height = std::max(height, 1.6f); break;  // stage at eye height
    }
    if (compact) {
      dist = std::min(dist, 6.5f);
      height = std::min(height, 1.4f);
      lateral *= 0.4f;
    }
    if (motifGroup(in.index) == MotifGroup::Journey && !compact) {
      // Journey scenes slowly circle their lock centre.
      const Vec dirJ = right * std::sin(journeyAngle) +
                       dir * std::cos(journeyAngle);
      return base + dirJ * (dist * 0.85f) + up * height;
    }
    return base + dir * dist + right * lateral + up * height;
  }

  Output update(const Input& in) {
    const GlobalSettings g = clampGlobal(in.global);
    const float dt = std::clamp(in.dt, 0.f, 0.2f);
    const Vec playerFwd = lp::normalized(
        Vec{in.forward.x, 0, in.forward.z}, {0, 0, 1});
    const bool paused = !in.playing && !in.preview;
    if (in.worldReset) reset();
    if (!ready || index != in.index) {
      const bool transition = ready && index != in.index;
      index = in.index;
      origin = in.player;
      lockedFwd = playerFwd;
      orbitAngle = std::atan2(playerFwd.x, playerFwd.z);
      introAge = 0;
      chorusPulse = 0;
      phase = Phase2::Intro;
      const Vec want = desired(in, origin, lockedFwd, 0.f);
      if (!transition) {  // scene start: lock immediately
        pos = want;
        fwd = lockedFwd;
        reanchor = 0;
      } else {  // special-to-special: glide from the old anchor
        reanchor = 1;
      }
      ready = true;
      prevPlayer = in.player;
      hasPrev = true;
    }
    if (paused) {  // pause/resume: anchor, intro and chorus all freeze
      prevPlayer = in.player;
      return output(in, g);
    }
    introAge += dt;
    // Teleport / respawn: big single-step jump glides, never snaps.
    if (hasPrev && lp::length(in.player - prevPlayer) > 24.f) {
      origin = in.player;
      lockedFwd = playerFwd;
      reanchor = 1;
    }
    prevPlayer = in.player;
    hasPrev = true;

    Vec target;
    Vec targetFwd = lockedFwd;
    float tau = 0.9f;
    const float anim = float(g.animSpeed) / 100.f;
    if (g.anchorMode == 1) {  // follow: lagged chase of player + facing
      const float k = 1.f - std::exp(-dt / 2.2f);
      lockedFwd = lp::normalized(lockedFwd + (playerFwd - lockedFwd) * k,
                                 lockedFwd);
      origin = in.player;
      target = desired(in, origin, lockedFwd, introAge * 0.05f * anim);
      targetFwd = lockedFwd;
      tau = 0.75f;
    } else if (g.anchorMode == 2) {  // orbit: circle the player
      orbitAngle += dt * 0.07f * anim;
      const Vec dir{std::sin(orbitAngle), 0, std::cos(orbitAngle)};
      origin = in.player;
      lockedFwd = dir;
      target = desired(in, origin, dir, 0.f);
      // desired() adds lateral offset; orbit keeps the ring clean instead.
      targetFwd = dir;
      tau = 0.55f;
    } else {  // world-locked: only glides once the player leaves the leash
      const Vec flat{in.player.x - origin.x, 0, in.player.z - origin.z};
      const float away = lp::length(flat);
      const float leash = float(g.followDistance);
      if (away > leash) {
        const Vec wantOrigin =
            in.player - flat * (leash / std::max(away, 0.001f));
        const float k = 1.f - std::exp(-dt / 1.1f);
        origin = origin + (wantOrigin - origin) * k;
        origin.y += (in.player.y - origin.y) * k;
      }
      target = desired(in, origin, lockedFwd, introAge * 0.045f * anim);
      targetFwd = lockedFwd;
      tau = reanchor > 0.01f ? 0.38f : 0.9f;
    }
    if (motifGroup(in.index) == MotifGroup::Journey && g.anchorMode != 2) {
      const Vec flat{target.x - origin.x, 0, target.z - origin.z};
      if (lp::length(flat) > 0.1f) targetFwd = lp::normalized(flat, fwd);
    }
    const float k = dt <= 0 ? 0.f : 1.f - std::exp(-dt / tau);
    pos = pos + (target - pos) * k;
    fwd = lp::normalized(fwd + (targetFwd - fwd) * std::min(1.f, k * 1.4f),
                         fwd);
    reanchor = std::max(0.f, reanchor - dt / 1.1f);
    // Phase + chorus moment (entry edge only, gated by the setting).
    const Phase2 next = phase2For(in.progress, in.energy,
                                  in.playing || in.preview);
    if (next == Phase2::Chorus && phase != Phase2::Chorus &&
        g.chorusMoment && introAge > 1.f)
      chorusPulse = 1.f;
    phase = next;
    chorusPulse *= std::exp(-dt / 1.35f);
    if (!g.chorusMoment) chorusPulse = 0;
    return output(in, g);
  }

  Output output(const Input& in, const GlobalSettings& g) const {
    Output o;
    o.pos = pos;
    o.fwd = fwd;
    o.phase = phase;
    o.chorus = chorusPulse;
    o.dip = 0.55f + 0.45f * (1.f - reanchor);
    o.playerDistance = lp::length(pos - in.player);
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
  Vec eye{};             // camera position (culling/sorting/billboards)
  Vec anchor{};          // player position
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
  bool worldReset = false;
  float progress = 0;       // song progress 0..1 (phase estimate)
  float bass = 0, mid = 0, treble = 0;  // band layers 0..1
  float beatPhase = -1;     // 0..1 toward next beat, -1 unknown
  float lyricDistance = 2.8f;
  Color coverAccent{1, 1, 1};
  bool hasCover = false;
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
};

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
  int reserve = 0;  // quads held back from particles for luxury detail
  Phase2 phase2 = Phase2::Verse;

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
    b.box(at(x, y, z, yaw, pitch, roll), {}, {sx, sy, sz}, c, alpha * a,
          emissive);
  }
  void sphere(float x, float y, float z, float r, Color c, float a = 1,
              bool emissive = false, const Color* alt = nullptr) {
    b.sphere(at(x, y, z), {}, r, seg, rings, c, alpha * a, emissive, alt);
  }
  void sphereS(float x, float y, float z, float r, Color c, float a = 1,
               bool emissive = false) {
    b.sphere(at(x, y, z), {}, r, segS, std::max(3, rings - 2), c, alpha * a,
             emissive);
  }
  void cone(float x, float y, float z, float r, float h, Color c, float a = 1,
            float roll = 0, bool emissive = false) {
    b.cone(at(x, y, z, 0, 0, roll), {}, r, h, segS, c, alpha * a, emissive);
  }
  void cyl(float x, float y, float z, float r, float h, Color c, float a = 1,
           float pitch = 0, float roll = 0, bool emissive = false) {
    b.cylinder(at(x, y, z, 0, pitch, roll), {}, r, h, segS, c, alpha * a,
               emissive);
  }
  void prism(float x, float y, float z, float sx, float sy, float sz, Color c,
             float a = 1, float yaw = 0) {
    b.prism(at(x, y, z, yaw), {}, {sx, sy, sz}, c, alpha * a);
  }
  // Ring facing the player (local XY plane) and flat ring (local XZ).
  void ringFace(float x, float y, float z, float inner, float outer, Color c,
                float a = 1, float roll = 0, float arc = lp::kTau,
                float arcStart = 0) {
    b.ring(at(x, y, z, 0, lp::kPi / 2, roll), {}, inner, outer, seg, c,
           glow * a, true, arc, arcStart);
  }
  void ringFlat(float x, float y, float z, float inner, float outer, Color c,
                float a = 1, float pitch = 0, float roll = 0) {
    b.ring(at(x, y, z, 0, pitch, roll), {}, inner, outer, seg, c, glow * a,
           true);
  }
  void disc(float x, float y, float z, float r, Color c, float a = 1,
            float rim = 0) {
    b.disc(at(x, y, z), {}, r, seg, c, glow * a, true, rim);
  }
  void panel(float x, float y, float z, float w, float h, Color c, float a = 1,
             float yaw = 0, bool emissive = false) {
    const Transform tr = at(x, y, z, yaw);
    b.quad(tr.apply({-w/2,-h/2,0}), tr.apply({w/2,-h/2,0}),
           tr.apply({w/2,h/2,0}), tr.apply({-w/2,h/2,0}), c, alpha * a,
           emissive, true);
  }
  void tri(float x1,float y1,float z1,float x2,float y2,float z2,
           float x3,float y3,float z3, Color c, float a = 1,
           bool emissive = false) {
    b.tri(P(x1,y1,z1), P(x2,y2,z2), P(x3,y3,z3), c, alpha * a, emissive, true);
  }
  void line(float x1,float y1,float z1,float x2,float y2,float z2, float w,
            Color c, float a = 1) {
    b.line(P(x1,y1,z1), P(x2,y2,z2), w * root.scale.x, c, glow * a, true);
  }
  void lineFade(float x1,float y1,float z1,float x2,float y2,float z2,
                float w, Color c, float a1, float a2) {
    b.lineFade(P(x1,y1,z1), P(x2,y2,z2), w * root.scale.x, c, glow * a1,
               glow * a2, true);
  }
  // Camera-facing particle quad at a local position.
  void mote(float x, float y, float z, float size, Color c, float a) {
    const Vec center = P(x, y, z);
    const Vec r = root.right * (size * root.scale.x);
    const Vec u = root.up * (size * root.scale.x);
    b.quad(center - r - u, center + r - u, center + r + u, center - r + u, c,
           glow * a, true, true);
  }

  enum class ParticleMode { Fall, Rise, Orbit, Sparkle, Rain, Ember };
  // Deterministic particle field in a local box / ring. Count scales with
  // tier, particleDensity, phase and compact variant; hard-capped by the
  // remaining quad budget so hero geometry is never starved.
  void particles(ParticleMode mode, float radius, float height, float size,
                 int colorA, int colorB, float speedMul = 1) {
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
          z = std::sin(ang) * radius * std::sqrt(h2) * 0.7f;
          y = height * (1.f - cycle);
          x += std::sin(t * 1.3f + h1 * 9.f) * 0.35f;
          a *= std::sin(cycle * lp::kPi);
          break;
        case ParticleMode::Rise:
          x = std::cos(ang) * radius * std::sqrt(h2);
          z = std::sin(ang) * radius * std::sqrt(h2) * 0.7f;
          y = height * cycle;
          x += std::sin(t * 1.1f + h1 * 7.f) * 0.3f;
          a *= std::sin(cycle * lp::kPi);
          break;
        case ParticleMode::Orbit: {
          const float oa = ang + t * (0.25f + 0.35f * h2) * speedMul;
          const float r = radius * (0.55f + 0.45f * h3);
          x = std::cos(oa) * r; z = std::sin(oa) * r * 0.55f;
          y = height * (h2 - 0.5f) + std::sin(t + h1 * 6.f) * 0.3f;
          break;
        }
        case ParticleMode::Sparkle:
          x = (h1 - .5f) * radius * 2.f;
          y = (h2 - .5f) * height;
          z = (h3 - .5f) * radius * 0.8f;
          a *= 0.35f + 0.65f * std::abs(std::sin(t * 2.2f + h1 * 20.f));
          break;
        case ParticleMode::Rain:
          x = (h1 - .5f) * radius * 2.f;
          z = (h2 - .5f) * radius;
          y = height * (1.f - std::fmod(cycle * 3.f, 1.f));
          line(x, y, z, x + 0.12f, y + size * 6.f, z, size * 0.35f,
               C(colorA), 0.5f * a);
          continue;
        case ParticleMode::Ember:
          x = std::cos(ang) * radius * std::sqrt(h2);
          z = std::sin(ang) * radius * std::sqrt(h2) * 0.7f;
          y = height * cycle;
          x += std::sin(t * 2.4f + h1 * 11.f) * 0.45f * cycle;
          a *= (1.f - cycle) * (0.6f + 0.4f * beat);
          break;
      }
      mote(x, y, z, size * (0.7f + 0.6f * h2) * (1.f + 0.35f * beat + 0.25f * treble),
           C(i & 1 ? colorB : colorA), a);
    }
  }

  void stars(int count, float radius, float yBase, float size) {
    count = std::min(count, std::max(0, b.remaining() - reserve / 2));
    for (int i = 0; i < count; ++i) {
      const float h1 = hash(uint32_t(900 + i * 3)), h2 = hash(uint32_t(901 + i * 3));
      const float ang = (h1 - .5f) * 2.4f;
      const float el = 0.15f + h2 * 0.9f;
      mote(std::sin(ang) * radius, yBase + std::sin(el) * radius * 0.55f,
           std::cos(ang) * radius * 0.6f, size * (0.6f + h2),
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
    cyl(x, y + h / 2, z, r, h, c);
    box(x, y + h + r * .4f, z, r * 2.6f, r * .8f, r * 2.6f, C(1));
    box(x, y + r * .4f, z, r * 2.6f, r * .8f, r * 2.6f, C(1));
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
                {glow * aBottom, glow * aBottom, glow * aTop, glow * aTop},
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
  void companions(int index) {
    const int base = lp::segmentsFor(tier, 4, 6, 10, 14);
    int want = int(float(base) * festivity() * compact);
    want = std::min(want, b.remaining() / 3);
    const bool candles = motifGroup(index) == MotifGroup::Piano ||
                         index == 27 || index == 8 || index == 29;
    for (int i = 0; i < want; ++i) {
      const float a = lp::kTau * float(i) / float(std::max(1, want)) +
                      t * .12f;
      const float r = 5.6f + hash(uint32_t(i * 7)) * 1.4f;
      const float x = std::cos(a) * r, z = std::sin(a) * r * .62f + .8f;
      const float y = -1.5f + hash(uint32_t(i * 7 + 1)) * 3.4f +
                      std::sin(t * 1.3f + float(i) * 1.9f) * (.18f + .3f * mid);
      if (candles) candle(x, y - .5f, z, .8f);
      else lantern(x, y, z, .30f, C(i % 2 ? 1 : 0));
    }
    // Glitter dust (treble layer), front depth.
    const int glitter = std::min(
        int(float(lp::segmentsFor(tier, 6, 12, 20, 30)) * festivity()),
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
};

inline void buildScene(Ctx& c, int index) {
  const float beat = c.beat, t = c.t;
  switch (index) {
    case 0: {  // Moonlight Piano: grand piano under a huge moon + lake sheen
      c.disc(3.2f, 4.6f, 6.f, 2.6f, c.C(1), .95f, .25f);
      c.disc(3.2f, 4.6f, 6.2f, 3.4f, c.C(0), .28f, 0.f);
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
      c.prism(0, -1.2f, 0, 3.4f, 2.2f, 9.f, c.C(2), 1.f, lp::kPi / 2);
      c.box(0, -.1f, 0, 8.2f, .3f, 3.0f, c.C(2), 1.f, 0, 0, roll);
      c.cyl(-1.4f, 2.6f, 0, .14f, 6.4f, c.C(3));
      c.cyl(2.4f, 2.0f, 0, .11f, 5.0f, c.C(3));
      const float billow = .5f + .5f * std::sin(t * 1.4f);
      c.tri(-3.5f, 4.9f, 0, .7f, 4.9f, 0, -1.4f, 1.6f, -billow, c.C(1), .95f);
      c.tri(.9f, 4.0f, 0, 3.9f, 4.0f, 0, 2.4f, 1.2f, -billow * .8f, c.C(1),
            .9f);
      c.tri(-1.4f, 5.9f, 0, .1f, 5.55f, 0, -1.4f, 5.2f, 0, c.C(0), 1.f, true);
      for (int i = 0; i < 5; ++i) {
        const float z = -4.f + float(i) * 2.1f;
        const float y = -2.5f + std::sin(t * 1.8f + float(i) * 1.3f) * .35f;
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
      c.sphere(0, 0, 0, 2.5f, c.C(0), 1.f);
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
      c.sphere(0, 0, 0, 2.7f, c.C(0), 1.f, false, &alt);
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
          c.panel(float(side) * (4.55f - float(i) * .38f), 2.2f,
                  -.2f + sway, .75f, 6.6f, c.C(0), .96f, float(side) * .18f);
        }
      c.sphereS(-1.1f, 1.6f, .6f, .85f, c.C(2));   // comedy mask
      c.sphereS(1.1f, 1.6f, .6f, .85f, c.C(1));    // tragedy mask
      c.mote(-1.35f, 1.85f, -.25f, .12f, c.C(3), .95f);
      c.mote(-.85f, 1.85f, -.25f, .12f, c.C(3), .95f);
      c.mote(1.1f, 1.1f, -.25f, .14f, c.C(3), .95f);
      for (int i = 0; i < 7; ++i)
        c.sphereS(-4.5f + float(i) * 1.5f, -1.75f, -2.2f, .20f, c.C(1), .95f,
                  true);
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
      c.b.sphere(ball, {}, 1.9f, c.seg, c.rings + 2, c.C(0), c.alpha, true,
                 &alt);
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
      const int horses = lp::segmentsFor(c.tier, 4, 6, 8, 8);
      for (int i = 0; i < horses; ++i) {
        const float a = lp::kTau * float(i) / float(horses) + t * .55f;
        const float x = std::cos(a) * 3.3f, z = std::sin(a) * 3.3f;
        const float y = -.4f + std::sin(t * 2.2f + float(i) * 1.7f) * .45f;
        c.line(x, 3.4f, z, x, y + .5f, z, .07f, c.C(2), .8f);
        c.box(x, y, z, 1.25f, .62f, .42f, c.C(i % 2 ? 2 : 0), 1.f, -a - lp::kPi / 2);
        c.box(x - std::sin(a) * .72f, y + .42f, z + std::cos(a) * .72f,
              .42f, .55f, .34f, c.C(i % 2 ? 0 : 1), 1.f, -a - lp::kPi / 2);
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
        const float x = std::cos(a) * 7.5f, z = std::sin(a) * 7.5f;
        const float tilt = std::sin(t * .7f + float(i) * 1.3f) * .08f;
        c.panel(std::cos(a) * 7.36f, 1.6f, std::sin(a) * 7.36f, 2.0f, 5.2f,
                c.C(1), .55f + .25f * beat, -a + lp::kPi / 2);
        c.box(x, 1.6f, z, 2.25f, 5.5f, .12f, c.C(3), .9f, -a + lp::kPi / 2,
              tilt);
        c.mote(x, 4.6f, z, .14f, c.C(2), .9f);
      }
      c.ringFlat(0, -1.4f, 0, 5.6f, 5.85f, c.C(0), .55f);
      c.disc(0, 6.5f, 6.f, 1.1f, c.C(1), .7f, .2f);
      c.particles(Ctx::ParticleMode::Sparkle, 7.f, 6.f, .07f, 0, 1);
      break;
    }
    case 14: {  // Bloom Field: flower field ringing the player, sun
      const int n = lp::segmentsFor(c.tier, 14, 24, 36, 48);
      for (int i = 0; i < n; ++i) {
        const float h1 = c.hash(uint32_t(i * 3)), h2 = c.hash(uint32_t(i * 3 + 1));
        const float a = h1 * lp::kTau;
        const float r = 3.5f + h2 * 8.f;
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
      c.cyl(-4.4f, 1.2f, 3.f, 1.5f, 7.f, c.C(0));
      c.cyl(4.4f, .7f, 3.f, 1.5f, 6.f, c.C(0));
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
          c.line(dx * std::cos(e0) * 11.f, std::sin(e0) * 8.f,
                 dz * std::cos(e0) * 11.f, dx * std::cos(e1) * 11.f,
                 std::sin(e1) * 8.f, dz * std::cos(e1) * 11.f, .07f,
                 c.C(i % 2 ? 2 : 0), .55f + .35f * beat);
        }
      }
      c.ringFlat(0, 7.6f, 0, 1.6f, 1.85f, c.C(1), .8f);
      c.stars(lp::segmentsFor(c.tier, 22, 40, 64, 92), 13.f, 0.f, .10f);
      c.particles(Ctx::ParticleMode::Sparkle, 9.f, 8.f, .08f, 1, 0);
      break;
    }
    case 19: {  // Ember Heart: beating heart, ember ring, cracks of light
      const float pulse = 1.f + .16f * beat;
      c.sphere(-.95f * pulse, 1.15f, 0, 1.25f * pulse, c.C(0));
      c.sphere(.95f * pulse, 1.15f, 0, 1.25f * pulse, c.C(0));
      c.cone(0, -.55f, 0, 1.75f * pulse, 3.1f * pulse, c.C(2), 1.f, lp::kPi);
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
      c.box(0, -.45f, 0, 3.6f, .55f, 1.3f, c.C(2));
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
        c.box(x, -2.4f + h / 2, z, 1.9f, h, 1.9f, c.C(3), .96f);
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
      c.box(-7.5f, -.6f, 7.f, 5.f, 3.6f, 2.5f, c.C(3));
      c.box(7.8f, -.9f, 8.f, 4.4f, 3.0f, 2.5f, c.C(3));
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
        const float r = 6.5f + c.hash(uint32_t(i + 40)) * 3.f;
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
      c.ringFlat(0, -1.55f, 0, 4.6f, 4.85f, c.C(1), .5f);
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
      c.box(0, .6f, 3.f, 9.5f, 5.6f, 2.0f, c.C(0));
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
    default:
      break;
  }
}

// Variant dressing: cave crystals / underwater bubbles, compact ring.
inline void buildVariant(Ctx& c, Variant variant) {
  if (variant == Variant::Cave) {
    for (int i = 0; i < 7; ++i) {
      const float a = lp::kTau * float(i) / 7.f + .4f;
      const float x = std::cos(a) * 6.8f, z = std::sin(a) * 5.f;
      c.cone(x, -2.2f, z, .5f, 2.4f + c.hash(uint32_t(i)) * 1.6f,
             Color{.55f, .85f, .95f}, .85f, .18f, true);
    }
    c.particles(Ctx::ParticleMode::Sparkle, 6.f, 5.f, .06f, 1, 0);
  } else if (variant == Variant::Underwater) {
    c.particles(Ctx::ParticleMode::Rise, 6.5f, 7.f, .11f, 1, 0, 1.1f);
    c.ringFlat(0, 3.8f, 0, 3.4f, 3.65f, Color{.6f, .95f, 1.f}, .35f);
  }
}


// Beta2 luxury detail pass: runs after the hero scene, inside the quad
// reserve particles held back. Every motif gets living detail; the named
// heroes (piano/planet/moon/ice/ship/carpet/disco/carousel/city/stage)
// get their specific upgrades. Depth layers: backdrop (far) + hero +
// companions (mid) + glitter/particles (front).
inline void buildLuxury(Ctx& c, int index) {
  const float beat = c.beat, t = c.t;
  c.backdrop();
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
        c.cyl(float(side) * 6.4f, .4f, 2.6f, 1.05f, 5.6f, c.crystal(), .92f);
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
      for (int i = 0; i < 7; ++i)
        c.cone(-5.5f + float(i) * 1.8f, -2.0f, -1.6f, .30f,
               1.1f + c.hash(uint32_t(i)) * .9f, c.crystal(), .85f,
               (c.hash(uint32_t(i + 9)) - .5f) * .5f, true);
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
      }
      break;
    }
    case 11: {  // Disco Orbit: facet sparkles pinned to the ball
      const float spin = t * .7f;
      const int facets = lp::segmentsFor(c.tier, 10, 18, 28, 40);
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
      const int horses = lp::segmentsFor(c.tier, 4, 6, 8, 8);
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
               i % 4 ? c.gold() : c.crystal(), .55f + .45f * h1);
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
      c.lineFade(-5.4f, 5.8f, -.2f, sweep, -2.1f, -.2f, .20f, c.gold(),
                 .5f + .3f * beat, .04f);
      c.lineFade(5.4f, 5.8f, -.2f, -sweep, -2.1f, -.2f, .20f, c.silver(),
                 .5f + .3f * beat, .04f);
      c.lineFade(0, 6.4f, .6f, 0, -2.1f, -.2f, .26f, c.C(1),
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
    default: {  // remaining motifs: living windows/lanterns/glitter ring
      c.ringFlat(0, -2.3f, .5f, 5.2f, 5.45f, c.gold(), .32f + .25f * beat);
      for (int i = 0; i < 6; ++i) {
        const float a = lp::kTau * float(i) / 6.f + t * .08f;
        c.lantern(std::cos(a) * 6.4f, .6f + std::sin(t + float(i)) * .35f,
                  std::sin(a) * 4.f + 1.f, .24f, c.C(i % 2 ? 1 : 2));
      }
      break;
    }
  }
  if (c.global.floorReflection &&
      sceneInfo(index).placement == Placement::Stage)
    c.floorReflection();
  c.companions(index);
  c.chorusBurst(index);
  c.introReveal();
  if (c.global.intro && c.introAge < 4.2f) {
    const float fadeIn = std::clamp(c.introAge / .7f, 0.f, 1.f);
    const float fadeOut = std::clamp((4.2f - c.introAge) / 1.1f, 0.f, 1.f);
    c.titleGlyphs(kCatalog[size_t(index)].environment.data(),
                  std::min(fadeIn, fadeOut) * .95f);
  }
}

}  // namespace detail

// Render one special scene through the emit callback. Respecting the
// budget is guaranteed by the Builder hard cap; report.dropped tells the
// parent how much particle detail was shed (diagnostics).
inline SceneReport renderScene(const SceneParams& p, const lp::EmitFn& emit) {
  const int index = std::clamp(p.index, 0, kCount - 1);
  const SceneInfo& info = sceneInfo(index);
  const EnvSettings set = clampSettings(p.settings);
  const GlobalSettings global = clampGlobal(p.global);
  const int tier = std::clamp(p.tier, 0, 3);
  // Budget preserved: scene keeps 70% of the ambient cap per quality.
  const int budget = p.budgetOverride >= 0
                         ? std::min(p.budgetOverride, lp::quadCap(tier))
                         : lp::sceneQuadBudget(tier);

  detail::Ctx c;
  c.b = Builder(p.eye, budget);
  c.b.flipWinding = true;  // right=cross(forward,up): determinant -1 basis
  c.pal = paletteFor(index, set.color, p.variant);
  if (global.coverColor && p.hasCover) {
    // Cover-art palette accent: signature stays dominant, cover tints it.
    c.pal[2] = lp::blendColor(c.pal[2], p.coverAccent, .45f);
    c.pal[0] = lp::blendColor(c.pal[0], p.coverAccent, .16f);
  }
  c.set = set;
  c.global = global;
  c.tier = tier;
  c.seg = lp::segmentsFor(tier, 10, 16, 24, 36);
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
  c.beat = std::clamp(p.beat, 0.f, 1.f) * float(set.beat) / 100.f;
  c.beat = std::clamp(c.beat + .35f * c.prePulse * float(set.beat) / 100.f,
                      0.f, 1.5f);
  c.energy = std::clamp(p.energy, 0.f, 1.f);

  // Anchor: caller-owned state locks at scene start (world/follow/orbit);
  // stateless callers keep Beta1 placement relative to p.anchor/p.forward.
  AnchorState::Output anchorOut;
  bool anchored = false;
  if (p.anchorState) {
    AnchorState::Input in;
    in.index = index;
    in.player = p.anchor;
    in.forward = p.forward;
    in.dt = p.dt;
    in.playing = p.playing;
    in.preview = p.preview;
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
    c.phase = std::clamp(phase2Scale(anchorOut.phase), .4f, 1.4f);
  } else {
    c.phase = std::clamp(p.phaseScale, .4f, 1.4f);
    c.phase2 = phase2For(p.progress, c.energy, p.playing || p.preview);
    c.intro = 1.f;
    c.introAge = 99.f;
  }

  const float fade = std::clamp(p.fade, 0.f, 1.f);
  const float intensity = float(set.intensity) / 100.f;
  // Alpha cap: scene never exceeds 0.82 * intensity (lyric protection).
  const float alphaCap = std::min(1.f, .82f * intensity);
  const float introAlpha = .25f + .75f * c.intro;
  c.alpha = fade * alphaCap * introAlpha * (anchored ? anchorOut.dip : 1.f);
  const float luxury = std::clamp(float(global.glowLuxury) / 100.f, 0.f, 1.5f);
  c.glow = fade * std::min(1.f, alphaCap * (0.8f + 0.45f * c.beat +
                                             0.35f * c.chorus)) *
           luxury * introAlpha;

  Vec fwd = anchored ? anchorOut.fwd
                     : lp::normalized(Vec{p.forward.x, 0, p.forward.z},
                                      {0, 0, 1});
  const Vec up{0, 1, 0};
  const Vec right = lp::normalized(lp::cross(fwd, up), {1, 0, 0});

  const bool compact = p.variant != Variant::Normal;
  c.compact = compact ? 0.55f : 1.f;  // particle-count factor
  float distance = std::max(info.distance * float(set.distance) / 100.f,
                            p.lyricDistance + 6.f);
  float height = info.height;
  if (info.placement == Placement::Surround) distance = 0.f;
  if (compact) {
    distance = std::min(distance, 6.5f);
    height = std::min(height, 1.4f);
  }
  // Breathing idle + bass layer + intro scale-in (secondary motion).
  const float breathe = 1.f + .02f * std::sin(c.t * .9f) + .03f * c.bass;
  const float pulse = (1.f + 0.05f * c.beat) * breathe *
                      (.82f + .18f * c.intro);
  float scale = info.scale * float(set.size) / 100.f *
                (compact ? 0.38f : 1.f) * pulse * (0.82f + 0.18f * c.phase);
  if (info.placement == Placement::Surround && !compact) {
    // Surround ring stays outside the lyric plane.
    const float wantRadius = p.lyricDistance + 3.5f;
    scale = std::max(scale, wantRadius / 7.5f);
  }

  c.root.pos = anchored ? anchorOut.pos
                        : p.anchor + fwd * distance + up * height;
  c.root.pos.y += std::sin(c.t * .7f) * .07f;  // idle float, anchor intact
  c.root.right = right;
  c.root.up = up;
  c.root.forward = fwd;
  c.root.scale = {scale, scale, scale};

  detail::buildScene(c, index);
  detail::buildLuxury(c, index);
  detail::buildVariant(c, p.variant);

  SceneReport report;
  report.budget = budget;
  report.dropped = c.b.dropped;
  report.motif = info.motif;
  report.anchorPos = c.root.pos;
  report.playerDistance = lp::length(c.root.pos - p.anchor);
  report.sceneAlpha = c.alpha;
  report.intro = c.intro;
  report.chorus = c.chorus;
  report.phase = c.phase2;
  report.emitted = c.b.flush(emit);
  return report;
}

}  // namespace lyra_special
