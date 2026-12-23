// Smoke test for src/Profiles.hpp (pure logic, no I/O).
// Build: g++ -std=c++20 -Wall -Wextra -Werror -Isrc tests/profiles_smoke.cpp -o /tmp/profiles_smoke

#include <cstdio>
#include <string>
#include <vector>

#include "Profiles.hpp"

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

using namespace lyra_profiles;

void testDefaultRegistry() {
    Registry registry;
    CHECK(registry.size() == 1);
    CHECK(registry.activeId() == "aurelis");
    CHECK(registry.active().id == "aurelis");
    CHECK(registry.active().name == "Aurelis User");
    CHECK(registry.active().color == 0);
    CHECK(registry.active().icon == 0);
    CHECK(!registry.active().autoDownload);
    CHECK(registry.find("missing") == nullptr);
}

void testValidation() {
    CHECK(isValidId("a"));
    CHECK(isValidId("aurelis"));
    CHECK(isValidId("profile-2"));
    CHECK(isValidId(std::string(24, 'x')));
    CHECK(!isValidId(""));
    CHECK(!isValidId(std::string(25, 'x')));
    CHECK(!isValidId("Aurelis"));   // uppercase
    CHECK(!isValidId("aurelis_1")); // underscore
    CHECK(!isValidId("aurelis user"));
    CHECK(!isValidId("aurelis!"));

    CHECK(isValidName("A"));
    CHECK(isValidName(std::string(40, 'n')));
    CHECK(!isValidName(""));
    CHECK(!isValidName(std::string(41, 'n')));
    CHECK(!isValidName("two\nlines"));
    CHECK(!isValidName("tab\tname"));
    CHECK(isValidName("Sari \xF0\x9F\x8E\xB5"));  // emoji counts as one code point
    CHECK(!isValidName("bad \xFF utf8"));

    CHECK(isValidColor(0));
    CHECK(isValidColor(7));
    CHECK(!isValidColor(-1));
    CHECK(!isValidColor(8));
}

void testAddToMaxAndRemoveRules() {
    Registry registry;
    CHECK(registry.add("sari", "Sari", 3) == Status::Ok);
    CHECK(registry.add("bimo-2", "Bimo", 7) == Status::Ok);
    CHECK(registry.size() == kMaxProfiles);
    // Fourth profile exceeds the cap, whatever its validity order.
    CHECK(registry.add("extra", "Extra") == Status::Full);
    CHECK(registry.size() == kMaxProfiles);
    // Duplicate and invalid adds are rejected without changing anything.
    CHECK(registry.add("sari", "Copy") == Status::DuplicateId);
    CHECK(registry.add("BAD ID", "Nope") == Status::InvalidProfile);
    CHECK(registry.add("ok-id", "Bad color", 8) == Status::InvalidProfile);
    CHECK(registry.add("ok-id", "") == Status::InvalidProfile);
    CHECK(registry.size() == kMaxProfiles);

    CHECK(registry.remove("missing") == Status::NotFound);
    CHECK(registry.setActive("sari") == Status::Ok);
    CHECK(registry.activeId() == "sari");
    CHECK(registry.setActive("missing") == Status::NotFound);
    // Removing the active profile activates the first remaining one.
    CHECK(registry.remove("sari") == Status::Ok);
    CHECK(registry.size() == 2);
    CHECK(registry.activeId() == "aurelis");
    CHECK(registry.remove("bimo-2") == Status::Ok);
    // The last profile cannot be removed.
    CHECK(registry.remove("aurelis") == Status::LastProfile);
    CHECK(registry.size() == 1);
    CHECK(registry.activeId() == "aurelis");
}

void testRenameColorAndSyncState() {
    Registry registry;
    CHECK(registry.rename("aurelis", "Ana") == Status::Ok);
    CHECK(registry.active().name == "Ana");
    CHECK(registry.rename("aurelis", "") == Status::InvalidProfile);
    CHECK(registry.rename("aurelis", "bad\nname") == Status::InvalidProfile);
    CHECK(registry.rename("missing", "Ana") == Status::NotFound);
    CHECK(registry.active().name == "Ana");  // unchanged after failures

    CHECK(registry.setColor("aurelis", 7) == Status::Ok);
    CHECK(registry.active().color == 7);
    CHECK(registry.setColor("aurelis", 8) == Status::InvalidProfile);
    CHECK(registry.setColor("aurelis", -1) == Status::InvalidProfile);
    CHECK(registry.setColor("missing", 1) == Status::NotFound);
    CHECK(registry.active().color == 7);

    CHECK(registry.setAutoDownload("aurelis", true) == Status::Ok);
    CHECK(registry.active().autoDownload);
}

Registry sampleRegistry() {
    Registry registry;
    registry.add("sari", "Sari \"S\" \\ test", 3);
    registry.add("bimo-2", "Bimo", 7);
    registry.setActive("sari");
    registry.setIcon("sari", 5);
    registry.setAutoDownload("bimo-2", true);
    return registry;
}

