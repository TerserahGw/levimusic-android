#pragma once

// Pure profile-registry logic for Levi Music multi-profile support.
//
// Header-only, no I/O, no platform dependencies: callers own persistence
// (reading/writing the serialized form) and any account/network work.
// A registry always holds 1..kMaxProfiles profiles and exactly one active
// profile; every mutator validates and leaves the registry unchanged on
// failure.
//
// Serialized form (line based, quoted string fields via std::quoted, in the
// same style as the other .dat files, e.g. LyraLibraryStorage.hpp):
//
//   LYRAPROF1 <count> "<activeId>"
//   "<id>" "<name>" <color> <linked:0|1> "<syncStatus>" <lastSyncMs> <autoDownload:0|1>
//   ... exactly <count> profile lines ...
//
// Token helpers at the bottom are OBFUSCATION ONLY (see encodeToken).

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace lyra_profiles {

inline constexpr std::size_t kMaxProfiles = 3;
inline constexpr std::size_t kMaxIdLength = 24;
inline constexpr std::size_t kMaxNameLength = 40;  // Unicode code points
inline constexpr int kMinColor = 0;
inline constexpr int kMaxColor = 7;
inline constexpr std::string_view kDefaultProfileId = "aurelis";
inline constexpr std::string_view kDefaultProfileName = "Aurelis User";
inline constexpr std::string_view kFormatHeader = "LYRAPROF1";
// lastSync is epoch milliseconds; 0 means "never synced". The upper bound is
// 9999-12-31, matching LyraLibraryStorage's maxAddedAt.
inline constexpr std::int64_t kMaxLastSyncMs = 253402300799999LL;
inline constexpr std::size_t kMaxTokenLength = 4096;
inline constexpr std::size_t kDefaultHistoryCap = 1000;

enum class SyncStatus { Never, Idle, Syncing, Synced, Error };

inline std::string_view toString(SyncStatus status) {
    switch (status) {
        case SyncStatus::Never: return "never";
        case SyncStatus::Idle: return "idle";
        case SyncStatus::Syncing: return "syncing";
        case SyncStatus::Synced: return "synced";
        case SyncStatus::Error: return "error";
    }
    return "never";  // unreachable for valid enum values
}

inline std::optional<SyncStatus> syncStatusFromString(std::string_view text) {
    if (text == "never") return SyncStatus::Never;
    if (text == "idle") return SyncStatus::Idle;
    if (text == "syncing") return SyncStatus::Syncing;
    if (text == "synced") return SyncStatus::Synced;
    if (text == "error") return SyncStatus::Error;
    return std::nullopt;
}

struct Profile {
    std::string id;
    std::string name;
    int color = 0;  // palette index, kMinColor..kMaxColor
    bool linked = false;  // an account is linked to this profile
    SyncStatus syncStatus = SyncStatus::Never;
    std::int64_t lastSync = 0;  // epoch ms, 0 = never
    bool autoDownload = false;

    bool operator==(const Profile&) const = default;
};

// ---------------------------------------------------------------- validation

// Ids are stable storage keys: [a-z0-9-]{1,24}.
inline bool isValidId(std::string_view id) {
    if (id.empty() || id.size() > kMaxIdLength) return false;
    return std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    });
}

