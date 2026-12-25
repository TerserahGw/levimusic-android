#pragma once
// Aurelis Lyra 1.9.9 Beta1: low-poly quad-soup geometry for Special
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

struct Quad {
  std::array<Vec, 4> p{};
  Color rgb{1, 1, 1};
  std::array<float, 4> alpha{1, 1, 1, 1};
  float depth2 = 0;  // squared distance centroid->eye, set by Builder
};

using EmitFn = std::function<void(const std::array<Vec, 4>&, Color,
                                  const std::array<float, 4>&)>;

// Quad caps mirror AmbientEnvironment.hpp curtainPlan caps (300/900/1600/
// 3600 for tiers 0..3). A special scene reserves 70% so HUD/lyric-protection
// and diagnostic quads keep headroom even while other environments are
// force-suppressed; the parent may pass a smaller explicit budget when
// sharing the frame (e.g. during a crossfade render both scenes with half).
inline constexpr std::array<int, 4> kQuadCaps{300, 900, 1600, 3600};
inline int quadCap(int tier) { return kQuadCaps[size_t(std::clamp(tier, 0, 3))]; }
inline int sceneQuadBudget(int tier) { return quadCap(tier) * 7 / 10; }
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
    quads.reserve(size_t(std::min(budget, 2600)));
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

  // Grand piano: body, open lid, keyboard with beat-lit keys, legs, pedals.
  // Local space: keyboard front faces -Z, lid hinges on +X, Y up. `size` is
  // the body length; width/depth derive from it. Key count scales by tier.
  void piano(const Transform& t, float size, Color body, Color trim,
             float alpha, int tier, float lidOpen /*0..1*/, float keyGlow) {
    const float w = size * 0.62f, d = size, h = size * 0.16f;
    const float legH = size * 0.42f;
    const float bodyY = legH + h * .5f;
    box(t, {0, bodyY, 0}, {w, h, d}, body, alpha);
    box(t, {0, bodyY + h * .55f, d * .06f}, {w * .94f, h * .18f, d * .9f},
        trim, alpha);  // soundboard rim
    // Lid: thin slab hinged along the +X edge, lifted by lidOpen.
    {
      Transform lid = t.translated({w * .5f, bodyY + h * .62f, d * .04f});
      lid.roll = -lidOpen * 0.85f;
      box(lid, {-w * .47f, 0, 0}, {w * .94f, h * .12f, d * .88f}, body, alpha);
    }
    // Keyboard shelf + keys at the -Z front.
    const float keyY = bodyY - h * .1f, keyZ = -d * .5f - size * .07f;
    box(t, {0, keyY - h * .18f, keyZ}, {w * .92f, h * .3f, size * .16f}, body,
        alpha);
    const int whites = segmentsFor(tier, 7, 10, 14, 18);
    const float kw = w * .86f / float(whites);
    for (int i = 0; i < whites; ++i) {
      const float x = -w * .43f + kw * (float(i) + .5f);
      const float glow = keyGlow * (0.35f + 0.65f * hash01(uint32_t(i * 37 + 11)));
      const Color key = blendColor(Color{0.96f, 0.95f, 0.92f}, trim,
                                   std::clamp(glow, 0.f, 1.f));
      box(t, {x, keyY, keyZ}, {kw * .88f, h * .16f, size * .13f}, key, alpha,
          glow > 0.05f);
      // Black key between whites, skipping the E-F / B-C gaps (pattern of 7).
      const int step = i % 7;
      if (i + 1 < whites && step != 2 && step != 6)
        box(t, {x + kw * .5f, keyY + h * .16f, keyZ - size * .025f},
            {kw * .5f, h * .2f, size * .08f}, Color{0.05f, 0.05f, 0.07f},
            alpha);
    }
    // Beta2 luxury: second (upper) key layer set back + raised, gold
    // fallboard strip and lid prop stick. Cheap boxes, tier-gated count.
    {
      const int upper = segmentsFor(tier, 5, 8, 11, 14);
      const float uw = w * .80f / float(upper);
      for (int i = 0; i < upper; ++i) {
        const float x = -w * .40f + uw * (float(i) + .5f);
        const float glow =
            keyGlow * (0.3f + 0.7f * hash01(uint32_t(i * 53 + 7)));
        box(t, {x, keyY + h * .34f, keyZ + size * .055f},
            {uw * .82f, h * .13f, size * .085f},
            blendColor(Color{0.90f, 0.88f, 0.82f}, trim,
                       std::clamp(glow, 0.f, 1.f)),
            alpha, glow > 0.05f);
      }
      const Color gold{1.f, .78f, .30f};
      box(t, {0, keyY + h * .52f, keyZ + size * .10f},
          {w * .88f, h * .10f, size * .02f}, gold, alpha, true);
      // Lid prop stick from soundboard to raised lid.
      Transform prop = t.translated({w * .18f, bodyY + h * .6f, d * .05f});
      prop.roll = -lidOpen * .55f;
      box(prop, {0, size * .16f, 0}, {size * .025f, size * .34f, size * .025f},
          gold, alpha, true);
    }
    // Music desk + three legs + pedal lyre.
    box(t, {0, bodyY + h * .9f, -d * .34f}, {w * .5f, size * .2f, h * .1f},
        trim, alpha);
    const float lx = w * .4f, lz = d * .4f;
    for (Vec leg : {Vec{-lx, legH * .5f, -lz}, Vec{lx, legH * .5f, -lz},
                    Vec{lx * .7f, legH * .5f, lz}})
      box(t, leg, {size * .07f, legH, size * .07f}, body, alpha);
    box(t, {0, legH * .32f, -d * .18f}, {size * .16f, legH * .6f, size * .05f},
        trim, alpha);
    // Three brass pedals on the lyre base.
    for (int i = -1; i <= 1; ++i)
      box(t, {float(i) * size * .055f, legH * .10f, -d * .22f},
          {size * .035f, size * .02f, size * .09f},
          Color{1.f, .78f, .30f}, alpha, true);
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
