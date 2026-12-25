#pragma once

// Pure Context Mix + recap logic for Levi Music (Beta10).
//
// Header-only, no I/O, no platform dependencies: callers own persistence
// and signal sampling. A play is recorded with the world context sampled
// when the track started (cave / underwater / flight-gliding / open sky /
// night, plus cinematic-AFK as a secondary flag). Context mixes are the
// per-context auto playlists ordered by context play count; the recap
// aggregates the retained play events over a trailing window.
//
// Serialized form (line based, quoted strings via std::quoted, same style
// as Profiles.hpp / LyraLibraryStorage.hpp):
//
//   LYRACTX1
//   track "<id>" "<title>" "<artist>" "<art>" <cave> <underwater>
//         <flight> <open> <night> <afk> <firstPlayedMs> <lastPlayedMs>
//   event <tsMs> "<id>" <context:-1..4> <hour:0..23> <afk:0|1>
//
// deserialize() is corrupt-safe: a wrong header yields nullopt, while
// individual malformed lines are skipped so one bad record never wipes
// the whole history. Round-tripping serialize()->deserialize() is exact
// for anything record() accepted.

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lyra_context {

enum class Context : int {
    Cave = 0,
    Underwater = 1,
    Flight = 2,
    OpenSky = 3,
    Night = 4,
    CinematicAfk = 5,
    // 1.9.9: Special Environment plays, secondary flag like AFK (never
    // primary, not a mix). Appended so old serialized counts stay valid.
    Special = 6,
};
inline constexpr int kContextCount = 7;
// Mixes exposed as auto playlists (AFK is a secondary flag, not a mix).
inline constexpr int kMixCount = 5;
inline constexpr std::size_t kMaxTracks = 5000;
inline constexpr std::size_t kMaxEvents = 5000;
inline constexpr std::size_t kMixLimit = 50;
inline constexpr int kMaxCount = 1000000;
inline constexpr std::int64_t kEventRetentionMs = 62LL * 24 * 3600 * 1000;
inline constexpr std::string_view kFormatHeader = "LYRACTX1";

inline std::string_view contextId(Context context) {
    switch (context) {
        case Context::Cave: return "cave";
        case Context::Underwater: return "underwater";
        case Context::Flight: return "flight";
        case Context::OpenSky: return "open";
        case Context::Night: return "night";
        case Context::CinematicAfk: return "afk";
        case Context::Special: return "special";
    }
    return "open";
}
inline std::string_view contextLabel(Context context) {
    switch (context) {
        case Context::Cave: return "Cave";
        case Context::Underwater: return "Underwater";
        case Context::Flight: return "Flight";
        case Context::OpenSky: return "Open Sky";
        case Context::Night: return "Night";
        case Context::CinematicAfk: return "Cinematic AFK";
        case Context::Special: return "Special Environment";
    }
    return "Open Sky";
}
inline std::string mixName(Context context) {
    return std::string(contextLabel(context)) + " Mix";
}
inline std::optional<Context> contextFromId(std::string_view id) {
    for (int i = 0; i < kContextCount; ++i) {
        const auto context = static_cast<Context>(i);
        if (contextId(context) == id) return context;
    }
    return std::nullopt;
}
// Beta10 night convention (see NewEnvironments.hpp): local clock.
inline bool isNightHour(int hour) { return hour >= 19 || hour < 5; }

// Raw signals sampled by the caller at track start. `known` means the
// terrain probe produced a fresh sample; without it no primary context
// is fabricated (night/AFK can still be recorded on their own).
struct Signals {
    bool known = false;
    bool cave = false;
    bool underwater = false;
    bool gliding = false;
    bool night = false;
    bool cinematicAfk = false;
    bool special = false;  // 1.9.9 Special Environment was active
};

// Primary context priority: underwater > cave > flight > night > open.
inline std::optional<Context> classify(const Signals& signals) {
    if (signals.underwater) return Context::Underwater;
    if (signals.cave) return Context::Cave;
    if (signals.gliding) return Context::Flight;
    if (!signals.known) {
        // Night is clock-based and trustworthy without the terrain probe.
        if (signals.night) return Context::Night;
        return std::nullopt;
    }
    if (signals.night) return Context::Night;
    return Context::OpenSky;
}

struct TrackEntry {
    std::string id;
    std::string title;
    std::string artist;
    std::string art;
    std::array<int, kContextCount> counts{};
    std::int64_t firstPlayedMs = 0;
    std::int64_t lastPlayedMs = 0;

    int count(Context context) const { return counts[std::size_t(context)]; }
    int total() const {
        int sum = 0;
        for (int n : counts) sum += n;
        return sum;
    }
    bool operator==(const TrackEntry&) const = default;
};

struct Event {
    std::int64_t tsMs = 0;
    std::string trackId;
    int context = -1;  // primary Context value (0..4), or -1 when unknown
    int hour = 0;      // local hour 0..23 at play time
    bool cinematicAfk = false;
    bool special = false;
    bool operator==(const Event&) const = default;
};

namespace detail {
// Truncate to at most `cap` bytes without splitting a UTF-8 sequence or
// leaving control characters that would break the line format.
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
        out.pop_back();  // dangling lead byte
    }
    return out;
}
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
    return result.ec == std::errc{} &&
           result.ptr == token.data() + token.size() && value >= low &&
           value <= high;
}
inline bool atEnd(std::istream& input) {
    input >> std::ws;
    return input.eof();
}
}  // namespace detail

