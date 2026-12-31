// 1.9.10 Beta12 "Comet Sejati" native host smoke (part 2):
// snapshot segment cache completion + Classic i18n stage 1.
//
// Segment cache: input-keyed resolve, builder runs only on a key
// miss, revision bumps only on a real byte change, output
// byte-identical (FNV-1a hash) to rebuilding every poll, with a
// per-subsystem host benchmark (old rebuild vs cached resolve).
// Fixtures mirror the LeviMusic.cpp segment shapes/sizes; figures
// are host measurements, not device claims.
//
// Classic i18n: coverage counts (675 setting labels, 458 in the
// WebUI dictionary, 217 English fallback), per-language translated
// counts, Latin-only glyph safety, non-Latin English fallback,
// immediate language switch (pure function), username preserved.
#include "../src/SnapshotSegments.hpp"
#include "../src/ClassicI18n.hpp"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace lm_snapshot;
namespace i18n = lm_classic_i18n;

static std::string jsonQuoted(const std::string& v) {
    std::string o = "\"";
    for (char c : v) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o + "\"";
}

// ---- Segment fixtures mirroring LeviMusic.cpp builders ----
struct Collection { std::string source, title, artist, art; };
static std::string buildSaved(const std::map<std::string, Collection>& m) {
    std::string o = ",\"savedCollections\":{";
    bool first = true;
    for (const auto& [name, c] : m) {
        if (!first) o += ',';
        first = false;
        o += jsonQuoted(name) + ":{\"source\":" + jsonQuoted(c.source) +
             ",\"title\":" + jsonQuoted(c.title) + ",\"artist\":" +
             jsonQuoted(c.artist) + ",\"art\":" + jsonQuoted(c.art) +
             ",\"kind\":" +
             jsonQuoted(c.source.rfind("@browse:MPRE", 0) == 0 ? "album"
                                                               : "playlist") +
             "}";
    }
    return o + "}";
}
static std::string keySaved(const std::map<std::string, Collection>& m) {
    KeyBuilder kb;
    for (const auto& [name, c] : m)
        kb.add(name).add(c.source).add(c.title).add(c.artist).add(c.art);
    return kb.take();
}

struct ExtSlot { std::string url, health; bool enabled, stream; int priority; };
static std::string buildExt(const std::vector<ExtSlot>& slots,
                            const std::vector<std::array<std::string, 5>>& repo) {
    std::string o = ",\"extensions\":[";
    for (size_t i = 0; i < slots.size(); ++i) {
        if (i) o += ',';
        const auto& e = slots[i];
        o += "{\"url\":" + jsonQuoted(e.url) + ",\"enabled\":" +
             (e.enabled ? "true" : "false") + ",\"streamEnabled\":" +
             (e.stream ? "true" : "false") + ",\"priority\":" +
             std::to_string(e.priority) + ",\"health\":" +
             jsonQuoted(e.health) + "}";
    }
    o += "],\"extensionRepository\":{\"url\":\"\",\"error\":\"\",\"busy\":false,\"entries\":[";
    bool first = true;
    for (const auto& e : repo) {
        if (!first) o += ',';
        first = false;
        o += "{\"url\":" + jsonQuoted(e[0]) + ",\"name\":" + jsonQuoted(e[1]) +
             ",\"description\":" + jsonQuoted(e[2]) + ",\"version\":" +
             jsonQuoted(e[3]) + ",\"category\":" + jsonQuoted(e[4]) + "}";
    }
    return o + "]}}";
}

static std::string buildSettings(const std::vector<int>& rows,
                                 const std::vector<int>& special) {
    std::string o = ",\"settings\":{\"lyrics\":true,\"cineStatus\":\"\"";
    for (size_t i = 0; i < rows.size(); ++i)
        o += ",\"settingKey" + std::to_string(i) + "\":" +
             std::to_string(rows[i]);
    for (size_t i = 0; i < special.size(); ++i)
        o += ",\"special" + std::to_string(i) + "\":" +
             std::to_string(special[i]);
    return o + "}";
}

