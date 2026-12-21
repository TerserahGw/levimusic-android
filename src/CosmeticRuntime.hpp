#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

namespace lyra_cosmetic {

struct Spec {
    std::string_view id;
    std::string_view type;
};

inline constexpr std::array<Spec, 4> catalog{{
    {"astralCrown", "head"},
    {"etherealWings", "back"},
    {"resonanceHalo", "aura"},
    {"lunarSpirit", "companion"},
}};

inline constexpr std::array<std::string_view, 9> fields{{
    "enabled", "equipped", "scale", "opacity", "glow",
    "motion", "reactive", "particles", "offset"
}};

inline const Spec* find(std::string_view id) {
    for (const auto& item : catalog) if (item.id == id) return &item;
    return nullptr;
}

inline bool field(std::string_view name) {
    return std::find(fields.begin(), fields.end(), name) != fields.end();
}

inline bool splitKey(std::string_view key, std::string_view& id, std::string_view& name) {
    const auto dot = key.find('.');
    if (dot == key.npos || key.find('.', dot + 1) != key.npos) return false;
    id = key.substr(0, dot);
    name = key.substr(dot + 1);
    return find(id) && field(name);
}

inline bool validValue(std::string_view name, std::string_view value) {
    if (name == "enabled" || name == "equipped" || name == "reactive" || name == "particles")
        return value == "true" || value == "false";
    try {
        size_t used = 0;
        const int n = std::stoi(std::string(value), &used);
        if (used != value.size()) return false;
        if (name == "scale") return n >= 50 && n <= 160;
        if (name == "offset") return n >= -100 && n <= 100;
        return n >= 0 && n <= 100;
    } catch (...) { return false; }
}

inline std::string storageKey(std::string_view id, std::string_view name) {
    return "cos_" + std::string(id) + '_' + std::string(name);
}

inline bool splitStorage(std::string_view key, std::string_view& id, std::string_view& name) {
    if (!key.starts_with("cos_")) return false;
    key.remove_prefix(4);
    for (const auto& item : catalog) {
        if (key.starts_with(item.id) && key.size() > item.id.size() &&
            key[item.id.size()] == '_') {
            id = item.id;
            name = key.substr(item.id.size() + 1);
            return field(name);
        }
    }
    return false;
}

inline std::string_view initial(std::string_view name) {
    if (name == "scale" || name == "opacity") return "100";
    if (name == "glow") return "55";
    if (name == "motion") return "45";
    if (name == "enabled" || name == "equipped" || name == "particles") return "false";
    if (name == "reactive") return "true";
    return "0";
}

struct Vec3 { float x{}, y{}, z{}; };

// Frame-rate-independent anchor smoothing. A short teleport guard prevents
// interpolation from dragging a cosmetic across the world after respawn.
struct Anchor {
    Vec3 value{};
    float yaw{};
    bool ready{};

    void reset(Vec3 next, float nextYaw) { value = next; yaw = nextYaw; ready = true; }
    void update(Vec3 next, float nextYaw, float dt, float damping = 16.f) {
        const float dx = next.x - value.x, dy = next.y - value.y, dz = next.z - value.z;
        if (!ready || dx * dx + dy * dy + dz * dz > 36.f) { reset(next, nextYaw); return; }
        const float a = 1.f - std::exp(-std::clamp(dt, 0.f, .1f) * std::max(1.f, damping));
        value.x += dx * a; value.y += dy * a; value.z += dz * a;
        const float pi = 3.14159265358979323846f;
        float delta = std::remainder(nextYaw - yaw, 2.f * pi);
        yaw = std::remainder(yaw + delta * a, 2.f * pi);
    }
};

// Cosmetic geometry needs a compact posture signal, not an animation-bone
// hook. This preserves attachment quality on every supported native profile.
enum class Posture : uint8_t { Standing, Gliding, Swimming };
inline Posture posture(bool gliding, bool swimming) {
    return swimming ? Posture::Swimming : gliding ? Posture::Gliding : Posture::Standing;
}
inline float bodyHeight(Posture value) {
    switch (value) {
        case Posture::Gliding: return .72f;
        case Posture::Swimming: return .46f;
        default: return 1.72f;
    }
}

struct Visibility {
    float value = 0.f;
    float update(bool wanted, float dt) {
        const float target = wanted ? 1.f : 0.f;
        value += (target - value) * (1.f - std::exp(-std::clamp(dt, 0.f, .1f) * (wanted ? 12.f : 17.f)));
        return value;
    }
};

} // namespace lyra_cosmetic
