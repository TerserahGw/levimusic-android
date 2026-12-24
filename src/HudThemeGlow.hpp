#pragma once
// Beta13: per-theme HUD accent-glow strength. Quality-independent: the
// multiplier applies whenever a HUD glow pass runs (today the Beta12
// Ultra passes in LeviMusic.cpp), so Minimal is glow-free at every
// quality, not just below Ultra. Only the themes whose identity is
// built on glow (Glass / Neon / Sunset) get (near-)full strength;
// Classic / Vinyl / Lyrics / Bar stay subdued.
#include <algorithm>
#include <array>
namespace lm_hud {
// hudTheme: 0 Classic / 1 Minimal / 2 Glass / 3 Vinyl / 4 Lyrics /
//           5 Bar / 6 Neon / 7 Sunset
inline constexpr std::array<float,8> themeGlowStrength{
    0.30f, // Classic: subdued
    0.00f, // Minimal: exactly no glow, at any quality
    0.85f, // Glass
    0.25f, // Vinyl: subdued
    0.25f, // Lyrics: subdued
    0.30f, // Bar: subdued
    1.00f, // Neon: full
    0.90f, // Sunset
};
inline float glowStrength(int hudTheme){
    return themeGlowStrength[size_t(std::clamp(hudTheme,0,7))];
}
} // namespace lm_hud