static std::string buildCosmetics(const std::vector<std::string>& values) {
    std::string o = ",\"cosmetics\":{";
    size_t at = 0;
    for (int i = 0; i < 4; ++i) {
        if (i) o += ',';
        o += "\"cosmetic" + std::to_string(i) + "\":{\"type\":\"env\"";
        for (int f = 0; f < 9; ++f)
            o += ",\"field" + std::to_string(f) + "\":" + values[at++];
        o += "}";
    }
    return o + "}";
}

static std::string buildProfiles(const std::map<std::string, std::string>& covers,
                                 const std::string& stats) {
    std::string o = ",\"activeProfile\":\"default\",\"profiles\":[{\"id\":\"default\",\"name\":\"Aurelis User\",\"color\":1,\"icon\":0,\"autoDownload\":false}]";
    o += ",\"profileStats\":" + stats + ",\"playlistCovers\":{";
    bool first = true;
    for (const auto& [k, v] : covers) {
        if (!first) o += ',';
        first = false;
        o += jsonQuoted(k) + ":" + jsonQuoted(v);
    }
    return o + "}";
}

template <typename F>
static double medianUs(F&& fn, int iters) {
    std::vector<double> runs;
    for (int r = 0; r < 5; ++r) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < iters; ++i) fn();
        const auto t1 = std::chrono::steady_clock::now();
        runs.push_back(std::chrono::duration<double, std::micro>(t1 - t0)
                           .count() /
                       iters);
    }
    std::sort(runs.begin(), runs.end());
    return runs[2];
}

