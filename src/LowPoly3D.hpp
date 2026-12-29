#pragma once
// Aurelis Lyra 1.9.9 Beta8: low-poly quad-soup geometry for Special
// Environments. Deliberately decoupled from WorldLyrics3D.hpp (no circular
// include): geometry is emitted through a callback with this module's own
// Vec/Color types.
//
// INTEGRATION ADAPTER (parent, in renderAmbient next to emitGradient):
//   lyra_lowpoly::EmitFn emitSpecial =
//     [&](const std::array<lyra_lowpoly::Vec,4>& p,
//         lyra_lowpoly::Color rgb, const std::array<float,4>& alpha) {
//       emitGradient({p[0].x,p[0].y,p[0].z},{p[1].x,p[1].y,p[1].z},
//                    {p[2].x,p[2].y,p[2].z},{p[3].x,p[3].y,p[3].z},
//                    {rgb[0],rgb[1],rgb[2]},alpha);
//     };
// Coordinates are world-space (same space emitGradient expects before its
// camera-origin subtraction); alpha is per-corner like emitGradient's.
// Face sorting is far-to-near against Builder::eye (pass the camera /
// visualCam position) so the existing alpha-blended quad pass composites
// correctly without a depth-sorted renderer change.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace lyra_lowpoly {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTau = 6.28318530717958647692f;