namespace detail {
// Counts Unicode code points, rejecting invalid/overlong UTF-8, surrogates,
// and values above U+10FFFF. Returns nullopt on invalid input.
inline std::optional<std::size_t> utf8CodePointCount(std::string_view text) {
    std::size_t count = 0;
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        std::size_t length = 0;
        std::uint32_t codePoint = 0;
        std::uint32_t minimum = 0;
        if (lead < 0x80) {
            length = 1;
            codePoint = lead;
        } else if ((lead & 0xE0) == 0xC0) {
            length = 2;
            codePoint = lead & 0x1F;
            minimum = 0x80;
        } else if ((lead & 0xF0) == 0xE0) {
            length = 3;
            codePoint = lead & 0x0F;
            minimum = 0x800;
        } else if ((lead & 0xF8) == 0xF0) {
            length = 4;
            codePoint = lead & 0x07;
            minimum = 0x10000;
        } else {
            return std::nullopt;
        }
        if (i + length > text.size()) return std::nullopt;
        for (std::size_t j = 1; j < length; ++j) {
            const auto cont = static_cast<unsigned char>(text[i + j]);
            if ((cont & 0xC0) != 0x80) return std::nullopt;
            codePoint = (codePoint << 6) | (cont & 0x3F);
        }
        if (codePoint < minimum || codePoint > 0x10FFFF ||
            (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
            return std::nullopt;
        }
        ++count;
        i += length;
    }
    return count;
}

// Strict field readers for deserialize(): quoted strings must actually be
// quoted (operator>> with std::quoted also accepts bare tokens), integers
// must be whole decimal tokens within range, booleans exactly "0"/"1".
inline bool readQuoted(std::istream& input, std::string& value) {
    input >> std::ws;
    if (input.peek() != '"') return false;
    return static_cast<bool>(input >> std::quoted(value));
}

inline bool readInt(std::istream& input, std::int64_t& value, std::int64_t low,
                    std::int64_t high) {
    std::string token;
    if (!(input >> token)) return false;
    const auto result =
        std::from_chars(token.data(), token.data() + token.size(), value);
    return result.ec == std::errc{} && result.ptr == token.data() + token.size() &&
           value >= low && value <= high;
}

inline bool readBool(std::istream& input, bool& value) {
    std::string token;
    if (!(input >> token)) return false;
    if (token == "0") {
        value = false;
        return true;
    }
    if (token == "1") {
        value = true;
        return true;
    }
    return false;
}

inline bool atEnd(std::istream& input) {
    input >> std::ws;
    return input.eof();
}
}  // namespace detail

// Display name: 1..40 code points of valid UTF-8, no control characters
// (this covers the no-newline rule and keeps the line format unambiguous).
inline bool isValidName(std::string_view name) {
    const auto count = detail::utf8CodePointCount(name);
    if (!count || *count == 0 || *count > kMaxNameLength) return false;
    return std::none_of(name.begin(), name.end(), [](char c) {
        const auto byte = static_cast<unsigned char>(c);
        return byte < 0x20 || byte == 0x7F;
    });
}

inline bool isValidColor(int color) { return color >= kMinColor && color <= kMaxColor; }

inline bool isValidLastSync(std::int64_t lastSync) {
    return lastSync >= 0 && lastSync <= kMaxLastSyncMs;
}

inline bool isValidProfile(const Profile& profile) {
    const int status = static_cast<int>(profile.syncStatus);
    return isValidId(profile.id) && isValidName(profile.name) &&
           isValidColor(profile.color) && isValidLastSync(profile.lastSync) &&
           status >= static_cast<int>(SyncStatus::Never) &&
           status <= static_cast<int>(SyncStatus::Error);
}

inline Profile defaultProfile() {
    Profile profile;
    profile.id = std::string(kDefaultProfileId);
    profile.name = std::string(kDefaultProfileName);
    return profile;
}

// ------------------------------------------------------------------ registry

enum class Status {
    Ok,
    InvalidProfile,  // a field failed validation
    DuplicateId,
    Full,         // already at kMaxProfiles
    NotFound,
    LastProfile,  // the only remaining profile cannot be removed
    InvalidState, // e.g. marking an unlinked profile as synced
};

inline std::string_view toString(Status status) {
    switch (status) {
        case Status::Ok: return "ok";
        case Status::InvalidProfile: return "invalid-profile";
        case Status::DuplicateId: return "duplicate-id";
        case Status::Full: return "full";
        case Status::NotFound: return "not-found";
        case Status::LastProfile: return "last-profile";
        case Status::InvalidState: return "invalid-state";
    }
    return "invalid-state";  // unreachable for valid enum values
}

class Registry {
public:
    // A fresh registry: the single default profile, active.
    Registry() : profiles_{defaultProfile()}, activeId_(kDefaultProfileId) {}