void testSerializeRoundTrip() {
    const Registry registry = sampleRegistry();
    const std::string text = registry.serialize();
    CHECK(text.starts_with("LYRAPROF2 3 \"sari\"\n"));
    const auto restored = Registry::deserialize(text);
    CHECK(restored.has_value());
    CHECK(restored && *restored == registry);
    CHECK(restored && restored->active().name == "Sari \"S\" \\ test");

    // Beta8 LYRAPROF1 migrates, account fields discarded.
    const auto legacy = Registry::deserialize(
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Aurelis User\" 2 1 \"synced\" 1700000000000 1\n");
    CHECK(legacy.has_value());
    CHECK(legacy && legacy->active().color == 2 && legacy->active().icon == 0 &&
          legacy->active().autoDownload);
    // Default registry and CRLF / missing final newline also round-trip.
    const Registry fresh;
    CHECK(Registry::deserialize(fresh.serialize()) == std::optional<Registry>(fresh));
    std::string crlf;
    for (const char c : text) {
        if (c == '\n') crlf += "\r\n";
        else crlf += c;
    }
    CHECK(Registry::deserialize(crlf) == std::optional<Registry>(registry));
    CHECK(Registry::deserialize(text.substr(0, text.size() - 1)) ==
          std::optional<Registry>(registry));
}

void testCorruptInputRejected() {
    const std::string good = sampleRegistry().serialize();
    const std::vector<std::string> corrupt = {
        "",
        "garbage\n",
        "LYRAPROF9 1 \"aurelis\"\n\"aurelis\" \"Aurelis User\" 0 0 0\n",
        "LYRAPROF2 2 \"aurelis\"\n\"aurelis\" \"Aurelis User\" 0 0 0\n",
        "LYRAPROF2 4 \"aurelis\"\n",
        "LYRAPROF2 0 \"aurelis\"\n",
        "LYRAPROF2 1 \"sari\"\n\"aurelis\" \"Aurelis User\" 0 0 0\n",
        "LYRAPROF2 2 \"aurelis\"\n"
        "\"aurelis\" \"One\" 0 0 0\n"
        "\"aurelis\" \"Two\" 1 0 0\n",
        "LYRAPROF2 1 \"BAD\"\n\"BAD\" \"Name\" 0 0 0\n",
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"Name\" 8 0 0\n",
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 99 0\n",
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0 2\n",
        "LYRAPROF2 1 aurelis\n\"aurelis\" \"Name\" 0 0 0\n",
        "LYRAPROF2 1 \"aurelis\"\naurelis \"Name\" 0 0 0\n",
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"\" 0 0 0\n",
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"" + std::string(41, 'n') +
            "\" 0 0 0\n",
        "LYRAPROF2 1 \"aurelis\" extra\n\"aurelis\" \"Name\" 0 0 0\n",
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0 0 extra\n",
        good + "\"extra\" \"Line\" 0 0 0\n",
        good + "\n",
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0\n",
    };
    for (const std::string& text : corrupt) {
        CHECK(!Registry::deserialize(text).has_value());
    }
}

void testDedupeMerge() {
    const std::vector<std::string> local = {"t3", "t1", "t3", "", "t2"};
    const std::vector<std::string> synced = {"t2", "t4", "t1", "t5"};
    CHECK(dedupeTrackIds(local) ==
          (std::vector<std::string>{"t3", "t1", "t2"}));
    // First list's order wins; second list only appends unseen ids.
    CHECK(mergeTrackIds(local, synced) ==
          (std::vector<std::string>{"t3", "t1", "t2", "t4", "t5"}));
    CHECK(mergeTrackIds(synced, local) ==
          (std::vector<std::string>{"t2", "t4", "t1", "t5", "t3"}));
    // Cap applies across the merged result.
    CHECK(mergeTrackIds(local, synced, 3) ==
          (std::vector<std::string>{"t3", "t1", "t2"}));
    CHECK(mergeTrackIds(local, synced, 0).empty());
    CHECK(dedupeTrackIds(local, 2) == (std::vector<std::string>{"t3", "t1"}));

    const std::vector<std::vector<std::string>> lists = {
        {"a", "b"}, {"b", "c"}, {"a", "d", "e"}};
    CHECK(mergeTrackIdLists(lists) ==
          (std::vector<std::string>{"a", "b", "c", "d", "e"}));
    CHECK(mergeTrackIdLists(lists, 4) ==
          (std::vector<std::string>{"a", "b", "c", "d"}));
    CHECK(mergeTrackIds({}, {}).empty());
}

}  // namespace

int main() {
    testDefaultRegistry();
    testValidation();
    testAddToMaxAndRemoveRules();
    testRenameColorAndSyncState();
    testSerializeRoundTrip();
    testCorruptInputRejected();
    testDedupeMerge();
    std::printf("%s: %d checks, %d failures\n",
                failures == 0 ? "PASS" : "FAIL", checks, failures);
    return failures == 0 ? 0 : 1;
}