int main() {
    // ---------- Segment cache semantics ----------
    {
        SegmentCache cache;
        int builds = 0;
        auto build = [&] { ++builds; return std::string("{\"a\":1}"); };
        auto [j1, r1] = cache.resolve("k1", build);
        assert(builds == 1 && r1 == 1 && *j1 == "{\"a\":1}");
        auto [j2, r2] = cache.resolve("k1", build);
        assert(builds == 1 && r2 == 1 && j2 == j1); // hit: no rebuild
        // Key change, same bytes: rebuild runs, revision must NOT bump.
        auto [j3, r3] = cache.resolve("k2", build);
        assert(builds == 2 && r3 == 1 && *j3 == *j1);
        // Real change bumps exactly once.
        auto [j4, r4] = cache.resolve("k3", [] { return std::string("{\"a\":2}"); });
        assert(r4 == 2 && *j4 == "{\"a\":2}");
        auto [j5, r5] = cache.resolve("k3", build);
        assert(r5 == 2 && *j5 == "{\"a\":2}");
    }

    // ---------- Per-subsystem byte-identical + benchmark ----------
    std::map<std::string, Collection> saved;
    for (int i = 0; i < 60; ++i)
        saved["Playlist " + std::to_string(i)] = {
            i % 3 ? "@browse:MPRE" + std::to_string(i) : "local",
            "Title " + std::to_string(i), "Artist " + std::to_string(i % 17),
            "https://i.ytimg.com/vi/x" + std::to_string(i) + "/hq.jpg"};
    std::vector<ExtSlot> slots;
    for (int i = 0; i < 6; ++i)
        slots.push_back({"https://example.com/ext" + std::to_string(i),
                         "Not tested", i % 2 == 0, false, i + 1});
    std::vector<std::array<std::string, 5>> repo;
    for (int i = 0; i < 24; ++i)
        repo.push_back({"https://example.com/r" + std::to_string(i),
                        "Repo " + std::to_string(i), "Description text here",
                        "1.0." + std::to_string(i), "catalog"});
    std::vector<int> rows(684), special(31 * 12);
    for (size_t i = 0; i < rows.size(); ++i) rows[i] = int(i % 101);
    for (size_t i = 0; i < special.size(); ++i) special[i] = int(i % 7);
    std::vector<std::string> cosmeticValues(36, "true");
    std::map<std::string, std::string> covers;
    for (int i = 0; i < 40; ++i)
        covers["Playlist " + std::to_string(i)] =
            "https://i.ytimg.com/vi/y" + std::to_string(i) + "/hq.jpg";
    const std::string stats = "{\"plays\":1234,\"minutes\":5678}";

    struct Sub {
        const char* name;
        std::string (*key)();
        std::string (*build)();
    };
    // Lambdas via std::function-free approach: run each explicitly.
    auto benchSub = [](const char* name, auto&& makeKey, auto&& build) {
        SegmentCache cache;
        const std::string direct = build();
        auto [json, rev] = cache.resolve(makeKey(), build);
        assert(rev == 1);
        assert(*json == direct); // byte-identical
        assert(fnv1a(*json) == fnv1a(direct));
        volatile size_t sink = 0;
        const double oldUs = medianUs(
            [&] { sink += build().size(); }, 2000);
        // Cached path includes building the input key every poll,
        // exactly as LeviMusic.cpp does.
        const double newUs = medianUs(
            [&] { sink += cache.resolve(makeKey(), build).first->size(); },
            2000);
        std::printf("segment %-16s %6zu bytes  rebuild %8.2f us/poll  "
                    "cached %6.2f us/poll  (%.1fx)\n",
                    name, direct.size(), oldUs, newUs,
                    newUs > 0 ? oldUs / newUs : 0.0);
        assert(newUs < oldUs);
        return cache;
    };

    benchSub("savedCollections", [&] { return keySaved(saved); },
             [&] { return buildSaved(saved); });
    {
        KeyBuilder kb;
        for (const auto& e : slots)
            kb.add(e.url).add(e.health).addBool(e.enabled).addBool(e.stream)
              .addInt(e.priority);
        for (const auto& e : repo)
            for (const auto& f : e) kb.add(f);
        benchSub("extensions", [&] { KeyBuilder k2; for (const auto& e : slots) k2.add(e.url).add(e.health).addBool(e.enabled).addBool(e.stream).addInt(e.priority); for (const auto& e : repo) for (const auto& f : e) k2.add(f); return k2.take(); }, [&] { return buildExt(slots, repo); });
    }
    {
        KeyBuilder kb;
        for (int v : rows) kb.addInt(v);
        for (int v : special) kb.addInt(v);
        benchSub("settings", [&] { KeyBuilder k2; for (int v : rows) k2.addInt(v); for (int v : special) k2.addInt(v); return k2.take(); },
                 [&] { return buildSettings(rows, special); });
    }
    {
        KeyBuilder kb;
        for (const auto& v : cosmeticValues) kb.add(v);
        benchSub("cosmetics", [&] { KeyBuilder k2; for (const auto& v : cosmeticValues) k2.add(v); return k2.take(); },
                 [&] { return buildCosmetics(cosmeticValues); });
    }
    {
        KeyBuilder kb;
        kb.add(stats);
        for (const auto& [k, v] : covers) kb.add(k).add(v);
        benchSub("profiles", [&] { KeyBuilder k2; k2.add(stats); for (const auto& [k, v] : covers) k2.add(k).add(v); return k2.take(); },
                 [&] { return buildProfiles(covers, stats); });
    }

    // Settings rev: one row change bumps once; no change, no bump.
    {
        SegmentCache cache;
        auto keyOf = [&] {
            KeyBuilder kb;
            for (int v : rows) kb.addInt(v);
            return kb.take();
        };
        auto build = [&] { return buildSettings(rows, special); };
        assert(cache.resolve(keyOf(), build).second == 1);
        assert(cache.resolve(keyOf(), build).second == 1);
        rows[10] += 1;
        assert(cache.resolve(keyOf(), build).second == 2);
        rows[10] -= 1;
        assert(cache.resolve(keyOf(), build).second == 3);
    }

    // ---------- Classic i18n stage 1 ----------
    assert(i18n::kSettingLabels == 675);
    assert(i18n::kSettingLabelsInDictionary == 458);
    assert(i18n::kSettingLabelsFallback == 217);
    const std::array<int, 6> expectSetting{{446, 446, 444, 444, 445, 446}};
    assert(i18n::kSettingTranslatedPerLang == expectSetting);
    // Table sorted for binary search (strcmp order) and counts match.
    std::array<int, 6> counted{};
    for (size_t i = 0; i < i18n::kTable.size(); ++i) {
        if (i)
            assert(std::strcmp(i18n::kTable[i - 1].en,
                               i18n::kTable[i].en) < 0);
        for (int c = 0; c < 6; ++c)
            if (i18n::kTable[i].tr[c]) ++counted[size_t(c)];
    }
    assert(counted == i18n::kTableTranslatedPerLang);
    // Glyph safety: every emitted translation is Latin/punctuation
    // only (no CJK, Hangul, Cyrillic, Devanagari codepoints).
    auto glyphSafe = [](const char* s) {
        for (const unsigned char* p =
                 reinterpret_cast<const unsigned char*>(s);
             *p;) {
            uint32_t cp;
            if (*p < 0x80) { cp = *p; ++p; }
            else if ((*p & 0xE0) == 0xC0) { cp = (*p & 0x1F) << 6 | (p[1] & 0x3F); p += 2; }
            else if ((*p & 0xF0) == 0xE0) { cp = (*p & 0x0F) << 12 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F); p += 3; }
            else return false;
            if (!(cp < 0x80 || (cp >= 0xA0 && cp <= 0x24F) ||
                  (cp >= 0x1E00 && cp <= 0x1EFF) ||
                  (cp >= 0x2000 && cp <= 0x206F) ||
                  (cp >= 0x2190 && cp <= 0x2199)))
                return false;
        }
        return true;
    };
    for (const auto& e : i18n::kTable)
        for (int c = 0; c < 6; ++c)
            if (e.tr[c]) assert(glyphSafe(e.tr[c]));

    // Language mapping: Latin in, non-Latin/English/Auto-unresolved out.
    assert(i18n::columnFor(2) == 0 && i18n::columnFor(3) == 1 &&
           i18n::columnFor(4) == 2 && i18n::columnFor(8) == 3 &&
           i18n::columnFor(9) == 4 && i18n::columnFor(10) == 5);
    for (int lang : {0, 1, 5, 6, 7, 11, 12})
        assert(i18n::columnFor(lang) == -1);
    // Auto resolution from system locale strings.
    assert(i18n::resolveAuto("in-ID") == 2);
    assert(i18n::resolveAuto("id_ID") == 2);
    assert(i18n::resolveAuto("es-ES") == 3);
    assert(i18n::resolveAuto("pt-BR") == 4);
    assert(i18n::resolveAuto("de-DE") == 8);
    assert(i18n::resolveAuto("fr-FR") == 9);
    assert(i18n::resolveAuto("tr-TR") == 10);
    assert(i18n::resolveAuto("ja-JP") == 5); // resolves, Classic falls back
    assert(i18n::resolveAuto("") == 1);
    assert(i18n::resolveAuto("xx-YY") == 1);

    // Immediate switch: same label, consecutive paints, no state.
    assert(i18n::label(2, "Select") == "Pilih");        // id
    assert(i18n::label(1, "Select") == "Select");       // en
    assert(i18n::label(2, "Select") == "Pilih");        // back to id
    assert(i18n::label(5, "Select") == "Select");       // ja fallback
    assert(i18n::label(7, "Select") == "Select");       // ru fallback
    assert(i18n::label(12, "Select") == "Select");      // hi fallback
    // ALL-CAPS Classic heading derived from the dictionary.
    assert(i18n::label(2, "KEYBINDS") == "IKATAN TOMBOL");
    // Suffix preserved.
    assert(i18n::label(2, "Songs >") != "Songs >");
    assert(i18n::label(2, "Songs >").ends_with(" >"));
    // Username never translated: concatenated prefix translates,
    // the user suffix is preserved byte for byte.
    assert(i18n::label(2, "Switch profile: Select [p1]") ==
           "Ganti profil: Select [p1]");
    assert(i18n::label(2, "Switch profile: Home [p2]") ==
           "Ganti profil: Home [p2]");
    // Unknown / user strings pass through unchanged.
    assert(i18n::label(2, "My Custom Playlist Name") ==
           "My Custom Playlist Name");
    assert(i18n::label(2, "") == "");

    std::printf("beta1910_beta12_native_smoke OK (classic table %zu entries, "
                "setting labels %d/%d in dictionary, %d fallback)\n",
                i18n::kTable.size(), i18n::kSettingLabelsInDictionary,
                i18n::kSettingLabels, i18n::kSettingLabelsFallback);
    return 0;
}