    // Builds a registry from existing profiles, or nullopt if the set is
    // invalid (count outside 1..kMaxProfiles, an invalid profile, duplicate
    // ids, or activeId not among them).
    static std::optional<Registry> fromProfiles(std::vector<Profile> profiles,
                                                std::string activeId) {
        if (profiles.empty() || profiles.size() > kMaxProfiles) return std::nullopt;
        std::unordered_set<std::string> seen;
        bool activeFound = false;
        for (const Profile& profile : profiles) {
            if (!isValidProfile(profile)) return std::nullopt;
            if (!seen.insert(profile.id).second) return std::nullopt;
            if (profile.id == activeId) activeFound = true;
        }
        if (!activeFound) return std::nullopt;
        Registry registry;
        registry.profiles_ = std::move(profiles);
        registry.activeId_ = std::move(activeId);
        return registry;
    }

    const std::vector<Profile>& profiles() const { return profiles_; }
    std::size_t size() const { return profiles_.size(); }
    const std::string& activeId() const { return activeId_; }

    const Profile* find(std::string_view id) const {
        const auto it = std::find_if(profiles_.begin(), profiles_.end(),
                                     [id](const Profile& p) { return p.id == id; });
        return it == profiles_.end() ? nullptr : &*it;
    }

    // Never null: the active profile always exists by construction.
    const Profile& active() const { return *find(activeId_); }

    Status add(Profile profile) {
        if (!isValidProfile(profile)) return Status::InvalidProfile;
        if (find(profile.id) != nullptr) return Status::DuplicateId;
        if (profiles_.size() >= kMaxProfiles) return Status::Full;
        profiles_.push_back(std::move(profile));
        return Status::Ok;
    }

    Status add(std::string id, std::string name, int color = 0) {
        Profile profile;
        profile.id = std::move(id);
        profile.name = std::move(name);
        profile.color = color;
        return add(std::move(profile));
    }

    // Removing the active profile activates the first remaining one.
    Status remove(std::string_view id) {
        const auto it = std::find_if(profiles_.begin(), profiles_.end(),
                                     [id](const Profile& p) { return p.id == id; });
        if (it == profiles_.end()) return Status::NotFound;
        if (profiles_.size() == 1) return Status::LastProfile;
        const bool wasActive = it->id == activeId_;
        profiles_.erase(it);
        if (wasActive) activeId_ = profiles_.front().id;
        return Status::Ok;
    }

    Status rename(std::string_view id, std::string name) {
        if (!isValidName(name)) return Status::InvalidProfile;
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        profile->name = std::move(name);
        return Status::Ok;
    }

    Status setColor(std::string_view id, int color) {
        if (!isValidColor(color)) return Status::InvalidProfile;
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        profile->color = color;
        return Status::Ok;
    }

    Status setActive(std::string_view id) {
        if (find(id) == nullptr) return Status::NotFound;
        activeId_ = std::string(id);
        return Status::Ok;
    }

    // Unlinking clears sync state; linking a never-synced profile moves it
    // to Idle so the UI can offer a first sync.
    Status setLinked(std::string_view id, bool linked) {
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        profile->linked = linked;
        if (!linked) {
            profile->syncStatus = SyncStatus::Never;
            profile->lastSync = 0;
        } else if (profile->syncStatus == SyncStatus::Never) {
            profile->syncStatus = SyncStatus::Idle;
        }
        return Status::Ok;
    }

    Status setSyncStatus(std::string_view id, SyncStatus status) {
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        profile->syncStatus = status;
        return Status::Ok;
    }

    Status setAutoDownload(std::string_view id, bool autoDownload) {
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        profile->autoDownload = autoDownload;
        return Status::Ok;
    }

    // Records a successful sync. Requires a linked profile and a valid
    // timestamp; sets syncStatus=Synced and lastSync together.
    Status markSynced(std::string_view id, std::int64_t lastSyncMs) {
        if (!isValidLastSync(lastSyncMs) || lastSyncMs == 0) {
            return Status::InvalidProfile;
        }
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        if (!profile->linked) return Status::InvalidState;
        profile->syncStatus = SyncStatus::Synced;
        profile->lastSync = lastSyncMs;
        return Status::Ok;
    }

    std::string serialize() const {
        std::ostringstream out;
        out << kFormatHeader << ' ' << profiles_.size() << ' '
            << std::quoted(activeId_) << '\n';
        for (const Profile& profile : profiles_) {
            out << std::quoted(profile.id) << ' ' << std::quoted(profile.name) << ' '
                << profile.color << ' ' << (profile.linked ? 1 : 0) << ' '
                << std::quoted(std::string(toString(profile.syncStatus))) << ' '
                << profile.lastSync << ' ' << (profile.autoDownload ? 1 : 0) << '\n';
        }
        return out.str();
    }

