#pragma once

// Pure Moments logic for Levi Music (Beta10).
//
// Header-only, no I/O: callers own persistence and image rendering. A
// moment is a captured card: cover, current lyric line, profile name,
// world context and date for the track that was playing. Moments are
// stored per profile, newest first, capped; the webui renders the card
// (and exports it as a PNG through the native bridge).
//
// Serialized form (line based, quoted strings via std::quoted):
//
//   LYRAMOM1
//   moment "<id>" <tsMs> "<trackId>" "<title>" "<artist>" "<art>"
//          "<lyric>" "<profileName>" "<context>"
//
// deserialize() is corrupt-safe: wrong header -> nullopt, malformed
// lines are skipped. Round-tripping is exact for accepted moments.

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace lyra_moments {

inline constexpr std::size_t kMaxMoments = 200;
inline constexpr std::string_view kFormatHeader = "LYRAMOM1";

struct Moment {
    std::string id;           // unique, caller-generated (see makeId)
    std::int64_t tsMs = 0;
    std::string trackId;
    std::string title;
    std::string artist;
    std::string art;          // cover URL (may be empty)
    std::string lyric;        // current lyric line at capture (may be empty)
    std::string profileName;
    std::string context;      // lyra_context::contextId, or "" if unknown

    bool operator==(const Moment&) const = default;
};

// Deterministic unique id from capture time + a per-session sequence.
inline std::string makeId(std::int64_t tsMs, std::uint64_t sequence) {
    return "m" + std::to_string(tsMs) + "-" + std::to_string(sequence);
}

namespace detail {
inline std::string clean(std::string_view text, std::size_t cap) {
    std::string out;
    out.reserve(std::min(text.size(), cap));
    for (char c : text) {
        if (out.size() >= cap) break;
        const auto byte = static_cast<unsigned char>(c);
        out.push_back(byte < 0x20 || byte == 0x7F ? ' ' : c);
    }
    while (!out.empty() &&
           (static_cast<unsigned char>(out.back()) & 0xC0) == 0x80) {
        out.pop_back();
    }
    if (!out.empty() && static_cast<unsigned char>(out.back()) >= 0xC0) {
        out.pop_back();
    }
    return out;
}
inline bool readQuoted(std::istream& input, std::string& value) {
    input >> std::ws;
    if (input.peek() != '"') return false;
    return static_cast<bool>(input >> std::quoted(value));
}
inline bool valid(const Moment& moment) {
    return !moment.id.empty() && moment.id.size() <= 64 && moment.tsMs > 0 &&
           moment.trackId.size() <= 350 && moment.title.size() <= 300 &&
           moment.artist.size() <= 200 && moment.art.size() <= 600 &&
           moment.lyric.size() <= 300 && moment.profileName.size() <= 80 &&
           moment.context.size() <= 16;
}
}  // namespace detail

class Store {
public:
    const std::vector<Moment>& moments() const { return moments_; }
    const Moment* find(std::string_view id) const {
        for (const Moment& moment : moments_) {
            if (moment.id == id) return &moment;
        }
        return nullptr;
    }

    // Adds a moment at the front (newest first). Fields are cleaned and
    // capped; an existing id is replaced. Returns false for an unusable
    // moment (no id/title/track). Oldest moments drop past the cap.
    bool add(Moment moment) {
        moment.title = detail::clean(moment.title, 300);
        moment.artist = detail::clean(moment.artist, 200);
        moment.lyric = detail::clean(moment.lyric, 300);
        moment.profileName = detail::clean(moment.profileName, 80);
        moment.context = detail::clean(moment.context, 16);
        if (moment.art.size() > 600) moment.art.clear();
        if (!detail::valid(moment) || moment.title.empty() ||
            moment.trackId.empty()) {
            return false;
        }
        std::erase_if(moments_, [&](const Moment& kept) {
            return kept.id == moment.id;
        });
        moments_.insert(moments_.begin(), std::move(moment));
        if (moments_.size() > kMaxMoments) moments_.resize(kMaxMoments);
        return true;
    }

    bool remove(std::string_view id) {
        const std::size_t before = moments_.size();
        std::erase_if(moments_,
                      [&](const Moment& kept) { return kept.id == id; });
        return moments_.size() != before;
    }

    std::string serialize() const {
        std::ostringstream out;
        out << kFormatHeader << '\n';
        for (const Moment& moment : moments_) {
            out << "moment " << std::quoted(moment.id) << ' ' << moment.tsMs
                << ' ' << std::quoted(moment.trackId) << ' '
                << std::quoted(moment.title) << ' '
                << std::quoted(moment.artist) << ' ' << std::quoted(moment.art)
                << ' ' << std::quoted(moment.lyric) << ' '
                << std::quoted(moment.profileName) << ' '
                << std::quoted(moment.context) << '\n';
        }
        return out.str();
    }

    static std::optional<Store> deserialize(std::string_view text) {
        if (text.empty() || text.size() > 2'000'000) return std::nullopt;
        Store store;
        bool headerSeen = false;
        std::size_t start = 0;
        while (start < text.size()) {
            const std::size_t newline = text.find('\n', start);
            std::string_view line = newline == std::string_view::npos
                                        ? text.substr(start)
                                        : text.substr(start, newline - start);
            if (line.ends_with('\r')) line.remove_suffix(1);
            start = newline == std::string_view::npos ? text.size()
                                                      : newline + 1;
            if (line.empty()) continue;
            if (!headerSeen) {
                if (line != kFormatHeader) return std::nullopt;
                headerSeen = true;
                continue;
            }
            std::istringstream input{std::string(line)};
            std::string op, tsToken;
            Moment moment;
            if (!(input >> op) || op != "moment" ||
                !detail::readQuoted(input, moment.id) ||
                !(input >> tsToken)) {
                continue;
            }
            const auto parsed = std::from_chars(
                tsToken.data(), tsToken.data() + tsToken.size(), moment.tsMs);
            if (parsed.ec != std::errc{} ||
                parsed.ptr != tsToken.data() + tsToken.size()) {
                continue;
            }
            if (!detail::readQuoted(input, moment.trackId) ||
                !detail::readQuoted(input, moment.title) ||
                !detail::readQuoted(input, moment.artist) ||
                !detail::readQuoted(input, moment.art) ||
                !detail::readQuoted(input, moment.lyric) ||
                !detail::readQuoted(input, moment.profileName) ||
                !detail::readQuoted(input, moment.context)) {
                continue;
            }
            input >> std::ws;
            if (!input.eof() || !detail::valid(moment) ||
                moment.title.empty() || moment.trackId.empty() ||
                store.find(moment.id) != nullptr ||
                store.moments_.size() >= kMaxMoments) {
                continue;
            }
            store.moments_.push_back(std::move(moment));
        }
        if (!headerSeen) return std::nullopt;
        std::stable_sort(store.moments_.begin(), store.moments_.end(),
                         [](const Moment& a, const Moment& b) {
                             return a.tsMs > b.tsMs;
                         });
        return store;
    }

    bool operator==(const Store& other) const {
        return moments_ == other.moments_;
    }

private:
    std::vector<Moment> moments_;  // newest first
};

}  // namespace lyra_moments
