// 1.9.10 Beta12 snapshot segment cache (completion of the Beta11
// segment revisions): segments that were rebuilt on every snapshot
// poll (savedCollections, extensions, cosmetics, profiles, settings)
// now resolve through an input-keyed cache. The key is built from
// the segment's raw inputs (cheaper than JSON-quoting every field);
// on a key hit the cached bytes are reused and the builder never
// runs. On a key miss the segment is rebuilt, and the revision
// bumps only when the rebuilt bytes actually differ, so a key that
// over-approximates its inputs can never bump a revision without a
// real content change. Output is byte-identical to rebuilding.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace lm_snapshot {

// Length-prefixed input key: unambiguous field boundaries without
// JSON quoting or escaping.
struct KeyBuilder {
    std::string buf;
    KeyBuilder& add(std::string_view v) {
        const uint64_t n = v.size();
        buf.append(reinterpret_cast<const char*>(&n), sizeof(n));
        buf.append(v);
        return *this;
    }
    KeyBuilder& addInt(int64_t v) {
        buf.append(reinterpret_cast<const char*>(&v), sizeof(v));
        return *this;
    }
    KeyBuilder& addBool(bool v) { return addInt(v ? 1 : 0); }
    std::string take() { return std::move(buf); }
};

struct SegmentCache {
    std::shared_ptr<const std::string> json;
    std::string key;
    uint64_t rev = 0;
    bool has = false;

    // Returns {segment bytes, revision}. Builder runs only on a
    // key miss; revision bumps only on a real byte change.
    template <typename Builder>
    std::pair<std::shared_ptr<const std::string>, uint64_t>
    resolve(const std::string& inputKey, Builder&& build) {
        if (has && key == inputKey) return {json, rev};
        std::string built = build();
        key = inputKey;
        has = true;
        if (json && *json == built) return {json, rev};
        json = std::make_shared<const std::string>(std::move(built));
        ++rev;
        return {json, rev};
    }
};

// FNV-1a 64, for byte-identical hash assertions in host tests.
inline uint64_t fnv1a(std::string_view s) {
    uint64_t h = 1469598103934665603ull;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

} // namespace lm_snapshot