    // Strict inverse of serialize(): any deviation (wrong version header,
    // wrong line count, unquoted strings, out-of-range numbers, duplicate
    // ids, unknown active id, trailing garbage) yields nullopt rather than
    // a partially-loaded registry. A single trailing newline and CRLF line
    // endings are accepted.
    static std::optional<Registry> deserialize(std::string_view text) {
        if (text.empty() || text.size() > 8192) return std::nullopt;

        std::vector<std::string_view> lines;
        std::size_t start = 0;
        while (start < text.size()) {
            const std::size_t newline = text.find('\n', start);
            std::string_view line = newline == std::string_view::npos
                                        ? text.substr(start)
                                        : text.substr(start, newline - start);
            if (line.ends_with('\r')) line.remove_suffix(1);
            if (line.empty()) return std::nullopt;  // no blank lines
            lines.push_back(line);
            if (newline == std::string_view::npos) break;
            start = newline + 1;
        }
        if (lines.empty()) return std::nullopt;

        std::istringstream header{std::string(lines.front())};
        std::string magic;
        std::int64_t count = 0;
        std::string activeId;
        if (!(header >> magic) || magic != kFormatHeader) return std::nullopt;
        if (!detail::readInt(header, count, 1, static_cast<std::int64_t>(kMaxProfiles))) {
            return std::nullopt;
        }
        if (!detail::readQuoted(header, activeId) || !detail::atEnd(header)) {
            return std::nullopt;
        }
        if (lines.size() != static_cast<std::size_t>(count) + 1) return std::nullopt;

        std::vector<Profile> profiles;
        profiles.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 1; i < lines.size(); ++i) {
            std::istringstream line{std::string(lines[i])};
            Profile profile;
            std::int64_t color = 0;
            std::string syncStatus;
            if (!detail::readQuoted(line, profile.id) ||
                !detail::readQuoted(line, profile.name) ||
                !detail::readInt(line, color, kMinColor, kMaxColor) ||
                !detail::readBool(line, profile.linked) ||
                !detail::readQuoted(line, syncStatus) ||
                !detail::readInt(line, profile.lastSync, 0, kMaxLastSyncMs) ||
                !detail::readBool(line, profile.autoDownload) ||
                !detail::atEnd(line)) {
                return std::nullopt;
            }
            profile.color = static_cast<int>(color);
            const auto status = syncStatusFromString(syncStatus);
            if (!status) return std::nullopt;
            profile.syncStatus = *status;
            profiles.push_back(std::move(profile));
        }
        return fromProfiles(std::move(profiles), std::move(activeId));
    }

    bool operator==(const Registry& other) const {
        return profiles_ == other.profiles_ && activeId_ == other.activeId_;
    }

private:
    Profile* findMutable(std::string_view id) {
        const auto it = std::find_if(profiles_.begin(), profiles_.end(),
                                     [id](const Profile& p) { return p.id == id; });
        return it == profiles_.end() ? nullptr : &*it;
    }

    std::vector<Profile> profiles_;
    std::string activeId_;
};

// ------------------------------------------------------- token obfuscation
//
// WARNING: this is obfuscation, NOT encryption. The key is derived from the
// (public) profile id plus a constant salt compiled into the binary, so
// anyone with the app can recover a token. It only keeps tokens from being
// readable at a glance in a .dat file / log / screenshot and binds a token
// to its profile so copy-pasting it into another profile is detected.
// Do not rely on it for secrecy; use platform keystore storage for that.
//
// Format: "lyra1." + base64( XOR( crc32(profileId || 0 || token) || token ) )
// The keystream comes from splitmix64 seeded by FNV-1a(salt || 0 || id).
// The CRC gives tamper / wrong-profile detection, not authenticity.