class Store {
public:
    const std::map<std::string, TrackEntry>& tracks() const { return tracks_; }
    const std::vector<Event>& events() const { return events_; }
    const TrackEntry* find(std::string_view id) const {
        const auto it = tracks_.find(std::string(id));
        return it == tracks_.end() ? nullptr : &it->second;
    }

    // Records one play. Returns false only for an unusable track id.
    // `primary` may be nullopt (unknown context); the AFK flag is counted
    // separately so a cinematic session still lands in its world mix.
    bool record(std::string_view id, std::string_view title,
                std::string_view artist, std::string_view art,
                std::optional<Context> primary, bool cinematicAfk,
                std::int64_t tsMs, int hour, bool special = false) {
        if (id.empty() || id.size() > 350) return false;
        if (primary == Context::CinematicAfk) {  // AFK is never primary
            primary = std::nullopt;
            cinematicAfk = true;
        }
        if (primary == Context::Special) {  // Special is never primary
            primary = std::nullopt;
            special = true;
        }
        if (tsMs <= 0) tsMs = 1;
        hour = std::clamp(hour, 0, 23);
        auto it = tracks_.find(std::string(id));
        if (it == tracks_.end()) {
            if (tracks_.size() >= kMaxTracks) evictOne();
            TrackEntry entry;
            entry.id = std::string(id);
            entry.firstPlayedMs = tsMs;
            it = tracks_.emplace(entry.id, std::move(entry)).first;
        }
        TrackEntry& entry = it->second;
        if (!title.empty()) entry.title = detail::clean(title, 300);
        if (!artist.empty()) entry.artist = detail::clean(artist, 200);
        if (!art.empty() && art.size() <= 600) entry.art = std::string(art);
        if (entry.firstPlayedMs <= 0 || tsMs < entry.firstPlayedMs) {
            entry.firstPlayedMs = tsMs;
        }
        entry.lastPlayedMs = std::max(entry.lastPlayedMs, tsMs);
        if (primary) bump(entry, *primary);
        if (cinematicAfk) bump(entry, Context::CinematicAfk);
        if (special) bump(entry, Context::Special);
        events_.push_back(Event{tsMs, entry.id,
                                primary ? static_cast<int>(*primary) : -1,
                                hour, cinematicAfk, special});
        prune(tsMs);
        return true;
    }

