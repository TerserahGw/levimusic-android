#pragma once

// Pure profile-registry logic for Levi Music multi-profile support.
//
// Header-only, no I/O, no platform dependencies: callers own persistence
// (reading/writing the serialized form). Profiles are local only; there is
// no account login (removed in Beta9).
// A registry always holds 1..kMaxProfiles profiles and exactly one active
// profile; every mutator validates and leaves the registry unchanged on
// failure.
//
// Serialized form (line based, quoted string fields via std::quoted, in the
// same style as the other .dat files, e.g. LyraLibraryStorage.hpp):
//
//   LYRAPROF2 <count> "<activeId>"
//   "<id>" "<name>" <color> <icon> <autoDownload:0|1>
//   ... exactly <count> profile lines ...
//
// deserialize() also accepts the Beta8 LYRAPROF1 form
// ("<id>" "<name>" <color> <linked> "<syncStatus>" <lastSyncMs>
// <autoDownload>); the account fields are parsed and discarded, icon=0.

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
inline constexpr int kMinIcon = 0;
inline constexpr int kMaxIcon = 31;  // avatar icon index, UI-defined
inline constexpr std::string_view kDefaultProfileId = "aurelis";
inline constexpr std::string_view kDefaultProfileName = "Aurelis User";
inline constexpr std::string_view kFormatHeader = "LYRAPROF2";
inline constexpr std::string_view kLegacyFormatHeader = "LYRAPROF1";
inline constexpr std::size_t kDefaultHistoryCap = 1000;

struct Profile {
    std::string id;
    std::string name;
    int color = 0;  // palette index, kMinColor..kMaxColor
    int icon = 0;   // avatar icon index, kMinIcon..kMaxIcon
    bool autoDownload = false;  // auto-download newly imported tracks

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

inline bool isValidIcon(int icon) { return icon >= kMinIcon && icon <= kMaxIcon; }

inline bool isValidProfile(const Profile& profile) {
    return isValidId(profile.id) && isValidName(profile.name) &&
           isValidColor(profile.color) && isValidIcon(profile.icon);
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
    InvalidState, // reserved; kept for source compatibility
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

    Status add(std::string id, std::string name, int color = 0, int icon = 0) {
        Profile profile;
        profile.id = std::move(id);
        profile.name = std::move(name);
        profile.color = color;
        profile.icon = icon;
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

    Status setIcon(std::string_view id, int icon) {
        if (!isValidIcon(icon)) return Status::InvalidProfile;
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        profile->icon = icon;
        return Status::Ok;
    }

    Status setAutoDownload(std::string_view id, bool autoDownload) {
        Profile* profile = findMutable(id);
        if (profile == nullptr) return Status::NotFound;
        profile->autoDownload = autoDownload;
        return Status::Ok;
    }

    std::string serialize() const {
        std::ostringstream out;
        out << kFormatHeader << ' ' << profiles_.size() << ' '
            << std::quoted(activeId_) << '\n';
        for (const Profile& profile : profiles_) {
            out << std::quoted(profile.id) << ' ' << std::quoted(profile.name) << ' '
                << profile.color << ' ' << profile.icon << ' '
                << (profile.autoDownload ? 1 : 0) << '\n';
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
        if (!(header >> magic) ||
            (magic != kFormatHeader && magic != kLegacyFormatHeader)) {
            return std::nullopt;
        }
        const bool legacy = magic == kLegacyFormatHeader;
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
            if (!detail::readQuoted(line, profile.id) ||
                !detail::readQuoted(line, profile.name) ||
                !detail::readInt(line, color, kMinColor, kMaxColor)) {
                return std::nullopt;
            }
            profile.color = static_cast<int>(color);
            if (legacy) {
                // Beta8 account fields: validate shape, then discard.
                bool linked = false;
                std::string syncStatus;
                std::int64_t lastSync = 0;
                if (!detail::readBool(line, linked) ||
                    !detail::readQuoted(line, syncStatus) ||
                    !detail::readInt(line, lastSync, 0, 253402300799999LL) ||
                    !detail::readBool(line, profile.autoDownload) ||
                    !detail::atEnd(line)) {
                    return std::nullopt;
                }
            } else {
                std::int64_t icon = 0;
                if (!detail::readInt(line, icon, kMinIcon, kMaxIcon) ||
                    !detail::readBool(line, profile.autoDownload) ||
                    !detail::atEnd(line)) {
                    return std::nullopt;
                }
                profile.icon = static_cast<int>(icon);
            }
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