namespace detail {
inline constexpr std::string_view kTokenSalt = "lyra-profiles-obfuscation-v1";
inline constexpr std::string_view kTokenPrefix = "lyra1.";

inline std::uint32_t crc32(std::string_view a, std::string_view b) {
    std::uint32_t crc = 0xFFFFFFFFu;
    const auto feed = [&crc](std::string_view data) {
        for (const char ch : data) {
            crc ^= static_cast<unsigned char>(ch);
            for (int bit = 0; bit < 8; ++bit) {
                crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
            }
        }
    };
    feed(a);
    feed(std::string_view("\0", 1));
    feed(b);
    return crc ^ 0xFFFFFFFFu;
}

// Deterministic keystream bytes for one profile.
class Keystream {
public:
    explicit Keystream(std::string_view profileId) {
        std::uint64_t hash = 14695981039346656037ull;  // FNV-1a offset basis
        const auto feed = [&hash](std::string_view data) {
            for (const char ch : data) {
                hash ^= static_cast<unsigned char>(ch);
                hash *= 1099511628211ull;  // FNV prime
            }
        };
        feed(kTokenSalt);
        feed(std::string_view("\0", 1));
        feed(profileId);
        state_ = hash;
    }

    std::uint8_t next() {
        if (remaining_ == 0) {
            // splitmix64
            state_ += 0x9E3779B97F4A7C15ull;
            std::uint64_t z = state_;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            block_ = z ^ (z >> 31);
            remaining_ = 8;
        }
        const auto byte = static_cast<std::uint8_t>(block_ & 0xFF);
        block_ >>= 8;
        --remaining_;
        return byte;
    }

private:
    std::uint64_t state_;
    std::uint64_t block_ = 0;
    int remaining_ = 0;
};

inline constexpr std::string_view kBase64Alphabet =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

inline std::string base64Encode(std::string_view data) {
    std::string out;
    out.reserve(((data.size() + 2) / 3) * 4);
    for (std::size_t i = 0; i < data.size(); i += 3) {
        const std::size_t remaining = data.size() - i;
        std::uint32_t value = static_cast<unsigned char>(data[i]) << 16;
        if (remaining > 1) value |= static_cast<unsigned char>(data[i + 1]) << 8;
        if (remaining > 2) value |= static_cast<unsigned char>(data[i + 2]);
        out.push_back(kBase64Alphabet[(value >> 18) & 0x3F]);
        out.push_back(kBase64Alphabet[(value >> 12) & 0x3F]);
        out.push_back(remaining > 1 ? kBase64Alphabet[(value >> 6) & 0x3F] : '=');
        out.push_back(remaining > 2 ? kBase64Alphabet[value & 0x3F] : '=');
    }
    return out;
}

// Strict: canonical padded base64 only (verified by re-encoding).
inline std::optional<std::string> base64Decode(std::string_view text) {
    if (text.empty() || text.size() % 4 != 0) return std::nullopt;
    std::string out;
    out.reserve((text.size() / 4) * 3);
    for (std::size_t i = 0; i < text.size(); i += 4) {
        const bool lastGroup = i + 4 == text.size();
        std::array<int, 4> values{-1, -1, -1, -1};
        int padding = 0;
        for (int j = 0; j < 4; ++j) {
            const char c = text[i + static_cast<std::size_t>(j)];
            if (c == '=') {
                if (!lastGroup || j < 2) return std::nullopt;
                ++padding;
            } else {
                if (padding > 0) return std::nullopt;
                const std::size_t pos = kBase64Alphabet.find(c);
                if (pos == std::string_view::npos) return std::nullopt;
                values[static_cast<std::size_t>(j)] = static_cast<int>(pos);
            }
        }
        if (padding > 2) return std::nullopt;
        const std::uint32_t value =
            (static_cast<std::uint32_t>(values[0]) << 18) |
            (static_cast<std::uint32_t>(values[1]) << 12) |
            (static_cast<std::uint32_t>(std::max(values[2], 0)) << 6) |
            static_cast<std::uint32_t>(std::max(values[3], 0));
        out.push_back(static_cast<char>((value >> 16) & 0xFF));
        if (padding < 2) out.push_back(static_cast<char>((value >> 8) & 0xFF));
        if (padding < 1) out.push_back(static_cast<char>(value & 0xFF));
    }
    if (base64Encode(out) != text) return std::nullopt;  // non-canonical bits
    return out;
}

}  // namespace detail