    // Drops events older than the retention window and caps the log.
    void prune(std::int64_t nowMs) {
        const std::int64_t floor = nowMs - kEventRetentionMs;
        std::erase_if(events_,
                      [floor](const Event& e) { return e.tsMs < floor; });
        if (events_.size() > kMaxEvents) {
            events_.erase(events_.begin(),
                          events_.begin() +
                              static_cast<std::ptrdiff_t>(events_.size() -
                                                          kMaxEvents));
        }
    }

    // One context mix: tracks with count > 0, most context plays first,
    // then most recently played, then title for determinism.
    std::vector<const TrackEntry*> mix(Context context,
                                       std::size_t limit = kMixLimit) const {
        std::vector<const TrackEntry*> out;
        for (const auto& [id, entry] : tracks_) {
            (void)id;
            if (entry.count(context) > 0) out.push_back(&entry);
        }
        std::sort(out.begin(), out.end(),
                  [context](const TrackEntry* a, const TrackEntry* b) {
                      if (a->count(context) != b->count(context)) {
                          return a->count(context) > b->count(context);
                      }
                      if (a->lastPlayedMs != b->lastPlayedMs) {
                          return a->lastPlayedMs > b->lastPlayedMs;
                      }
                      return a->title < b->title;
                  });
        if (out.size() > limit) out.resize(limit);
        return out;
    }

    int contextPlays(Context context) const {
        long long sum = 0;
        for (const auto& [id, entry] : tracks_) {
            (void)id;
            sum += entry.count(context);
        }
        return static_cast<int>(std::min<long long>(sum, kMaxCount));
    }

    std::string serialize() const {
        std::ostringstream out;
        out << kFormatHeader << '\n';
        for (const auto& [id, entry] : tracks_) {
            (void)id;
            out << "track " << std::quoted(entry.id) << ' '
                << std::quoted(entry.title) << ' '
                << std::quoted(entry.artist) << ' ' << std::quoted(entry.art);
            for (int n : entry.counts) out << ' ' << n;
            out << ' ' << entry.firstPlayedMs << ' ' << entry.lastPlayedMs
                << '\n';
        }
        for (const Event& event : events_) {
            out << "event " << event.tsMs << ' ' << std::quoted(event.trackId)
                << ' ' << event.context << ' ' << event.hour << ' '
                << (event.cinematicAfk ? 1 : 0) << ' '
                << (event.special ? 1 : 0) << '\n';
        }
        return out.str();
    }

