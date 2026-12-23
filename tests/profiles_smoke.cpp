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
    CHECK(!registry.active().linked);
    CHECK(registry.active().syncStatus == SyncStatus::Never);
    CHECK(registry.active().lastSync == 0);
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

    CHECK(registry.markSynced("aurelis", 1700000000000LL) == Status::InvalidState);
    CHECK(registry.setLinked("aurelis", true) == Status::Ok);
    CHECK(registry.active().syncStatus == SyncStatus::Idle);
    CHECK(registry.markSynced("aurelis", 0) == Status::InvalidProfile);
    CHECK(registry.markSynced("aurelis", 1700000000000LL) == Status::Ok);
    CHECK(registry.active().syncStatus == SyncStatus::Synced);
    CHECK(registry.active().lastSync == 1700000000000LL);
    CHECK(registry.setAutoDownload("aurelis", true) == Status::Ok);
    CHECK(registry.active().autoDownload);
    // Unlinking clears sync state.
    CHECK(registry.setLinked("aurelis", false) == Status::Ok);
    CHECK(registry.active().syncStatus == SyncStatus::Never);
    CHECK(registry.active().lastSync == 0);
}

Registry sampleRegistry() {
    Registry registry;
    registry.add("sari", "Sari \"S\" \\ test", 3);
    registry.add("bimo-2", "Bimo", 7);
    registry.setActive("sari");
    registry.setLinked("sari", true);
    registry.markSynced("sari", 1700000000123LL);
    registry.setAutoDownload("bimo-2", true);
    registry.setSyncStatus("bimo-2", SyncStatus::Error);
    return registry;
}

void testSerializeRoundTrip() {
    const Registry registry = sampleRegistry();
    const std::string text = registry.serialize();
    CHECK(text.starts_with("LYRAPROF1 3 \"sari\"\n"));
    const auto restored = Registry::deserialize(text);
    CHECK(restored.has_value());
    CHECK(restored && *restored == registry);
    CHECK(restored && restored->active().name == "Sari \"S\" \\ test");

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
        // Wrong version header.
        "LYRAPROF2 1 \"aurelis\"\n\"aurelis\" \"Aurelis User\" 0 0 \"never\" 0 0\n",
        // Count says 2, only one profile line.
        "LYRAPROF1 2 \"aurelis\"\n\"aurelis\" \"Aurelis User\" 0 0 \"never\" 0 0\n",
        // Count above the cap.
        "LYRAPROF1 4 \"aurelis\"\n",
        // Zero profiles.
        "LYRAPROF1 0 \"aurelis\"\n",
        // Active id not among profiles.
        "LYRAPROF1 1 \"sari\"\n\"aurelis\" \"Aurelis User\" 0 0 \"never\" 0 0\n",
        // Duplicate ids.
        "LYRAPROF1 2 \"aurelis\"\n"
        "\"aurelis\" \"One\" 0 0 \"never\" 0 0\n"
        "\"aurelis\" \"Two\" 1 0 \"never\" 0 0\n",
        // Invalid id / color / sync status / bool / lastSync.
        "LYRAPROF1 1 \"BAD\"\n\"BAD\" \"Name\" 0 0 \"never\" 0 0\n",
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Name\" 8 0 \"never\" 0 0\n",
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0 \"bogus\" 0 0\n",
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 2 \"never\" 0 0\n",
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0 \"never\" -1 0\n",
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0 \"never\" 999999999999999999 0\n",
        // Unquoted string fields.
        "LYRAPROF1 1 aurelis\n\"aurelis\" \"Name\" 0 0 \"never\" 0 0\n",
        "LYRAPROF1 1 \"aurelis\"\naurelis \"Name\" 0 0 \"never\" 0 0\n",
        // Empty name, overlong name.
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"\" 0 0 \"never\" 0 0\n",
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"" + std::string(41, 'n') +
            "\" 0 0 \"never\" 0 0\n",
        // Trailing garbage: extra token, extra line, blank line.
        "LYRAPROF1 1 \"aurelis\" extra\n\"aurelis\" \"Name\" 0 0 \"never\" 0 0\n",
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0 \"never\" 0 0 extra\n",
        good + "\"extra\" \"Line\" 0 0 \"never\" 0 0\n",
        good + "\n",
        // Truncated profile line.
        "LYRAPROF1 1 \"aurelis\"\n\"aurelis\" \"Name\" 0 0 \"never\"\n",
    };
    for (const std::string& text : corrupt) {
        CHECK(!Registry::deserialize(text).has_value());
    }
}

void testTokenObfuscation() {
    const std::string token = "ya29.fake-access-token_123-ABC";
    const auto encoded = encodeToken("aurelis", token);
    CHECK(encoded.has_value());
    CHECK(encoded && encoded->starts_with("lyra1."));
    CHECK(encoded && encoded->find(token) == std::string::npos);
    CHECK(encoded && decodeToken("aurelis", *encoded) == std::optional<std::string>(token));

    // Per-profile key: same token encodes differently, and a token encoded
    // for one profile does not decode under another.
    const auto other = encodeToken("sari", token);
    CHECK(other.has_value() && encoded && *other != *encoded);
    CHECK(encoded && !decodeToken("sari", *encoded).has_value());

    // Round-trip edge lengths (base64 padding variants).
    for (const std::string& sample :
         {std::string("a"), std::string("ab"), std::string("abc"),
          std::string("abcd"), std::string(4096, 't')}) {
        const auto roundTrip = encodeToken("aurelis", sample);
        CHECK(roundTrip && decodeToken("aurelis", *roundTrip) ==
                               std::optional<std::string>(sample));
    }

    // Tampering with any payload character is rejected by the checksum
    // (flip to a different valid base64 character).
    if (encoded) {
        for (std::size_t i = 6; i < encoded->size(); ++i) {
            std::string tampered = *encoded;
            tampered[i] = tampered[i] == 'A' ? 'B' : 'A';
            // The final character may only carry padding bits; canonical
            // base64 validation rejects those flips too.
            CHECK(!decodeToken("aurelis", tampered).has_value());
        }
        CHECK(!decodeToken("aurelis", encoded->substr(0, encoded->size() - 1))
                   .has_value());
        CHECK(!decodeToken("aurelis", "lyra1.!!!not-base64!!!").has_value());
        CHECK(!decodeToken("aurelis", "other1." + encoded->substr(6)).has_value());
        CHECK(!decodeToken("aurelis", *encoded + "AAAA").has_value());
    }

    CHECK(!encodeToken("BAD ID", token).has_value());
    CHECK(!encodeToken("aurelis", "").has_value());
    CHECK(!encodeToken("aurelis", std::string(4097, 't')).has_value());
    CHECK(!decodeToken("BAD ID", "lyra1.AAAA").has_value());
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
    testTokenObfuscation();
    testDedupeMerge();
    std::printf("%s: %d checks, %d failures\n",
                failures == 0 ? "PASS" : "FAIL", checks, failures);
    return failures == 0 ? 0 : 1;
}
