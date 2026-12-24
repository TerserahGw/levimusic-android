// Smoke test for src/Moments.hpp (pure logic, no I/O).
// Build: g++ -std=c++20 -Wall -Wextra -Werror -Isrc tests/moments_smoke.cpp -o /tmp/moments_smoke

#include <cstdio>
#include <string>

#include "Moments.hpp"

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

using namespace lyra_moments;

Moment sample(std::int64_t ts, const std::string& title) {
    Moment moment;
    moment.id = makeId(ts, 1);
    moment.tsMs = ts;
    moment.trackId = "track-" + title;
    moment.title = title;
    moment.artist = "Artist";
    moment.art = "https://x/cover.jpg";
    moment.lyric = "a line worth keeping";
    moment.profileName = "Aurelis User";
    moment.context = "cave";
    return moment;
}

void testAddOrderAndRemove() {
    Store store;
    CHECK(store.add(sample(1000, "First")));
    CHECK(store.add(sample(3000, "Third")));
    CHECK(store.add(sample(2000, "Second")));
    // Insertion order is newest-added first regardless of timestamp.
    CHECK(store.moments().size() == 3);
    CHECK(store.moments()[0].title == "Second");
    CHECK(store.find(makeId(1000, 1)) != nullptr);
    CHECK(store.remove(makeId(3000, 1)));
    CHECK(!store.remove(makeId(3000, 1)));
    CHECK(store.moments().size() == 2);

    // Re-adding the same id replaces instead of duplicating.
    Moment again = sample(1000, "First (again)");
    CHECK(store.add(again));
    CHECK(store.moments().size() == 2);
    CHECK(store.moments()[0].title == "First (again)");

    // Unusable moments are rejected.
    Moment bad = sample(4000, "");
    CHECK(!store.add(bad));
    bad = sample(4000, "No track");
    bad.trackId.clear();
    CHECK(!store.add(bad));
    bad = sample(0, "No time");
    CHECK(!store.add(bad));
}

void testSerializeRoundTripAndCorruption() {
    Store store;
    Moment quoted = sample(5000, "Title \"Q\" \\ é");
    quoted.lyric = "line with \"quotes\" and \\ slash";
    store.add(sample(1000, "Older"));
    store.add(quoted);
    const std::string text = store.serialize();
    const auto restored = Store::deserialize(text);
    CHECK(restored.has_value());
    CHECK(restored && *restored == store);
    CHECK(restored && restored->serialize() == text);

    CHECK(!Store::deserialize(""));
    CHECK(!Store::deserialize("LYRAMOM9\n"));
    CHECK(!Store::deserialize("moment \"x\" 1\n"));
    // Malformed lines are skipped, valid moments survive.
    const std::string damaged = text +
        "moment \"broken\" notanumber \"t\" \"T\" \"A\" \"\" \"\" \"P\" \"cave\"\n"
        "moment \"short\" 6000 \"t\"\n"
        "future-op 1 2 3\n";
    const auto salvaged = Store::deserialize(damaged);
    CHECK(salvaged && *salvaged == store);
    // Duplicate ids in a hand-edited file keep the first record.
    const auto dup = Store::deserialize(
        "LYRAMOM1\n"
        "moment \"m1-1\" 2000 \"t\" \"Newer\" \"A\" \"\" \"\" \"P\" \"night\"\n"
        "moment \"m1-1\" 1000 \"t\" \"Older\" \"A\" \"\" \"\" \"P\" \"cave\"\n");
    CHECK(dup && dup->moments().size() == 1);
    CHECK(dup && dup->moments()[0].title == "Newer");
}

void testCapAndCleaning() {
    Store store;
    for (int i = 0; i < 210; ++i) {
        Moment moment = sample(1000 + i, "Song " + std::to_string(i));
        moment.id = makeId(1000 + i, std::uint64_t(i));
        CHECK(store.add(moment));
    }
    CHECK(store.moments().size() == kMaxMoments);
    CHECK(store.moments().front().title == "Song 209");
    CHECK(store.find(makeId(1000, 0)) == nullptr);  // oldest dropped

    Moment messy = sample(9000, "Line\nbreak\ttitle");
    messy.lyric = std::string(400, 'x');
    CHECK(store.add(messy));
    const Moment* kept = store.find(messy.id);
    CHECK(kept && kept->title.find('\n') == std::string::npos);
    CHECK(kept && kept->lyric.size() == 300);
}

}  // namespace

int main() {
    testAddOrderAndRemove();
    testSerializeRoundTripAndCorruption();
    testCapAndCleaning();
    std::printf("moments_smoke: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