    // Corrupt-safe inverse of serialize(): wrong header -> nullopt;
    // malformed lines are skipped, valid records are kept.
    static std::optional<Store> deserialize(std::string_view text) {
        if (text.empty() || text.size() > 4'000'000) return std::nullopt;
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
            std::string op;
            if (!(input >> op)) continue;
            if (op == "track") {
                TrackEntry entry;
                bool ok = detail::readQuoted(input, entry.id) &&
                          detail::readQuoted(input, entry.title) &&
                          detail::readQuoted(input, entry.artist) &&
                          detail::readQuoted(input, entry.art);
                // Counts then first/last: pre-1.9.9 lines carry 6
                // counts, current lines 7 (Special appended).
                std::vector<std::int64_t> numbers;
                std::int64_t number = 0;
                while (ok && detail::readInt(input, number, 0, INT64_MAX / 2))
                    numbers.push_back(number);
                ok = ok && detail::atEnd(input) &&
                     (numbers.size() == std::size_t(kContextCount) + 2 ||
                      numbers.size() == std::size_t(kContextCount) + 1);
                std::int64_t first = 0, last = 0;
                if (ok) {
                    const std::size_t counts = numbers.size() - 2;
                    for (std::size_t i = 0; i < counts; ++i) {
                        if (numbers[i] > kMaxCount) ok = false;
                        entry.counts[i] = static_cast<int>(numbers[i]);
                    }
                    first = numbers[counts];
                    last = numbers[counts + 1];
                }
                if (!ok || entry.id.empty() || entry.id.size() > 350 ||
                    entry.title.size() > 300 || entry.artist.size() > 200 ||
                    entry.art.size() > 600) {
                    continue;
                }
                entry.firstPlayedMs = first;
                entry.lastPlayedMs = last;
                auto it = store.tracks_.find(entry.id);
                if (it == store.tracks_.end()) {
                    if (store.tracks_.size() < kMaxTracks) {
                        store.tracks_.emplace(entry.id, std::move(entry));
                    }
                } else {
                    // Duplicate line (hand-edited file): keep the larger
                    // counts and the wider played range.
                    TrackEntry& kept = it->second;
                    for (int i = 0; i < kContextCount; ++i) {
                        kept.counts[std::size_t(i)] =
                            std::max(kept.counts[std::size_t(i)],
                                     entry.counts[std::size_t(i)]);
                    }
                    if (kept.title.empty()) kept.title = entry.title;
                    if (kept.artist.empty()) kept.artist = entry.artist;
                    if (kept.art.empty()) kept.art = entry.art;
                    kept.firstPlayedMs =
                        kept.firstPlayedMs > 0 && entry.firstPlayedMs > 0
                            ? std::min(kept.firstPlayedMs, entry.firstPlayedMs)
                            : std::max(kept.firstPlayedMs, entry.firstPlayedMs);
                    kept.lastPlayedMs =
                        std::max(kept.lastPlayedMs, entry.lastPlayedMs);
                }
            } else if (op == "event") {
                Event event;
                std::int64_t ts = 0, context = -1, hour = 0, afk = 0, sp = 0;
                const bool headOk =
                    detail::readInt(input, ts, 1, INT64_MAX / 2) &&
                    detail::readQuoted(input, event.trackId) &&
                    detail::readInt(input, context, -1, kMixCount - 1) &&
                    detail::readInt(input, hour, 0, 23) &&
                    detail::readInt(input, afk, 0, 1);
                // Trailing Special flag is optional (pre-1.9.9 lines).
                const bool tailOk = headOk &&
                    (detail::atEnd(input) ||
                     (detail::readInt(input, sp, 0, 1) &&
                      detail::atEnd(input)));
                if (tailOk && !event.trackId.empty() &&
                    event.trackId.size() <= 350 &&
                    store.events_.size() < kMaxEvents) {
                    event.tsMs = ts;
                    event.context = static_cast<int>(context);
                    event.hour = static_cast<int>(hour);
                    event.cinematicAfk = afk != 0;
                    event.special = sp != 0;
                    store.events_.push_back(std::move(event));
                }
            }
            // Unknown ops are skipped for forward compatibility.
        }
        if (!headerSeen) return std::nullopt;
        std::stable_sort(store.events_.begin(), store.events_.end(),
                         [](const Event& a, const Event& b) {
                             return a.tsMs < b.tsMs;
                         });
        return store;
    }

    bool operator==(const Store& other) const {
        return tracks_ == other.tracks_ && events_ == other.events_;
    }

private:
    static void bump(TrackEntry& entry, Context context) {
        int& n = entry.counts[std::size_t(context)];
        n = std::min(kMaxCount, n + 1);
    }
    // At capacity, drop the least-played, least-recent track so new
    // listening always records. Its events stay (recap titles resolve
    // only while the track entry exists).
    void evictOne() {
        auto victim = tracks_.end();
        for (auto it = tracks_.begin(); it != tracks_.end(); ++it) {
            if (victim == tracks_.end() ||
                it->second.total() < victim->second.total() ||
                (it->second.total() == victim->second.total() &&
                 it->second.lastPlayedMs < victim->second.lastPlayedMs)) {
                victim = it;
            }
        }
        if (victim != tracks_.end()) tracks_.erase(victim);
    }

    std::map<std::string, TrackEntry> tracks_;
    std::vector<Event> events_;
};

