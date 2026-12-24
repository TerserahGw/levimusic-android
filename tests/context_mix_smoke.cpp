// Smoke test for src/ContextMix.hpp (pure logic, no I/O).
// Build: g++ -std=c++20 -Wall -Wextra -Werror -Isrc tests/context_mix_smoke.cpp -o /tmp/context_mix_smoke

#include <cstdio>
#include <string>

#include "ContextMix.hpp"

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, const char* expression, int line) {
    ++checks;
    if (!condition) {
        ++failures;
        std::printf("FAIL line %d: %s\n", line, expression);
    }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

using namespace lyra_context;

constexpr std::int64_t kDay = 24LL * 3600 * 1000;
constexpr std::int64_t kNow = 20000LL * kDay;  // arbitrary fixed "now"

void testClassify() {
    CHECK(classify({true, false, true, true, true, false}) ==
          Context::Underwater);
    CHECK(classify({true, true, false, true, true, false}) == Context::Cave);
    CHECK(classify({true, false, false, true, true, false}) ==
          Context::Flight);
    CHECK(classify({true, false, false, false, true, false}) ==
          Context::Night);
    CHECK(classify({true, false, false, false, false, false}) ==
          Context::OpenSky);
    // Unknown terrain: no fabricated open sky, but clock night still counts.
    CHECK(!classify({false, false, false, false, false, true}));
    CHECK(classify({false, false, false, false, true, false}) ==
          Context::Night);
    CHECK(isNightHour(19) && isNightHour(4) && !isNightHour(5) &&
          !isNightHour(18));
    CHECK(mixName(Context::Cave) == "Cave Mix");
    CHECK(mixName(Context::OpenSky) == "Open Sky Mix");
    CHECK(contextFromId("underwater") == Context::Underwater);
    CHECK(!contextFromId("nether"));
}

void testRecordAndMix() {
    Store store;
    CHECK(!store.record("", "T", "A", "", Context::Cave, false, kNow, 12));
    CHECK(store.record("a", "Alpha", "Artist One", "https://x/a.jpg",
                       Context::Cave, false, kNow - 3 * kDay, 22));
    CHECK(store.record("b", "Beta", "Artist Two", "", Context::Cave, true,
                       kNow - 2 * kDay, 23));
    CHECK(store.record("a", "Alpha", "Artist One", "https://x/a.jpg",
                       Context::Cave, false, kNow - kDay, 22));
    CHECK(store.record("a", "Alpha", "Artist One", "", Context::Night,
                       false, kNow, 22));
    CHECK(store.record("c", "Gamma", "Artist One", "", std::nullopt, true,
                       kNow, 1));

    const auto cave = store.mix(Context::Cave);
    CHECK(cave.size() == 2);
    CHECK(cave[0]->id == "a" && cave[0]->count(Context::Cave) == 2);
    CHECK(cave[1]->id == "b");
    CHECK(store.mix(Context::Underwater).empty());
    CHECK(store.contextPlays(Context::Cave) == 3);
    CHECK(store.contextPlays(Context::CinematicAfk) == 2);
    const TrackEntry* a = store.find("a");
    CHECK(a && a->firstPlayedMs == kNow - 3 * kDay);
    CHECK(a && a->lastPlayedMs == kNow);
    CHECK(a && a->art == "https://x/a.jpg");  // empty art does not erase

    // Tie-break: equal counts -> most recently played first.
    Store ties;
    ties.record("x", "Xray", "A", "", Context::Flight, false, kNow - kDay, 9);
    ties.record("y", "Yankee", "A", "", Context::Flight, false, kNow, 9);
    const auto flight = ties.mix(Context::Flight);
    CHECK(flight.size() == 2 && flight[0]->id == "y");
}

void testSerializeRoundTripAndCorruption() {
    Store store;
    store.record("id \"quoted\" \\ slash", "Title \"Q\" é", "Artist", "",
                 Context::Underwater, true, kNow - kDay, 3);
    store.record("plain", "Plain", "Artist", "https://x/p.jpg",
                 std::nullopt, false, kNow, 12);
    const std::string text = store.serialize();
    const auto restored = Store::deserialize(text);
    CHECK(restored.has_value());
    CHECK(restored && *restored == store);
    CHECK(restored && restored->serialize() == text);

    CHECK(!Store::deserialize(""));
    CHECK(!Store::deserialize("LYRACTX9\n"));
    CHECK(!Store::deserialize("garbage\ntrack \"a\"\n"));
    // One malformed line does not wipe the valid records.
    const std::string damaged = text +
        "track \"broken\" not-quoted\n"
        "event notanumber \"x\" 0 1 0\n"
        "event " + std::to_string(kNow) + " \"plain\" 9 25 2\n"
        "future-op \"whatever\" 1 2 3\n";
    const auto salvaged = Store::deserialize(damaged);
    CHECK(salvaged && *salvaged == store);
    // Duplicate track lines merge by max counts.
    const auto dup = Store::deserialize(
        "LYRACTX1\n"
        "track \"a\" \"Alpha\" \"One\" \"\" 2 0 0 0 0 0 100 200\n"
        "track \"a\" \"\" \"\" \"https://x/a.jpg\" 5 0 0 0 0 1 50 300\n");
    CHECK(dup && dup->find("a") && dup->find("a")->count(Context::Cave) == 5);
    CHECK(dup && dup->find("a")->title == "Alpha");
    CHECK(dup && dup->find("a")->firstPlayedMs == 50);
    CHECK(dup && dup->find("a")->lastPlayedMs == 300);
}

void testRecap() {
    Store store;
    // Old play outside both windows; first played long ago.
    store.record("old", "Old Song", "Veteran", "", Context::OpenSky, false,
                 kNow - 40 * kDay, 8);
    // This week: cave-heavy, peak hour 22, one brand-new track.
    store.record("old", "Old Song", "Veteran", "", Context::Cave, false,
                 kNow - 2 * kDay, 22);
    store.record("new", "New Song", "Veteran", "", Context::Cave, true,
                 kNow - kDay, 22);
    store.record("new", "New Song", "Veteran", "", Context::Night, false,
                 kNow - 3600 * 1000, 22);
    store.record("mid", "Mid Song", "Other", "", Context::Flight, false,
                 kNow - 20 * kDay, 9);

    const Recap week = recap(store, kNow, 7, 95);
    CHECK(week.minutes == 95);
    CHECK(week.plays == 3);
    CHECK(week.topTrack == "New Song");
    CHECK(week.topArtist == "Veteran");
    CHECK(week.favoriteContext == "cave");
    CHECK(week.peakHour == 22);
    CHECK(week.newTracks == 1);
    CHECK(week.afkPlays == 1);
    CHECK(week.contextPlays[std::size_t(Context::Cave)] == 2);

    const Recap month = recap(store, kNow, 30, 400);
    CHECK(month.plays == 4);
    CHECK(month.newTracks == 2);  // "new" and "mid"; "old" predates window
    CHECK(month.topTrack == "New Song");

    const Recap empty = recap(Store{}, kNow, 7, 0);
    CHECK(empty.plays == 0 && empty.peakHour == -1 &&
          empty.favoriteContext.empty() && empty.topTrack.empty());
}

void testPruneAndCaps() {
    Store store;
    store.record("a", "Alpha", "One", "", Context::Cave, false,
                 kNow - 90 * kDay, 12);
    store.record("a", "Alpha", "One", "", Context::Cave, false, kNow, 12);
    CHECK(store.events().size() == 1);  // 90-day-old event pruned on record
    CHECK(store.find("a")->count(Context::Cave) == 2);  // counts are kept
}

}  // namespace

int main() {
    testClassify();
    testRecordAndMix();
    testSerializeRoundTripAndCorruption();
    testRecap();
    testPruneAndCaps();
    std::printf("context_mix_smoke: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