// Obfuscates `token` for storage under `profileId` (see warning above).
// Returns nullopt for an invalid profile id or an empty/oversized token.
inline std::optional<std::string> encodeToken(std::string_view profileId,
                                              std::string_view token) {
    if (!isValidId(profileId) || token.empty() || token.size() > kMaxTokenLength) {
        return std::nullopt;
    }
    const std::uint32_t checksum = detail::crc32(profileId, token);
    std::string payload;
    payload.reserve(4 + token.size());
    for (int shift = 24; shift >= 0; shift -= 8) {
        payload.push_back(static_cast<char>((checksum >> shift) & 0xFF));
    }
    payload.append(token);
    detail::Keystream keystream(profileId);
    for (char& ch : payload) {
        ch = static_cast<char>(static_cast<unsigned char>(ch) ^ keystream.next());
    }
    return std::string(detail::kTokenPrefix) + detail::base64Encode(payload);
}

// Inverse of encodeToken(). Returns nullopt on a bad prefix/base64, a
// checksum mismatch (tampered data, or a token encoded for another
// profile), or an invalid profile id.
inline std::optional<std::string> decodeToken(std::string_view profileId,
                                              std::string_view encoded) {
    if (!isValidId(profileId) || !encoded.starts_with(detail::kTokenPrefix)) {
        return std::nullopt;
    }
    const auto payload =
        detail::base64Decode(encoded.substr(detail::kTokenPrefix.size()));
    if (!payload || payload->size() < 5 ||
        payload->size() > 4 + kMaxTokenLength) {
        return std::nullopt;
    }
    std::string plain = *payload;
    detail::Keystream keystream(profileId);
    for (char& ch : plain) {
        ch = static_cast<char>(static_cast<unsigned char>(ch) ^ keystream.next());
    }
    std::uint32_t storedChecksum = 0;
    for (int i = 0; i < 4; ++i) {
        storedChecksum = (storedChecksum << 8) |
                         static_cast<unsigned char>(plain[static_cast<std::size_t>(i)]);
    }
    const std::string token = plain.substr(4);
    if (token.empty() || detail::crc32(profileId, token) != storedChecksum) {
        return std::nullopt;
    }
    return token;
}

// ------------------------------------------------------------ track merging

namespace detail {
inline void appendUnique(std::span<const std::string> ids, std::size_t cap,
                         std::vector<std::string>& out,
                         std::unordered_set<std::string>& seen) {
    for (const std::string& id : ids) {
        if (out.size() >= cap) return;
        if (id.empty()) continue;
        if (seen.insert(id).second) out.push_back(id);
    }
}
}  // namespace detail

// Deduplicates one track-id list, keeping first occurrences in order,
// skipping empty ids, and capping the result at `cap` entries.
inline std::vector<std::string> dedupeTrackIds(
    std::span<const std::string> ids, std::size_t cap = kDefaultHistoryCap) {
    std::vector<std::string> out;
    std::unordered_set<std::string> seen;
    detail::appendUnique(ids, cap, out, seen);
    return out;
}

// Merges two histories (e.g. local + synced, or two profiles'): all of
// `first` in order, then ids from `second` not already present, capped.
// Put the list whose order should win (usually the newest-first local
// history) first.
inline std::vector<std::string> mergeTrackIds(
    std::span<const std::string> first, std::span<const std::string> second,
    std::size_t cap = kDefaultHistoryCap) {
    std::vector<std::string> out;
    std::unordered_set<std::string> seen;
    detail::appendUnique(first, cap, out, seen);
    detail::appendUnique(second, cap, out, seen);
    return out;
}

// Multi-list variant: earlier lists win order, later lists only contribute
// ids not seen yet.
inline std::vector<std::string> mergeTrackIdLists(
    const std::vector<std::vector<std::string>>& lists,
    std::size_t cap = kDefaultHistoryCap) {
    std::vector<std::string> out;
    std::unordered_set<std::string> seen;
    for (const std::vector<std::string>& list : lists) {
        detail::appendUnique(list, cap, out, seen);
        if (out.size() >= cap) break;
    }
    return out;
}

}  // namespace lyra_profiles