// --------------------------------------------------------------- recap

struct Recap {
    long long minutes = 0;      // supplied by the caller's listening days
    int plays = 0;              // events inside the window
    std::string topTrack;
    std::string topArtist;
    std::string favoriteContext;  // contextId of the leading primary context
    int peakHour = -1;            // local hour with most plays, -1 if none
    int newTracks = 0;            // first played inside the window
    int afkPlays = 0;             // cinematic-AFK plays inside the window
    int specialPlays = 0;         // Special Environment plays in window
    std::array<int, kContextCount> contextPlays{};
};

// Aggregates events in (nowMs - windowDays, nowMs]. Minutes come from the
// existing per-day listening buckets, which the caller sums for the same
// window; everything else derives from the event log.
inline Recap recap(const Store& store, std::int64_t nowMs, int windowDays,
                   long long minutes) {
    Recap out;
    out.minutes = std::max(0LL, minutes);
    const std::int64_t floor =
        nowMs - static_cast<std::int64_t>(std::max(1, windowDays)) * 24 *
                    3600 * 1000;
    std::map<std::string, int> trackPlays, artistPlays;
    std::map<std::string, std::int64_t> trackLast;
    std::array<int, 24> hours{};
    std::map<std::string, bool> seenInWindow;
    for (const Event& event : store.events()) {
        if (event.tsMs <= floor || event.tsMs > nowMs) continue;
        ++out.plays;
        hours[std::size_t(event.hour)]++;
        if (event.context >= 0 && event.context < kMixCount) {
            out.contextPlays[std::size_t(event.context)]++;
        }
        if (event.cinematicAfk) {
            out.contextPlays[std::size_t(Context::CinematicAfk)]++;
            ++out.afkPlays;
        }
        if (event.special) {
            out.contextPlays[std::size_t(Context::Special)]++;
            ++out.specialPlays;
        }
        seenInWindow[event.trackId] = true;
        trackPlays[event.trackId]++;
        trackLast[event.trackId] =
            std::max(trackLast[event.trackId], event.tsMs);
        if (const TrackEntry* entry = store.find(event.trackId);
            entry && !entry->artist.empty()) {
            artistPlays[entry->artist]++;
        }
    }

    int bestTrackPlays = 0;
    std::int64_t bestTrackLast = 0;
    for (const auto& [id, plays] : trackPlays) {
        const TrackEntry* entry = store.find(id);
        if (!entry || entry->title.empty()) continue;
        if (plays > bestTrackPlays ||
            (plays == bestTrackPlays && trackLast[id] > bestTrackLast)) {
            bestTrackPlays = plays;
            bestTrackLast = trackLast[id];
            out.topTrack = entry->title;
        }
    }
    int bestArtistPlays = 0;
    for (const auto& [artist, plays] : artistPlays) {
        if (plays > bestArtistPlays) {
            bestArtistPlays = plays;
            out.topArtist = artist;
        }
    }
    int bestContext = 0;
    for (int i = 0; i < kMixCount; ++i) {
        if (out.contextPlays[std::size_t(i)] > bestContext) {
            bestContext = out.contextPlays[std::size_t(i)];
            out.favoriteContext =
                std::string(contextId(static_cast<Context>(i)));
        }
    }
    int bestHourPlays = 0;
    for (int hour = 0; hour < 24; ++hour) {
        if (hours[std::size_t(hour)] > bestHourPlays) {
            bestHourPlays = hours[std::size_t(hour)];
            out.peakHour = hour;
        }
    }
    for (const auto& [id, seen] : seenInWindow) {
        (void)seen;
        const TrackEntry* entry = store.find(id);
        if (entry && entry->firstPlayedMs > floor &&
            entry->firstPlayedMs <= nowMs) {
            ++out.newTracks;
        }
    }
    return out;
}

}  // namespace lyra_context