struct Vec {
  float x = 0, y = 0, z = 0;
  Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec operator*(float s) const { return {x * s, y * s, z * s}; }
  Vec operator/(float s) const { return {x / s, y / s, z / s}; }
  Vec operator-() const { return {-x, -y, -z}; }
  bool operator==(Vec b) const { return x == b.x && y == b.y && z == b.z; }
};
inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec cross(Vec a, Vec b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length2(Vec a) { return dot(a, a); }
inline float length(Vec a) { return std::sqrt(length2(a)); }
inline Vec normalized(Vec a, Vec fallback = {1, 0, 0}) {
  const float d = length(a);
  return d > 1e-5f ? a / d : fallback;
}
inline Vec lerp(Vec a, Vec b, float t) { return a + (b - a) * t; }

// RGB 0..1, identical layout to lm_lyrics_fx::Color (std::array<float,3>).
using Color = std::array<float, 3>;
inline Color clampColor(Color c) {
  return {std::clamp(c[0], 0.f, 1.f), std::clamp(c[1], 0.f, 1.f),
          std::clamp(c[2], 0.f, 1.f)};
}
inline Color scaleColor(Color c, float s) {
  return clampColor({c[0] * s, c[1] * s, c[2] * s});
}
inline Color blendColor(Color a, Color b, float t) {
  t = std::clamp(t, 0.f, 1.f);
  return clampColor({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t,
                     a[2] + (b[2] - a[2]) * t});
}

// Beta3 materials: deep/base/highlight gradient triples. Scenes shade
// with gradientColor(material, u) so gold/silver/crystal/glass read as
// materials instead of flat tints; rim glow rings use `hi`.
struct Material { Color deep, base, hi; };
inline Material goldMaterial() {
  return {{{.45f,.26f,.05f}},{{1.f,.78f,.30f}},{{1.f,.95f,.72f}}};
}
inline Material silverMaterial() {
  return {{{.32f,.36f,.46f}},{{.88f,.92f,1.f}},{{1.f,1.f,1.f}}};
}
inline Material crystalMaterial() {
  return {{{.10f,.30f,.55f}},{{.45f,.85f,1.f}},{{.90f,.99f,1.f}}};
}
inline Material glassMaterial() {
  return {{{.12f,.30f,.42f}},{{.62f,.90f,1.f}},{{.95f,1.f,1.f}}};
}
inline Material roseGoldMaterial() {
  return {{{.42f,.18f,.16f}},{{.96f,.62f,.52f}},{{1.f,.88f,.80f}}};
}
inline Material pearlMaterial() {
  return {{{.55f,.58f,.72f}},{{.94f,.94f,.98f}},{{1.f,1.f,1.f}}};
}
inline Material obsidianMaterial() {
  return {{{.02f,.02f,.05f}},{{.16f,.16f,.26f}},{{.62f,.68f,.92f}}};
}
inline Material emeraldMaterial() {
  return {{{.02f,.28f,.20f}},{{.16f,.85f,.58f}},{{.78f,1.f,.90f}}};
}
inline Color gradientColor(const Material& m, float u) {
  u = std::clamp(u, 0.f, 1.f);
  return u < .5f ? blendColor(m.deep, m.base, u * 2.f)
                 : blendColor(m.base, m.hi, (u - .5f) * 2.f);
}
// Vertex-gradient shading factor: smooth terminator from dot(normal,
// light). `phase` 0..1 shifts the terminator (moon phase: 1 = full).
inline float terminatorShade(float ndotl, float phase = 1.f) {
  const float shift = (std::clamp(phase, 0.f, 1.f) - .5f) * 1.15f;
  const float u = std::clamp((ndotl + .28f + shift) / .72f, 0.f, 1.f);
  return u * u * (3.f - 2.f * u);
}

struct Quad {
  std::array<Vec, 4> p{};
  Color rgb{1, 1, 1};
  std::array<float, 4> alpha{1, 1, 1, 1};
  float depth2 = 0;  // squared distance centroid->eye, set by Builder
};

using EmitFn = std::function<void(const std::array<Vec, 4>&, Color,
                                  const std::array<float, 4>&)>;

// Quad caps mirror AmbientEnvironment.hpp curtainPlan caps (300/900/1600/
// 3600 for tiers 0..3). Beta3 "Domain": a special scene reserves 88% of
// the ambient cap (264/792/1408/3168) because every other environment is
// force-suppressed while it shows; HUD/lyric-protection quads keep the
// remaining 12%. The parent may pass a smaller explicit budget when
// sharing the frame (crossfade: both scenes render with half, so the
// shared domain layers are budget-split, never double-drawn at full cost).
inline constexpr std::array<int, 4> kQuadCaps{300, 900, 1600, 3600};
inline int quadCap(int tier) { return kQuadCaps[size_t(std::clamp(tier, 0, 3))]; }
inline int sceneQuadBudget(int tier) { return quadCap(tier) * 88 / 100; }
// Explicit split of a scene budget: hero model 40%, player-centred
// domain layers 40%, particles/fx 20% (remainder to the hero). Beta4
// filled each share to ~92% with layered detail (scaled by festivity
// / particle density / song phase), so the 88% cap is actually used
// instead of sitting sparse at high tiers. Beta6 moves 5 points from
// hero fill to the domain: the authored hero model is built first and
// unchanged, only its companion/detail fill thins, while the domain
// gains room for composition clusters at every tier (at the old
// 45/35 split the domain core alone exhausted its share at tier<=2
// and perimeter/sky/composition were budget-dropped).
// Beta4 domain floor radius by quality tier (blocks, before the
// domainRadius setting / phase / intro factors): Low compact, Medium
// wide, High wider, Ultra largest.
inline constexpr std::array<float, 4> kDomainRadii{11.f, 16.f, 21.f, 27.f};
inline float domainRadiusForTier(int tier) {
  return kDomainRadii[size_t(std::clamp(tier, 0, 3))];
}
// Beta4/Beta5 vertical follow: the domain floor sits at the player's
// feet (view.position minus the Beta5 calibrated eye offset, see
// SpecialScenes.hpp EyeOffsetCalibrator) and tracks height fast in
// EVERY anchor mode, separate from horizontal (XZ) anchoring.
inline constexpr float kVerticalTau = 0.15f;
struct BudgetSplit { int hero = 0, domain = 0, particle = 0; };
inline BudgetSplit budgetSplit(int total) {
  total = std::max(0, total);
  BudgetSplit b;
  // Beta22 Luxury World Transform: hero/domain/particle 34/50/16
  // (Low total<=300: 30/58/12) so the transformed world, built
  // first inside the domain share, is the dominant layer.
  if (total <= 300) {
    b.domain = total * 58 / 100;
    b.particle = total * 12 / 100;
  } else {
    b.domain = total * 50 / 100;
    b.particle = total * 16 / 100;
  }
  b.hero = total - b.domain - b.particle;
  return b;
}
// Tessellation ladder per tier; scenes pick from this instead of hardcoding.
inline int segmentsFor(int tier, int low, int mid, int high, int ultra) {
  const std::array<int, 4> v{low, mid, high, ultra};
  return v[size_t(std::clamp(tier, 0, 3))];
}

// Local -> world transform. Euler rotation is applied in local space
// (yaw around Y, then pitch around X, then roll around Z), then the
// orthonormal basis (right/up/forward columns) maps into world space, so a
// scene anchored to the player's facing can reuse every primitive.
// Default basis is identity (world axes). Non-uniform scale is applied
// before rotation.
struct Transform {
  Vec pos{};
  Vec scale{1, 1, 1};
  float yaw = 0, pitch = 0, roll = 0;
  Vec right{1, 0, 0}, up{0, 1, 0}, forward{0, 0, 1};

  Vec apply(Vec v) const {
    v = {v.x * scale.x, v.y * scale.y, v.z * scale.z};
    if (roll != 0.f) {
      const float c = std::cos(roll), s = std::sin(roll);
      v = {v.x * c - v.y * s, v.x * s + v.y * c, v.z};
    }
    if (pitch != 0.f) {
      const float c = std::cos(pitch), s = std::sin(pitch);
      v = {v.x, v.y * c - v.z * s, v.y * s + v.z * c};
    }
    if (yaw != 0.f) {
      const float c = std::cos(yaw), s = std::sin(yaw);
      v = {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
    }
    return pos + right * v.x + up * v.y + forward * v.z;
  }
  // Direction-only transform (no translation), for normals/light dirs.
  Vec applyDir(Vec v) const {
    const Transform t{Vec{}, scale, yaw, pitch, roll, right, up, forward};
    return normalized(t.apply(v), right);
  }
  Transform translated(Vec localOffset) const {
    Transform t = *this;
    t.pos = apply(localOffset);
    return t;
  }
  Transform rotated(float dyaw, float dpitch = 0, float droll = 0) const {
    Transform t = *this;
    t.yaw += dyaw; t.pitch += dpitch; t.roll += droll;
    return t;
  }
  Transform scaled(float s) const {
    Transform t = *this;
    t.scale = {scale.x * s, scale.y * s, scale.z * s};
    return t;
  }
};

// Accumulates quads with fake lighting, backface culling and a hard budget,
// then flushes far-to-near through the emit callback.
struct Builder {
  Vec eye{};                       // camera position for culling/sorting
  Vec lightDir = normalized(Vec{-0.45f, 0.8f, -0.4f});  // toward the light
  float ambient = 0.42f;           // fake-light floor
  int budget = sceneQuadBudget(2);
  bool cullBackfaces = true;
  // Set when geometry is mapped through a basis with negative determinant
  // (e.g. right=cross(forward,up) in a left-handed world): winding flips,
  // so culling/lighting normals must be inverted to keep front faces.
  bool flipWinding = false;
  std::vector<Quad> quads;
  int dropped = 0;                 // quads refused by the budget

  explicit Builder(Vec eyePos = {}, int quadBudget = sceneQuadBudget(2))
      : eye(eyePos), budget(std::max(0, quadBudget)) {
    quads.reserve(size_t(std::min(budget, 3200)));
  }

  int remaining() const { return std::max(0, budget - int(quads.size())); }
  bool full() const { return remaining() <= 0; }

  // Core entry. `emissive` skips fake lighting (glow, neon, stars).
  // `doubleSided` skips backface culling (panels, sails, curtains, discs).
  void quad(Vec a, Vec b, Vec c, Vec d, Color rgb, float alpha,
            bool emissive = false, bool doubleSided = false) {
    quadAlpha(a, b, c, d, rgb, {alpha, alpha, alpha, alpha}, emissive,
              doubleSided);
  }
  void quadAlpha(Vec a, Vec b, Vec c, Vec d, Color rgb,
                 std::array<float, 4> alpha, bool emissive = false,
                 bool doubleSided = false) {
    if (*std::max_element(alpha.begin(), alpha.end()) <= 0.008f) return;
    if (full()) { ++dropped; return; }
    const Vec n = cross(b - a, d - a);
    const float nl = length(n);
    if (nl < 1e-7f) return;  // degenerate
    const Vec normal = flipWinding ? -(n / nl) : n / nl;
    const Vec centroid = (a + b + c + d) * 0.25f;
    // Outward winding: front faces point away from the solid, i.e. toward
    // the eye when visible. Cull when the normal faces away from the eye.
    if (cullBackfaces && !doubleSided && dot(normal, centroid - eye) >= 0.f)
      return;
    float shade = 1.f;
    if (!emissive) {
      const float diff = std::max(0.f, dot(normal, lightDir));
      // Wrap lighting keeps shadow sides readable in a dark world.
      shade = ambient + (1.f - ambient) * (0.35f + 0.65f * diff);
    }
    Quad q;
    q.p = {a, b, c, d};
    q.rgb = scaleColor(rgb, shade);
    q.alpha = alpha;
    for (float& v : q.alpha) v = std::clamp(v, 0.f, 1.f);
    q.depth2 = length2(centroid - eye);
    quads.push_back(q);
  }
  // Triangle as a degenerate quad (c == d), matching the renderer's fan
  // convention (emitGradient disc fans use the same trick).
  void tri(Vec a, Vec b, Vec c, Color rgb, float alpha,
           bool emissive = false, bool doubleSided = false) {
    quad(a, b, c, c, rgb, alpha, emissive, doubleSided);
  }

  // ---- Primitives (local space, through a Transform) -------------------
  // Axis-aligned box centred at `center` with full extents `size`.
  void box(const Transform& t, Vec center, Vec size, Color rgb, float alpha,
           bool emissive = false) {
    const Vec h{size.x * .5f, size.y * .5f, size.z * .5f};
    auto P = [&](float sx, float sy, float sz) {
      return t.apply({center.x + sx * h.x, center.y + sy * h.y,
                      center.z + sz * h.z});
    };
    // Outward-wound faces: +x,-x,+y,-y,+z,-z.
    quad(P(1,-1,1), P(1,-1,-1), P(1,1,-1), P(1,1,1), rgb, alpha, emissive);
    quad(P(-1,-1,-1), P(-1,-1,1), P(-1,1,1), P(-1,1,-1), rgb, alpha, emissive);
    quad(P(-1,1,1), P(1,1,1), P(1,1,-1), P(-1,1,-1), rgb, alpha, emissive);
    quad(P(-1,-1,-1), P(1,-1,-1), P(1,-1,1), P(-1,-1,1), rgb, alpha, emissive);
    quad(P(-1,-1,1), P(1,-1,1), P(1,1,1), P(-1,1,1), rgb, alpha, emissive);
    quad(P(1,-1,-1), P(-1,-1,-1), P(-1,1,-1), P(1,1,-1), rgb, alpha, emissive);
  }

  // Triangular prism: ridge along Z, triangle in XY (roofs, hulls, wedges).
  void prism(const Transform& t, Vec center, Vec size, Color rgb, float alpha,
             bool emissive = false) {
    const float hx = size.x * .5f, hy = size.y * .5f, hz = size.z * .5f;
    auto P = [&](float x, float y, float z) {
      return t.apply({center.x + x, center.y + y, center.z + z});
    };
    const Vec a = P(-hx, -hy, hz), b = P(hx, -hy, hz), c = P(0, hy, hz);
    const Vec a2 = P(-hx, -hy, -hz), b2 = P(hx, -hy, -hz), c2 = P(0, hy, -hz);
    tri(a, b, c, rgb, alpha, emissive);
    tri(b2, a2, c2, rgb, alpha, emissive);
    quad(b, b2, c2, c, rgb, alpha, emissive);    // right slope
    quad(a2, a, c, c2, rgb, alpha, emissive);    // left slope
    quad(a2, b2, b, a, rgb, alpha, emissive);    // base
  }

  // Pyramid / cone with an n-gon base (canopies, spires, trees, flames).
  void cone(const Transform& t, Vec center, float radius, float height,
            int segments, Color rgb, float alpha, bool emissive = false) {
    segments = std::clamp(segments, 3, 48);
    const Vec apex = t.apply({center.x, center.y + height * .5f, center.z});
    const Vec baseC = t.apply({center.x, center.y - height * .5f, center.z});
    for (int i = 0; i < segments; ++i) {
      const float a0 = kTau * float(i) / float(segments);
      const float a1 = kTau * float(i + 1) / float(segments);
      const Vec p0 = t.apply({center.x + std::cos(a0) * radius,
                              center.y - height * .5f,
                              center.z + std::sin(a0) * radius});
      const Vec p1 = t.apply({center.x + std::cos(a1) * radius,
                              center.y - height * .5f,
                              center.z + std::sin(a1) * radius});
      tri(p1, p0, apex, rgb, alpha, emissive);
      tri(p0, p1, baseC, rgb, alpha, emissive);
    }
  }

  void cylinder(const Transform& t, Vec center, float radius, float height,
                int segments, Color rgb, float alpha, bool emissive = false,
                bool capped = true) {
    segments = std::clamp(segments, 3, 48);
    const float hy = height * .5f;
    const Vec topC = t.apply({center.x, center.y + hy, center.z});
    const Vec botC = t.apply({center.x, center.y - hy, center.z});
    for (int i = 0; i < segments; ++i) {
      const float a0 = kTau * float(i) / float(segments);
      const float a1 = kTau * float(i + 1) / float(segments);
      auto P = [&](float a, float y) {
        return t.apply({center.x + std::cos(a) * radius, center.y + y,
                        center.z + std::sin(a) * radius});
      };
      quad(P(a1, -hy), P(a0, -hy), P(a0, hy), P(a1, hy), rgb, alpha, emissive);
      if (capped) {
        tri(P(a1, hy), P(a0, hy), topC, rgb, alpha, emissive);
        tri(P(a0, -hy), P(a1, -hy), botC, rgb, alpha, emissive);
      }
    }
  }

  // Low-poly sphere; rings excludes the two pole fans. Optional two-tone
  // banding (disco ball, planet) via alt color on alternating cells.
  void sphere(const Transform& t, Vec center, float radius, int segments,
              int rings, Color rgb, float alpha, bool emissive = false,
              const Color* alt = nullptr) {
    segments = std::clamp(segments, 4, 48);
    rings = std::clamp(rings, 2, 24);
    auto P = [&](int seg, int ring) {  // ring 0..rings, pole to pole
      const float phi = kPi * float(ring) / float(rings);
      const float th = kTau * float(seg) / float(segments);
      const float sp = std::sin(phi);
      return t.apply({center.x + radius * sp * std::cos(th),
                      center.y + radius * std::cos(phi),
                      center.z + radius * sp * std::sin(th)});
    };
    for (int r = 0; r < rings; ++r)
      for (int s = 0; s < segments; ++s) {
        const Color c = (alt && ((r + s) & 1)) ? *alt : rgb;
        if (r == 0)
          tri(P(s + 1, 1), P(s, 1), P(s, 0), c, alpha, emissive);
        else if (r == rings - 1)
          tri(P(s + 1, r), P(s, r), P(s, rings), c, alpha, emissive);
        else
          quad(P(s, r), P(s + 1, r), P(s + 1, r + 1), P(s, r + 1), c, alpha,
               emissive);
      }
  }

  // Flat annulus in the local XZ plane (tilt via Transform pitch/roll).
  // Double-sided: rings are read from both sides in orbit scenes.
  void ring(const Transform& t, Vec center, float inner, float outer,
            int segments, Color rgb, float alpha, bool emissive = false,
            float arc = kTau, float arcStart = 0.f) {
    segments = std::clamp(segments, 3, 72);
    for (int i = 0; i < segments; ++i) {
      const float a0 = arcStart + arc * float(i) / float(segments);
      const float a1 = arcStart + arc * float(i + 1) / float(segments);
      auto P = [&](float a, float r) {
        return t.apply({center.x + std::cos(a) * r, center.y,
                        center.z + std::sin(a) * r});
      };
      quad(P(a0, inner), P(a1, inner), P(a1, outer), P(a0, outer), rgb, alpha,
           emissive, true);
    }
  }

  // Flat annulus with per-edge alpha (floor motif rings, reflection
  // sheen, dome latitude bands read through gradQuad instead).
  void ringAlpha(const Transform& t, Vec center, float inner, float outer,
                 int segments, Color rgb, float alphaInner, float alphaOuter,
                 bool emissive = true) {
    segments = std::clamp(segments, 3, 72);
    for (int i = 0; i < segments; ++i) {
      const float a0 = kTau * float(i) / float(segments);
      const float a1 = kTau * float(i + 1) / float(segments);
      auto P = [&](float a, float r) {
        return t.apply({center.x + std::cos(a) * r, center.y,
                        center.z + std::sin(a) * r});
      };
      quadAlpha(P(a0, inner), P(a1, inner), P(a1, outer), P(a0, outer), rgb,
                {alphaInner, alphaInner, alphaOuter, alphaOuter}, emissive,
                true);
    }
  }

  // Flat disc in the local XY plane (moons, suns, portals), centre fan with
  // optional soft rim alpha falloff like the Beta11 radial discs.
  void disc(const Transform& t, Vec center, float radius, int segments,
            Color rgb, float alpha, bool emissive = true, float rimAlpha = 0.f) {
    segments = std::clamp(segments, 4, 48);
    const Vec c = t.apply(center);
    for (int i = 0; i < segments; ++i) {
      const float a0 = kTau * float(i) / float(segments);
      const float a1 = kTau * float(i + 1) / float(segments);
      const Vec p0 = t.apply({center.x + std::cos(a0) * radius,
                              center.y + std::sin(a0) * radius, center.z});
      const Vec p1 = t.apply({center.x + std::cos(a1) * radius,
                              center.y + std::sin(a1) * radius, center.z});
      quadAlpha(p0, p1, c, c, rgb,
                {alpha * rimAlpha, alpha * rimAlpha, alpha, alpha}, emissive,
                true);
    }
  }

  // Camera-facing thick line segment (sketch strokes, beams, rain, strings).
  void line(Vec a, Vec b, float width, Color rgb, float alpha,
            bool emissive = true) {
    const Vec mid = (a + b) * .5f;
    const Vec side =
        normalized(cross(b - a, normalized(mid - eye, {0, 0, 1})), {0, 1, 0}) *
        (width * .5f);
    quad(a - side, b - side, b + side, a + side, rgb, alpha, emissive, true);
  }
  void lineFade(Vec a, Vec b, float width, Color rgb, float alphaA,
                float alphaB, bool emissive = true) {
    const Vec mid = (a + b) * .5f;
    const Vec side =
        normalized(cross(b - a, normalized(mid - eye, {0, 0, 1})), {0, 1, 0}) *
        (width * .5f);
    quadAlpha(a - side, b - side, b + side, a + side, rgb,
              {alphaA, alphaB, alphaB, alphaA}, emissive, true);
  }


  // ---- Beta3 primitives -------------------------------------------------
  // Emit a convex polygon (fan) oriented so its normal points away from
  // `center` (the solid's interior reference). Lets lathe/extrude/bevel
  // skip hand-winding; flipWinding is honoured for mirrored bases.
  void polyOutward(std::vector<Vec> pts, Vec center, Color rgb, float alpha,
                   bool emissive = false) {
    if (pts.size() < 3) return;
    if (pts.size() == 4) {
      quadOutward(pts[0], pts[1], pts[2], pts[3], center, rgb, alpha,
                  emissive);
      return;
    }
    Vec centroid{};
    for (const Vec& v : pts) centroid = centroid + v;
    centroid = centroid / float(pts.size());
    const Vec n = cross(pts[1] - pts[0], pts.back() - pts[0]);
    if (dot(n, centroid - center) < 0.f)
      std::reverse(pts.begin(), pts.end());
    if (flipWinding) std::reverse(pts.begin(), pts.end());
    for (size_t i = 1; i + 1 < pts.size(); ++i)
      tri(pts[0], pts[i], pts[i + 1], rgb, alpha, emissive);
  }
  void quadOutward(Vec a, Vec b, Vec c, Vec d, Vec center, Color rgb,
                   float alpha, bool emissive = false) {
    const Vec centroid = (a + b + c + d) * .25f;
    const bool flip = (dot(cross(b - a, d - a), centroid - center) < 0.f) !=
                      flipWinding;
    if (flip) quad(d, c, b, a, rgb, alpha, emissive);
    else quad(a, b, c, d, rgb, alpha, emissive);
  }
  // Vertex-gradient quad: colour+alpha interpolate from edge a-b to edge
  // d-c across `strips` sub-quads (the pipeline has per-corner alpha but
  // one RGB, so gradients are strip-subdivided). Double-sided.
  void gradQuad(Vec a, Vec b, Vec c, Vec d, Color colA, Color colB,
                float alphaA, float alphaB, int strips = 4,
                bool emissive = true) {
    strips = std::clamp(strips, 1, 16);
    for (int i = 0; i < strips; ++i) {
      const float u0 = float(i) / float(strips), u1 = float(i + 1) / strips;
      const Color col = blendColor(colA, colB, (u0 + u1) * .5f);
      quadAlpha(lerp(a, d, u0), lerp(b, c, u0), lerp(b, c, u1),
                lerp(a, d, u1), col,
                {alphaA + (alphaB - alphaA) * u0,
                 alphaA + (alphaB - alphaA) * u0,
                 alphaA + (alphaB - alphaA) * u1,
                 alphaA + (alphaB - alphaA) * u1},
                emissive, true);
    }
  }
  // Flat disc in the local XZ plane (floor discs, contact shadows).
  void discFlat(const Transform& t, Vec center, float radius, int segments,
                Color rgb, float alpha, float rimAlpha = 0.f,
                bool emissive = true) {
    segments = std::clamp(segments, 4, 72);
    const Vec c = t.apply(center);
    for (int i = 0; i < segments; ++i) {
      const float a0 = kTau * float(i) / float(segments);
      const float a1 = kTau * float(i + 1) / float(segments);
      const Vec p0 = t.apply({center.x + std::cos(a0) * radius, center.y,
                              center.z + std::sin(a0) * radius});
      const Vec p1 = t.apply({center.x + std::cos(a1) * radius, center.y,
                              center.z + std::sin(a1) * radius});
      quadAlpha(p0, p1, c, c, rgb,
                {alpha * rimAlpha, alpha * rimAlpha, alpha, alpha}, emissive,
                true);
    }
  }
  // Soft contact shadow disc grounding a hero model on the domain floor.
  void contactShadow(const Transform& t, Vec center, float radius,
                     int segments, float alpha) {
    discFlat(t, center, radius, segments, Color{.015f, .015f, .035f}, alpha,
             0.f, true);
  }
  // Chamfered box: inset faces + edge bevels + corner facets.
  void bevelBox(const Transform& t, Vec center, Vec size, float bevel,
                Color rgb, float alpha, bool emissive = false) {
    const Vec h{size.x * .5f, size.y * .5f, size.z * .5f};
    const float b = std::clamp(bevel, 0.f,
                               .45f * std::min({h.x, h.y, h.z}));
    if (b <= 1e-4f) { box(t, center, size, rgb, alpha, emissive); return; }
    const Vec wc = t.apply(center);
    auto P = [&](float x, float y, float z) {
      return t.apply({center.x + x, center.y + y, center.z + z});
    };
    const float ix = h.x - b, iy = h.y - b, iz = h.z - b;
    // 6 inset faces.
    polyOutward({P(h.x,-iy,-iz),P(h.x,iy,-iz),P(h.x,iy,iz),P(h.x,-iy,iz)}, wc, rgb, alpha, emissive);
    polyOutward({P(-h.x,-iy,-iz),P(-h.x,iy,-iz),P(-h.x,iy,iz),P(-h.x,-iy,iz)}, wc, rgb, alpha, emissive);
    polyOutward({P(-ix,h.y,-iz),P(ix,h.y,-iz),P(ix,h.y,iz),P(-ix,h.y,iz)}, wc, rgb, alpha, emissive);
    polyOutward({P(-ix,-h.y,-iz),P(ix,-h.y,-iz),P(ix,-h.y,iz),P(-ix,-h.y,iz)}, wc, rgb, alpha, emissive);
    polyOutward({P(-ix,-iy,h.z),P(ix,-iy,h.z),P(ix,iy,h.z),P(-ix,iy,h.z)}, wc, rgb, alpha, emissive);
    polyOutward({P(-ix,-iy,-h.z),P(ix,-iy,-h.z),P(ix,iy,-h.z),P(-ix,iy,-h.z)}, wc, rgb, alpha, emissive);
    // 12 edge bevels (4 per axis pair).
    for (float sy : {-1.f, 1.f}) for (float sz : {-1.f, 1.f})
      polyOutward({P(-ix,sy*h.y,sz*iz),P(ix,sy*h.y,sz*iz),P(ix,sy*iy,sz*h.z),P(-ix,sy*iy,sz*h.z)}, wc, rgb, alpha, emissive);
    for (float sx : {-1.f, 1.f}) for (float sz : {-1.f, 1.f})
      polyOutward({P(sx*h.x,-iy,sz*iz),P(sx*h.x,iy,sz*iz),P(sx*ix,iy,sz*h.z),P(sx*ix,-iy,sz*h.z)}, wc, rgb, alpha, emissive);
    for (float sx : {-1.f, 1.f}) for (float sy : {-1.f, 1.f})
      polyOutward({P(sx*h.x,sy*iy,-iz),P(sx*h.x,sy*iy,iz),P(sx*ix,sy*h.y,iz),P(sx*ix,sy*h.y,-iz)}, wc, rgb, alpha, emissive);
    // 8 corner facets.
    for (float sx : {-1.f, 1.f}) for (float sy : {-1.f, 1.f})
      for (float sz : {-1.f, 1.f})
        polyOutward({P(sx*h.x,sy*iy,sz*iz),P(sx*ix,sy*h.y,sz*iz),
                     P(sx*ix,sy*iy,sz*h.z)}, wc, rgb, alpha, emissive);
  }
  // Revolve a (radius, y) profile around the local Y axis (towers, legs,
  // candelabra, vases, hulls with non-uniform Transform scale). Profile
  // runs bottom to top; open ends with radius > 0 are capped.
  void lathe(const Transform& t, Vec center,
             const std::vector<std::array<float, 2>>& profile, int segments,
             Color rgb, float alpha, bool emissive = false,
             const Color* alt = nullptr, bool capped = true) {
    if (profile.size() < 2) return;
    segments = std::clamp(segments, 3, 48);
    auto P = [&](int seg, size_t ring) {
      const float a = kTau * float(seg) / float(segments);
      return t.apply({center.x + std::cos(a) * profile[ring][0],
                      center.y + profile[ring][1],
                      center.z + std::sin(a) * profile[ring][0]});
    };
    for (size_t r = 0; r + 1 < profile.size(); ++r) {
      const float yMid = center.y + (profile[r][1] + profile[r + 1][1]) * .5f;
      const Vec axis = t.apply({center.x, yMid, center.z});
      for (int i = 0; i < segments; ++i) {
        const Color c = (alt && ((r + size_t(i)) & 1)) ? *alt : rgb;
        quadOutward(P(i, r), P(i + 1, r), P(i + 1, r + 1), P(i, r + 1), axis,
                    c, alpha, emissive);
      }
    }
    for (int end = 0; capped && end < 2; ++end) {
      const size_t ring = end ? profile.size() - 1 : 0;
      if (profile[ring][0] <= .01f) continue;
      const Vec axis = t.apply({center.x, center.y + profile[ring][1],
                                center.z});
      const Vec inside = t.apply({center.x, center.y + profile[ring][1] +
                                  (end ? -1.f : 1.f), center.z});
      for (int i = 0; i < segments; ++i)
        polyOutward({P(i, ring), P(i + 1, ring), axis}, inside, rgb, alpha,
                    emissive);
    }
  }
  // Ear-clipping triangulation of a simple 2D polygon (indices out).
  static std::vector<std::array<int, 3>> earClip(
      const std::vector<std::array<float, 2>>& poly) {
    std::vector<std::array<int, 3>> tris;
    const int n = int(poly.size());
    if (n < 3) return tris;
    tris.reserve(size_t(n - 2));
    float area2 = 0;
    for (int i = 0; i < n; ++i) {
      const auto& a = poly[size_t(i)];
      const auto& b = poly[size_t((i + 1) % n)];
      area2 += a[0] * b[1] - b[0] * a[1];
    }
    std::vector<int> idx;
    idx.reserve(size_t(n));
    for (int i = 0; i < n; ++i) idx.push_back(area2 >= 0 ? i : n - 1 - i);
    auto cross2 = [&](int a, int b, int c) {
      const auto& A = poly[size_t(a)]; const auto& B = poly[size_t(b)];
      const auto& C = poly[size_t(c)];
      return (B[0]-A[0])*(C[1]-A[1]) - (B[1]-A[1])*(C[0]-A[0]);
    };
    auto inTri = [&](int p, int a, int b, int c) {
      return cross2(a, b, p) >= 0 && cross2(b, c, p) >= 0 &&
             cross2(c, a, p) >= 0;
    };
    int guard = n * n * 4;
    while (idx.size() > 3 && guard-- > 0) {
      bool clipped = false;
      for (size_t i = 0; i < idx.size(); ++i) {
        const int a = idx[(i + idx.size() - 1) % idx.size()];
        const int b = idx[i];
        const int c = idx[(i + 1) % idx.size()];
        if (cross2(a, b, c) <= 0) continue;  // reflex
        bool ear = true;
        for (int p : idx)
          if (p != a && p != b && p != c && inTri(p, a, b, c)) {
            ear = false; break;
          }
        if (!ear) continue;
        tris.push_back({a, b, c});
        idx.erase(idx.begin() + int(i));
        clipped = true;
        break;
      }
      if (!clipped) break;
    }
    if (idx.size() == 3) tris.push_back({idx[0], idx[1], idx[2]});
    if (tris.empty())  // degenerate fallback: fan
      for (int i = 1; i + 1 < n; ++i) tris.push_back({0, i, i + 1});
    return tris;
  }
  // Extrude a 2D XY polygon along local Z (horse silhouettes, hearts,
  // paper planes, shields), centred on `center`.
  void extrude(const Transform& t, Vec center,
               const std::vector<std::array<float, 2>>& poly, float depth,
               Color rgb, float alpha, bool emissive = false) {
    if (poly.size() < 3) return;
    const Vec wc = t.apply(center);
    auto P = [&](size_t i, float z) {
      return t.apply({center.x + poly[i][0], center.y + poly[i][1],
                      center.z + z});
    };
    const float hz = depth * .5f;
    for (size_t i = 0; i < poly.size(); ++i) {
      const size_t j = (i + 1) % poly.size();
      quadOutward(P(i, -hz), P(j, -hz), P(j, hz), P(i, hz), wc, rgb, alpha,
                  emissive);
    }
    for (const auto& tr : earClip(poly)) {
      polyOutward({P(size_t(tr[0]), hz), P(size_t(tr[1]), hz),
                   P(size_t(tr[2]), hz)}, wc, rgb, alpha, emissive);
      polyOutward({P(size_t(tr[0]), -hz), P(size_t(tr[1]), -hz),
                   P(size_t(tr[2]), -hz)}, wc, rgb, alpha, emissive);
    }
  }
  // Extrude a 2D XZ polygon (top-view outline) vertically (piano rim,
  // carpet, stage platforms), centred at height center.y.
  void extrudeXZ(const Transform& t, Vec center,
                 const std::vector<std::array<float, 2>>& poly, float height,
                 Color rgb, float alpha, bool emissive = false) {
    if (poly.size() < 3) return;
    const Vec wc = t.apply(center);
    auto P = [&](size_t i, float y) {
      return t.apply({center.x + poly[i][0], center.y + y,
                      center.z + poly[i][1]});
    };
    const float hy = height * .5f;
    for (size_t i = 0; i < poly.size(); ++i) {
      const size_t j = (i + 1) % poly.size();
      quadOutward(P(i, -hy), P(j, -hy), P(j, hy), P(i, hy), wc, rgb, alpha,
                  emissive);
    }
    for (const auto& tr : earClip(poly)) {
      polyOutward({P(size_t(tr[0]), hy), P(size_t(tr[1]), hy),
                   P(size_t(tr[2]), hy)}, wc, rgb, alpha, emissive);
      polyOutward({P(size_t(tr[0]), -hy), P(size_t(tr[1]), -hy),
                   P(size_t(tr[2]), -hy)}, wc, rgb, alpha, emissive);
    }
  }
  // Sphere with a real terminator: per-quad dot(normal, light) blends
  // dark->lit (moon phase via `phase`, planet day/night, disco facets
  // when alt is set). Dark side stays faintly visible, never black.
  void sphereTerminator(const Transform& t, Vec center, float radius,
                        int segments, int rings, Color lit, Color dark,
                        float alpha, float phase = 1.f,
                        const Color* alt = nullptr) {
    segments = std::clamp(segments, 4, 64);
    rings = std::clamp(rings, 2, 32);
    auto P = [&](int seg, int ring) {
      const float phi = kPi * float(ring) / float(rings);
      const float th = kTau * float(seg) / float(segments);
      const float sp = std::sin(phi);
      return t.apply({center.x + radius * sp * std::cos(th),
                      center.y + radius * std::cos(phi),
                      center.z + radius * sp * std::sin(th)});
    };
    auto N = [&](int seg, int ring) {  // unit normal at cell centre
      const float phi = kPi * (float(ring) + .5f) / float(rings);
      const float th = kTau * (float(seg) + .5f) / float(segments);
      const float sp = std::sin(phi);
      return t.applyDir({sp * std::cos(th), std::cos(phi),
                         sp * std::sin(th)});
    };
    for (int r = 0; r < rings; ++r)
      for (int s = 0; s < segments; ++s) {
        const float shade = terminatorShade(dot(N(s, r), lightDir), phase);
        Color base = (alt && ((r + s) & 1)) ? *alt : lit;
        const Color c = blendColor(dark, base, .12f + .88f * shade);
        const float a = alpha * (.45f + .55f * shade);
        if (r == 0)
          tri(P(s + 1, 1), P(s, 1), P(s, 0), c, a, true);
        else if (r == rings - 1)
          tri(P(s + 1, r), P(s, r), P(s, rings), c, a, true);
        else
          quad(P(s, r), P(s + 1, r), P(s + 1, r + 1), P(s, r + 1), c, a,
               true);
      }
  }
  // Silhouette outline: thick polyline through world points (sketch
  // strokes, rim glow, gate arches, constellation lines).
  void polyline(const std::vector<Vec>& pts, float width, Color rgb,
                float alpha, bool closed = false) {
    if (pts.size() < 2) return;
    const size_t n = closed ? pts.size() : pts.size() - 1;
    for (size_t i = 0; i < n; ++i)
      line(pts[i], pts[(i + 1) % pts.size()], width, rgb, alpha, true);
  }
  void outlineBox(const Transform& t, Vec center, Vec size, float width,
                  Color rgb, float alpha) {
    const Vec h{size.x * .5f, size.y * .5f, size.z * .5f};
    auto P = [&](float sx, float sy, float sz) {
      return t.apply({center.x + sx * h.x, center.y + sy * h.y,
                      center.z + sz * h.z});
    };
    const Vec c[8] = {P(-1,-1,-1),P(1,-1,-1),P(1,1,-1),P(-1,1,-1),
                      P(-1,-1,1),P(1,-1,1),P(1,1,1),P(-1,1,1)};
    static constexpr int kEdges[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},
        {5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
    for (const auto& e : kEdges) line(c[e[0]], c[e[1]], width, rgb, alpha);
  }

  // Grand piano (Beta3): curved-rim body/lid extruded from the top-view
  // outline, lathe legs, pedal lyre, candelabra, gold rim outline.
  // Local space: keyboard front faces -Z, lid hinges on +X, Y up. `size`
  // is the body length. White keys by tier: 18/26/36/52.
  void piano(const Transform& t, float size, Color body, Color trim,
             float alpha, int tier, float lidOpen /*0..1*/, float keyGlow) {
    const float w = size * 0.62f, d = size, h = size * 0.16f;
    const float legH = size * 0.42f;
    const float bodyY = legH + h * .5f;
    const Color gold = gradientColor(goldMaterial(), .75f);
    // Top-view outline (x, z): straight keyboard front, curved bentside
    // sweeping into the tail. `xoff`/`shrink` derive lid/soundboard.
    auto outline = [&](float xoff, float shrink) {
      std::vector<std::array<float, 2>> pts;
      pts.reserve(9);
      auto add = [&](float x, float z) {
        pts.push_back({xoff + x * shrink, z * shrink});
      };
      add(-w * .5f, -d * .5f);
      add(w * .5f, -d * .5f);
      add(w * .5f, -d * .08f);
      for (int i = 1; i <= 5; ++i) {  // quadratic bentside curve
        const float u = float(i) / 5.f;
        const float x = (1-u)*(1-u)*w*.5f + 2*(1-u)*u*w*.52f + u*u*(-w*.08f);
        const float z = (1-u)*(1-u)*(-d*.08f) + 2*(1-u)*u*(d*.38f) +
                        u*u*(d*.5f);
        add(x, z);
      }
      add(-w * .5f, d * .30f);
      return pts;
    };
    extrudeXZ(t, {0, bodyY, 0}, outline(0, 1.f), h, body, alpha);
    // Keyboard shelf + keys at the -Z front (before lid/legs so the
    // keyboard is never starved at low tier).
    const float keyY = bodyY - h * .1f, keyZ = -d * .5f - size * .07f;
    box(t, {0, keyY - h * .18f, keyZ}, {w * .92f, h * .3f, size * .16f}, body,
        alpha);
    const int whites = segmentsFor(tier, 18, 26, 36, 52);
    const float kw = w * .86f / float(whites);
    auto keyPanels = [&](float x, float y, float z, float keyW, float keyH,
                         float keyD, Color col) {
      const float x0 = x - keyW * .5f, x1 = x + keyW * .5f;
      const float zf = z - keyD * .5f, zb = z + keyD * .5f;
      quad(t.apply({x0, y + keyH * .5f, zb}), t.apply({x1, y + keyH * .5f, zb}),
           t.apply({x1, y + keyH * .5f, zf}), t.apply({x0, y + keyH * .5f, zf}),
           col, alpha, true, true);  // top
      quad(t.apply({x1, y - keyH * .5f, zf}), t.apply({x0, y - keyH * .5f, zf}),
           t.apply({x0, y + keyH * .5f, zf}), t.apply({x1, y + keyH * .5f, zf}),
           scaleColor(col, .82f), alpha, true, true);  // front
    };
    for (int i = 0; i < whites; ++i) {
      const float x = -w * .43f + kw * (float(i) + .5f);
      const float glow = keyGlow * (0.35f + 0.65f * hash01(uint32_t(i * 37 + 11)));
      const Color key = blendColor(Color{0.96f, 0.95f, 0.92f}, trim,
                                   std::clamp(glow, 0.f, 1.f));
      keyPanels(x, keyY, keyZ, kw * .88f, h * .16f, size * .13f, key);
      const int step = i % 7;  // black keys, skipping E-F / B-C gaps
      if (i + 1 < whites && step != 2 && step != 6)
        keyPanels(x + kw * .5f, keyY + h * .16f, keyZ - size * .025f,
                  kw * .5f, h * .2f, size * .08f, Color{0.05f, 0.05f, 0.07f});
    }
    // Gold fallboard strip + sheet-music gradient panel.
    box(t, {0, keyY + h * .52f, keyZ + size * .10f},
        {w * .88f, h * .10f, size * .02f}, gold, alpha, true);
    {
      const Transform desk = t.translated({0, bodyY + h * .95f, -d * .34f});
      const Vec a = desk.apply({-w*.26f, -size*.10f, 0});
      const Vec b = desk.apply({w*.26f, -size*.10f, 0});
      const Vec cc = desk.apply({w*.26f, size*.10f, 0});
      const Vec dd = desk.apply({-w*.26f, size*.10f, 0});
      gradQuad(a, b, cc, dd, trim, Color{.97f,.95f,.90f}, alpha * .55f,
               alpha * .95f, 3, true);
      if (tier >= 2)
        outlineBox(desk, {0, 0, 0}, {w * .54f, size * .22f, h * .06f},
                   size * .012f, gold, alpha * .8f);
    }
    // Lid: same curved outline, hinged along the +X edge, gold rim line.
    {
      Transform lid = t.translated({w * .5f, bodyY + h * .62f, 0});
      lid.roll = -lidOpen * 0.85f;
      const auto lidOutline = outline(-w * .5f, .99f);
      extrudeXZ(lid, {0, 0, 0}, lidOutline, h * .12f, body, alpha);
      std::vector<Vec> rim;
      rim.reserve(lidOutline.size());
      for (const auto& pt : lidOutline)
        rim.push_back(lid.apply({pt[0], h * .08f, pt[1]}));
      if (tier >= 1) polyline(rim, size * .014f, gold, alpha * .85f, true);
      // Prop stick from soundboard to raised lid.
      Transform prop = t.translated({w * .18f, bodyY + h * .6f, d * .05f});
      prop.roll = -lidOpen * .55f;
      box(prop, {0, size * .16f, 0}, {size * .025f, size * .34f, size * .025f},
          gold, alpha, true);
    }
    // Soundboard + strings under the open lid.
    if (tier >= 1)
      extrudeXZ(t, {0, bodyY + h * .56f, d * .03f}, outline(0, .92f),
                h * .14f, blendColor(trim, gold, .35f), alpha);
    if (tier >= 1) {
      const int strings = segmentsFor(tier, 0, 6, 9, 13);
      for (int i = 0; i < strings; ++i) {
        const float x = -w * .34f + w * .68f * float(i) /
                                       float(std::max(1, strings - 1));
        line(t.apply({x, bodyY + h * .66f, -d * .30f}),
             t.apply({x * .55f, bodyY + h * .66f, d * .36f}),
             size * .008f, gold, alpha * (.45f + .4f * keyGlow), true);
      }
    }
    // Lathe-turned legs (tapered profile with a collar).
    const int legSeg = segmentsFor(tier, 5, 6, 8, 10);
    const float lr = size * .045f;
    const std::vector<std::array<float, 2>> legProfile =
        tier == 0 ? std::vector<std::array<float, 2>>{
                        {lr * 1.1f, 0}, {lr * .65f, legH * .5f},
                        {lr * 1.05f, legH}}
                  : std::vector<std::array<float, 2>>{
                        {lr * 1.15f, 0}, {lr * .62f, legH * .18f},
                        {lr * .95f, legH * .45f}, {lr * .60f, legH * .80f},
                        {lr * 1.05f, legH}};
    const float lx = w * .4f, lz = d * .4f;
    for (Vec leg : {Vec{-lx, 0, -lz}, Vec{lx, 0, -lz}, Vec{lx * .7f, 0, lz}})
      lathe(t, leg, legProfile, legSeg, body, alpha);
    // Pedal lyre: twin lathe posts, base, three brass pedals.
    for (float sx : {-1.f, 1.f}) if (tier >= 1)
      lathe(t, {sx * size * .055f, legH * .08f, -d * .18f},
            {{lr * .7f, 0}, {lr * .45f, legH * .30f}, {lr * .7f, legH * .55f}},
            legSeg, trim, alpha);
    box(t, {0, legH * .10f, -d * .20f},
        {size * .17f, legH * .10f, size * .10f}, body, alpha);
    for (int i = -1; i <= 1; ++i)
      box(t, {float(i) * size * .055f, legH * .10f, -d * .27f},
          {size * .035f, size * .02f, size * .09f}, gold, alpha, true);
    // Candelabra on the tail: lathe stem, three arms, flame tips.
    if (tier >= 1) {
      const Vec base{-w * .30f, bodyY + h * .62f, d * .30f};
      lathe(t, base, {{lr * 1.2f, 0}, {lr * .5f, size * .10f},
                      {lr * .8f, size * .16f}, {lr * .45f, size * .24f}},
            legSeg, gold, alpha, true);
      for (int i = -1; i <= 1; ++i) {
        const Vec tip{base.x + float(i) * size * .11f,
                      base.y + size * (.30f - std::abs(float(i)) * .045f),
                      base.z};
        line(t.apply({base.x, base.y + size * .20f, base.z}),
             t.apply(tip), size * .012f, gold, alpha, true);
        box(t, {tip.x, tip.y + size * .035f, tip.z},
            {size * .028f, size * .07f, size * .028f},
            Color{1.f, .85f, .45f}, alpha, true);
      }
    }
    if (tier >= 1)
      contactShadow(t, {0, .03f, 0}, w * .78f, segmentsFor(tier, 10, 14, 18, 24),
                    alpha * .38f);
  }

  // ---- Beta8 planet primitive (Beta9 detail + fracture) ---------------
  // Per-cell coloured planet surface (or cloud shell when `clouds`).
  // Continents/oceans come from seeded 3D value-noise fbm evaluated on
  // the LOCAL unit direction, so spinning/tilting the Transform (yaw =
  // spin, roll/pitch = pole tilt) carries the geography with it; two
  // planets get separate rotation/poles from separate transforms/seeds.
  // Terminator uses Builder::lightDir against the world normal; city
  // lights speckle land on the night side; lava cracks glow on the
  // hemisphere facing `impactDir` (world, toward the collision point)
  // scaled by `impact` 0..1. Every cell is one quad/tri (segmented, so
  // per-corner lyric protection in the caller stays fine-grained) and
  // backfaces are culled, so emitted ~= segments*rings/2.
  //
  // Beta9 detail (all per-cell, no extra quads; `detail`=0 restores the
  // Beta8 surface colouring): beach + patchy foam straddling sea level,
  // shallow-water tint, desert-vs-forest from moisture x latitude,
  // rock + mountain snow by elevation (`snowLine`), a dusk band on the
  // terminator, fresnel limb brightening toward Builder::eye, and a
  // scorched cap with a white-hot emissive core toward `impactDir`
  // (driven by max(impact, fracture), so a pre-impact planet with both
  // at 0 is unscorched). Alpha behaviour and backface culling are
  // unchanged from Beta8.
  //
  // Beta9 fracture (`fracture` 0..1, default 0 = Beta8 geometry): cells
  // facing `impactDir` are deterministically hash-skipped with
  // p = fracture * 0.55 * facing^1.5 (facing = clamped dot(normal,
  // impactDir); cloud shells use 0.30 instead of 0.55 and never offset),
  // so ~11% * fracture of all surface cells are dropped in expectation
  // (~55% at the impact point itself, none on the far hemisphere) and
  // the emitted count stays predictable. Surviving surface cells are
  // inset toward their centroid and lifted/sunk radially, both scaled
  // by fracture * facing^2, opening literal cracks between plates. The
  // hash is keyed on (seed, ring, segment), i.e. on local geography, so
  // holes travel with the spinning surface and deepen only while a cell
  // faces the impact.
  struct PlanetSpec {
    Color ocean{.10f,.35f,.85f}, oceanDeep{.03f,.10f,.38f};
    Color land{.20f,.65f,.35f}, landHi{.85f,.75f,.45f};
    Color ice{.92f,.97f,1.f}, night{.04f,.05f,.12f};
    Color city{1.f,.82f,.45f}, lava{1.f,.38f,.08f};
    Color cloud{1.f,1.f,1.f};
    float alpha = 1.f;
    uint32_t seed = 1;
    float seaLevel = 0.f;      // -1..1, higher = less land
    float impact = 0.f;        // 0..1 lava-crack strength
    Vec impactDir{0, 0, 1};    // world dir toward collision point
    bool clouds = false;       // cloud shell: noise alpha, no surface
    float cloudCover = 0.52f;  // noise threshold 0..1
    // Beta9 fields (appended; existing callers compile unchanged).
    float fracture = 0.f;      // 0..1 impact fracture (skip/offset cells)
    float detail = 1.f;        // 0..1 Beta9 biome/dusk/fresnel strength
    float moisture = 0.f;      // -1..1 climate bias: +forest, -desert
    float snowLine = 0.62f;    // 0..1 normalised elevation of mtn snow
    float fresnel = 0.55f;     // 0..1 limb-brightening strength
    Color dusk{1.f,.45f,.18f};   // terminator band tint
    Color scorch{.05f,.03f,.03f};  // burnt cap toward impactDir
  };
  static float planetNoise(Vec p, uint32_t seed) {
    auto lat = [&](int x, int y, int z) {
      uint32_t h = seed + uint32_t(x) * 374761393u +
                         uint32_t(y) * 668265263u +
                         uint32_t(z) * 2246822519u;
      return hash01(h);
    };
    const int xi = int(std::floor(p.x)), yi = int(std::floor(p.y)),
              zi = int(std::floor(p.z));
    auto sm = [](float u) { return u * u * (3.f - 2.f * u); };
    const float fx = sm(p.x - float(xi)), fy = sm(p.y - float(yi)),
                fz = sm(p.z - float(zi));
    float v = 0;
    for (int dz = 0; dz <= 1; ++dz)
      for (int dy = 0; dy <= 1; ++dy)
        for (int dx = 0; dx <= 1; ++dx)
          v += lat(xi + dx, yi + dy, zi + dz) *
               (dx ? fx : 1.f - fx) * (dy ? fy : 1.f - fy) *
               (dz ? fz : 1.f - fz);
    return v;
  }

  static float planetFbm(Vec d, uint32_t seed, float freq) {
    float v = 0, amp = .55f, f = freq;
    for (int o = 0; o < 4; ++o) {
      v += amp * planetNoise(d * f + Vec{float(seed % 17) * 3.1f,
                                         float(seed % 29) * 1.7f,
                                         float(seed % 13) * 2.3f},
                             seed + uint32_t(o * 101));
      amp *= .55f; f *= 2.13f;
    }
    return v;  // ~0..1.15, mean ~0.57
  }
  void planetSphere(const Transform& t, Vec center, float radius,
                    int segments, int rings, const PlanetSpec& spec) {
    segments = std::clamp(segments, 6, 72);
    rings = std::clamp(rings, 4, 36);
    const Vec impactDir = normalized(spec.impactDir, {0, 0, 1});
    const float detail = std::clamp(spec.detail, 0.f, 1.f);
    const float fracture = std::clamp(spec.fracture, 0.f, 1.f);
    const float impactU = std::clamp(spec.impact, 0.f, 1.f);
    // Scorch/core/cracks follow whichever of impact/fracture is larger,
    // so setting fracture alone (no lava phase yet) still burns the cap.
    const float scorchU0 = std::max(impactU, fracture);
    const float snowLine = std::clamp(spec.snowLine, 0.f, 1.f);
    const float fresnelU = std::clamp(spec.fresnel, 0.f, 1.f) * detail;
    // Fresnel view direction from Builder::eye (camera); skipped when
    // the eye coincides with the planet centre (unset/default eye).
    const Vec toEyeVec = eye - t.apply(center);
    const bool hasEye = length2(toEyeVec) > 1e-6f;
    const Vec toEye = hasEye ? normalized(toEyeVec) : Vec{0, 0, 1};
    auto smooth = [](float e0, float e1, float x) {
      const float u = std::clamp((x - e0) / (e1 - e0), 0.f, 1.f);
      return u * u * (3.f - 2.f * u);
    };
    auto dirAt = [&](int seg, int ring) {
      const float phi = kPi * float(ring) / float(rings);
      const float th = kTau * float(seg) / float(segments);
      const float sp = std::sin(phi);
      return Vec{sp * std::cos(th), std::cos(phi), sp * std::sin(th)};
    };
    auto P = [&](int seg, int ring) {
      const Vec d = dirAt(seg, ring);
      return t.apply({center.x + radius * d.x, center.y + radius * d.y,
                      center.z + radius * d.z});
    };
    for (int r = 0; r < rings; ++r)
      for (int s = 0; s < segments; ++s) {
        // Cell-centre local direction (geography) + world normal.
        const float phi = kPi * (float(r) + .5f) / float(rings);
        const float th = kTau * (float(s) + .5f) / float(segments);
        const float sp = std::sin(phi);
        const Vec d{sp * std::cos(th), std::cos(phi), sp * std::sin(th)};
        const Vec n = t.applyDir(d);
        const float ndotl = dot(n, lightDir);
        const float shade = terminatorShade(ndotl);
        const float facing = std::clamp(dot(n, impactDir), 0.f, 1.f);
        // Beta9 fracture: deterministic skip, then plate offset below.
        float liftU = 0.f, plateHash = 0.f, plateHash2 = 0.f;
        if (fracture > .001f && facing > 0.f) {
          const float pSkip = fracture * (spec.clouds ? .30f : .55f) *
                              facing * std::sqrt(facing);
          const float hSkip = hash01(
              ((spec.seed * 2654435761u) ^ 0x85ebca6bu) +
              uint32_t(r) * 40503u + uint32_t(s) * 65599u);
          if (hSkip < pSkip) continue;
          if (!spec.clouds) {
            liftU = fracture * facing * facing;
            plateHash = hash01(((spec.seed * 2246822519u) ^ 0xc2b2ae35u) +
                               uint32_t(r) * 668265263u +
                               uint32_t(s) * 374761393u);
            plateHash2 = hash01(((spec.seed * 3266489917u) ^ 0x27d4eb2fu) +
                                uint32_t(r) * 2246822519u +
                                uint32_t(s) * 668265263u);
          }
        }
        // Dusk band hugging the terminator (both shells).
        float duskU = std::clamp(1.f - std::abs(ndotl) / .30f, 0.f, 1.f);
        duskU *= duskU * detail;
        // Fresnel limb: brightens toward the silhouette as seen by eye.
        float fres = 0.f;
        if (hasEye && fresnelU > 0.f) {
          const float v = 1.f - std::max(dot(n, toEye), 0.f);
          fres = std::clamp(v * v * v * fresnelU * (.20f + .80f * shade),
                            0.f, .65f);
        }
        Color col; float a = spec.alpha;
        if (spec.clouds) {
          const float cov = planetFbm(d, spec.seed, 3.4f) +
                            .18f * planetFbm(d, spec.seed + 7, 8.f);
          const float u = std::clamp(
              (cov - spec.cloudCover) / .30f, 0.f, 1.f);
          if (u <= .02f) continue;
          col = blendColor(spec.night, spec.cloud, .18f + .82f * shade);
          col = blendColor(col, spec.dusk, duskU * .30f);
          col = blendColor(col, blendColor(spec.cloud, spec.ice, .4f),
                           fres);
          // Impact-facing clouds scorch, then catch lava light.
          col = blendColor(col, spec.scorch,
                           scorchU0 * facing * facing * facing * .35f);
          col = blendColor(col, spec.lava,
                           impactU * facing * facing * .45f);
          a *= u * (.35f + .65f * shade + .35f * impactU * facing);
        } else {
          const float elev = planetFbm(d, spec.seed, 2.6f);
          const float moist = planetFbm(d, spec.seed + 31, 4.2f);
          const float sea = .57f + spec.seaLevel * .18f;
          const bool isLand = elev > sea;
          // Normalised moisture 0..1 with the caller's climate bias.
          const float mn = std::clamp(
              (moist - .30f) / .55f +
                  std::clamp(spec.moisture, -1.f, 1.f) * .35f,
              0.f, 1.f);
          const float latAbs = std::abs(d.y);  // 0 equator, 1 pole
          Color base;
          if (isLand) {
            const float hgt = std::clamp((elev - sea) / .30f, 0.f, 1.f);
            base = blendColor(spec.land, spec.landHi,
                              std::clamp(hgt * .8f + moist * .35f, 0.f, 1.f));
            if (detail > 0.f) {
              // Forest: wet, low/mid latitude, not yet rocky.
              const float forestU = smooth(.52f, .85f, mn) *
                                    (1.f - latAbs * .55f) *
                                    (1.f - smooth(.35f, .75f, hgt));
              const Color forestCol = blendColor(
                  scaleColor(spec.land, .55f), Color{.04f, .32f, .16f},
                  .45f);
              base = blendColor(base, forestCol, forestU * .75f * detail);
              // Desert: dry, peaking in the subtropical band (~lat .38),
              // fading into high rock.
              const float band =
                  std::clamp(1.f - std::abs(latAbs - .38f) / .42f, 0.f, 1.f);
              const float desertU = (1.f - smooth(.18f, .55f, mn)) *
                                    (.25f + .75f * band * band) *
                                    (1.f - smooth(.55f, .90f, hgt));
              const Color desertCol =
                  blendColor(spec.landHi, Color{.93f, .71f, .38f}, .50f);
              base = blendColor(base, desertCol, desertU * .80f * detail);
              // Bare rock, then mountain snow above the snow line
              // (line drops toward the poles and in wet climates).
              const float rockU = smooth(.52f, .85f, hgt);
              base = blendColor(
                  base,
                  blendColor(spec.landHi, Color{.42f, .42f, .46f}, .55f),
                  rockU * .65f * detail);
              const float snowU =
                  smooth(snowLine, snowLine + .22f,
                         hgt + latAbs * .16f + (mn - .5f) * .06f) * detail;
              base = blendColor(base, spec.ice, snowU * .92f);
              // Beach: pale sand in the first step above sea level.
              const float beachU =
                  std::clamp(1.f - (elev - sea) / .035f, 0.f, 1.f);
              if (beachU > 0.f)
                base = blendColor(
                    base, blendColor(spec.landHi, Color{1, 1, 1}, .38f),
                    beachU * .85f * detail * (1.f - snowU));
            }
          } else {
            const float depth =
                std::clamp((sea - elev) / .34f, 0.f, 1.f);
            base = blendColor(spec.ocean, spec.oceanDeep, depth);
            if (detail > 0.f) {
              // Shallow shelf water brightening toward the coast.
              const float shallowU =
                  std::clamp(1.f - depth * 3.2f, 0.f, 1.f);
              const Color shallowCol = blendColor(
                  blendColor(spec.ocean, Color{.22f, .85f, .78f}, .35f),
                  spec.ice, .28f);
              base = blendColor(base, shallowCol,
                                shallowU * .75f * detail);
              // Patchy surf foam in the last step below sea level.
              const float foamNear =
                  std::clamp(1.f - (sea - elev) / .020f, 0.f, 1.f);
              if (foamNear > 0.f) {
                const float foamN = planetFbm(d, spec.seed + 53, 14.f);
                const float foamU =
                    foamNear * smooth(.48f, .72f, foamN);
                base = blendColor(
                    base, blendColor(spec.ice, Color{1, 1, 1}, .5f),
                    foamU * .85f * detail);
              }
            }
          }
          // Polar ice caps with a noisy edge (local poles).
          const float iceU = std::clamp(
              (std::abs(d.y) + (moist - .57f) * .22f - .78f) / .14f,
              0.f, 1.f);
          base = blendColor(base, spec.ice, iceU);
          col = blendColor(spec.night, base, .10f + .90f * shade);
          col = blendColor(col, spec.dusk, duskU * .38f);
          col = blendColor(
              col, blendColor(spec.ocean, spec.ice, .55f), fres);
          // Scorched cap toward the impact (melts ice, kills cities).
          const float scorchU = scorchU0 * facing * facing * facing;
          if (scorchU > .001f)
            col = blendColor(col, spec.scorch, scorchU * .88f);
          // City lights: land only, night side, sparse hash speckle.
          if (isLand && iceU < .5f && shade < .45f) {
            const float spark = hash01(spec.seed * 131u +
                                       uint32_t(r * 977 + s * 57));
            if (spark > .72f)
              col = blendColor(col, spec.city,
                               (1.f - shade / .45f) * (1.f - scorchU) *
                                   std::clamp((spark - .72f) * 3.f, 0.f, 1.f));
          }
          // Lava cracks facing the impact: thin fbm contour lines, plus
          // a white-hot emissive core at the impact point itself.
          if (scorchU0 > .01f && facing > .20f) {
            const float crackN = planetFbm(d, spec.seed + 77, 7.5f);
            const float lineU = std::clamp(
                1.f - std::abs(crackN - .57f) / .045f, 0.f, 1.f);
            const float glowU = std::clamp(
                1.f - std::abs(crackN - .57f) / .16f, 0.f, 1.f);
            col = blendColor(col, scaleColor(spec.lava, .55f),
                             scorchU0 * facing * glowU * .55f);
            col = blendColor(col, spec.lava,
                             scorchU0 * facing * facing * lineU);
            const float coreU = scorchU0 * smooth(.70f, .97f, facing) *
                                (.30f + .70f * std::max(glowU, lineU));
            col = blendColor(
                col, blendColor(spec.lava, Color{1, 1, 1}, .50f),
                std::clamp(coreU, 0.f, 1.f) * .90f);
          }
          a *= .92f + .08f * shade;
        }
        std::array<Vec, 4> pts;
        int npts;
        if (r == 0) {
          pts = {P(s + 1, 1), P(s, 1), P(s, 0), P(s, 0)};
          npts = 3;
        } else if (r == rings - 1) {
          pts = {P(s + 1, r), P(s, r), P(s, rings), P(s, rings)};
          npts = 3;
        } else {
          pts = {P(s, r), P(s + 1, r), P(s + 1, r + 1), P(s, r + 1)};
          npts = 4;
        }
        if (liftU > .001f) {
          // Fractured plate: inset toward its centroid (opens the crack
          // seam against unshifted neighbours) and lift/sink radially
          // along the world normal. Winding/alpha untouched.
          Vec centroid{};
          for (int i = 0; i < npts; ++i)
            centroid = centroid + pts[size_t(i)];
          centroid = centroid / float(npts);
          const float inset = .22f * liftU * (.4f + .6f * plateHash2);
          const float delta =
              radius * liftU *
              (plateHash < .28f ? -(.015f + .045f * plateHash2)
                                : (.020f + .070f * plateHash2));
          for (int i = 0; i < npts; ++i)
            pts[size_t(i)] =
                lerp(pts[size_t(i)], centroid, inset) + n * delta;
        }
        if (npts == 3)
          tri(pts[0], pts[1], pts[2], col, a, true);
        else
          quad(pts[0], pts[1], pts[2], pts[3], col, a, true);
      }
  }
  // Segmented two-colour atmosphere rim around a planet silhouette:
  // `bands` concentric strips facing the eye, colour split by which
  // side of `splitAxis` each segment sits on (two universes tinting
  // opposite limbs), alpha fading outward. One quad per segment/band.
  void atmosphereRim(Vec center, float radius, int segments, int bands,
                     Color colA, Color colB, Vec splitAxis, float alpha) {
    segments = std::clamp(segments, 8, 96);
    bands = std::clamp(bands, 1, 4);
    const Vec view = normalized(center - eye, {0, 0, 1});
    const Vec u = normalized(cross(view, Vec{0, 1, 0}), {1, 0, 0});
    const Vec v = cross(u, view);
    const Vec split = normalized(splitAxis, u);
    for (int band = 0; band < bands; ++band) {
      const float r0 = radius * (1.f + .035f * float(band));
      const float r1 = radius * (1.f + .035f * float(band + 1) +
                                 .05f * float(band));
      const float a0 = alpha * (1.f - .55f * float(band) / float(bands));
      const float a1 = alpha * (1.f - .55f * float(band + 1) /
                                        float(bands)) * .35f;
      for (int i = 0; i < segments; ++i) {
        const float t0 = kTau * float(i) / float(segments);
        const float t1 = kTau * float(i + 1) / float(segments);
        auto Pt = [&](float th, float rr) {
          return center + (u * std::cos(th) + v * std::sin(th)) * rr;
        };
        const Vec mid = u * std::cos((t0 + t1) * .5f) +
                        v * std::sin((t0 + t1) * .5f);
        const Color col = dot(mid, split) < 0.f ? colA : colB;
        quadAlpha(Pt(t0, r0), Pt(t1, r0), Pt(t1, r1), Pt(t0, r1), col,
                  {a0, a0, a1, a1}, true, true);
      }
    }
  }

  static float hash01(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return float(x & 0xffffffU) / 16777216.f;
  }

  // Sort far-to-near and emit. Returns quads emitted. Builder is reusable
  // after clear(); sorting is stable enough for alpha compositing (exact
  // ties keep insertion order via stable_sort).
  int flush(const EmitFn& emit) {
    std::stable_sort(quads.begin(), quads.end(),
                     [](const Quad& a, const Quad& b) {
                       return a.depth2 > b.depth2;
                     });
    int n = 0;
    if (emit)
      for (const Quad& q : quads) { emit(q.p, q.rgb, q.alpha); ++n; }
    return n;
  }
  void clear() { quads.clear(); dropped = 0; }
};

}  // namespace lyra_lowpoly
