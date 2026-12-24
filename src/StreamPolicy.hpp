#pragma once

// Pure stream-reliability policy for Levi Music (Beta15, Beta16 hotfix).
//
// Header-only, no I/O, no JNI: the worker in LeviMusic.cpp owns the
// embedded engine / MediaPlayer calls and asks this header what to do
// next. Keeping the decisions here makes them smoke-testable on the
// host (tests/stream_policy_smoke.cpp) and keeps the huge worker free
// of magic numbers.
//
// Policy summary:
//  * One online path: the embedded engine. Retries escalate
//    re-resolve (fresh stream URLs) -> temporary quality drop ->
//    offline file -> give up. At most kMaxRetries retries per start.
//  * A pending (loading) start that produces no ready/error state
//    within timeoutMs() is treated as a failure and retried instead
//    of hanging forever.
//  * Resolved stream URLs are cached briefly (kUrlCacheTtlMs) so
//    seek / resume-after-pause / retry reuse them instead of paying
//    a fresh resolve; the TTL stays short because the URLs expire.
//  * Next-track prefetch starts early (prefetchWindowMs) so the
//    resolve overlaps the tail of the current track.
//  * Rapid transport input is coalesced by the caller (queued
//    Next/Previous/Seek/Select jobs collapse to the latest intent);
//    minStartIntervalMs() bounds how often a new stream start may
//    replace a still-pending one for the *same* track.
//  * Listening credit tolerates worker stalls (blocking embedded
//    calls) up to kListeningCreditCapMs per tick; the old 1s cap
//    silently dropped listening time whenever a tick ran long,
//    which could leave the weekly recap at 0 min despite plays.

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace lyra_stream {

// How a (re)start attempt obtains audio.
enum class Path {
    Embedded,     // embedded engine start (primary online path)
    Reresolve,    // fresh embedded resolve -> direct stream URLs
    LowerQuality, // embedded start with a temporary quality drop
    OfflineFile,  // downloaded/local file for the same track
    GiveUp,
};

inline constexpr int kMaxRetries = 3;
inline constexpr std::int64_t kUrlCacheTtlMs = 5 * 60 * 1000;
inline constexpr std::size_t kUrlCacheCapacity = 8;
inline constexpr std::int64_t kLongPauseMs = 10 * 60 * 1000;
inline constexpr std::int64_t kListeningCreditCapMs = 5000;

// Path for retry number `retry` (1 = first retry after the initial
// failure). Offline file is only offered when one exists; without it
// the last retry is a second lower-quality embedded attempt is *not*
// useful, so we give up after the quality drop instead of looping.
inline constexpr Path retryPath(int retry, bool hasOfflineFile) {
    if (retry <= 0) return Path::Embedded;
    if (retry == 1) return Path::Reresolve;
    if (retry == 2) return Path::LowerQuality;
    if (retry == 3 && hasOfflineFile) return Path::OfflineFile;
    return Path::GiveUp;
}

inline constexpr bool canRetry(int retriesDone, bool hasOfflineFile) {
    return retriesDone < kMaxRetries &&
           retryPath(retriesDone + 1, hasOfflineFile) != Path::GiveUp;
}

// Delay before retry `retry` (1-based). Short and bounded: the user
// is waiting on a tap, so no long exponential tail.
inline constexpr int backoffMs(int retry) {
    if (retry <= 1) return 400;
    if (retry == 2) return 1200;
    return 2500;
}

// How long a pending start (attempt 0 = initial) may stay in the
// loading state before it counts as failed.
//
// Beta16: these must stay ABOVE the embedded Java deadlines for one
// generation (PlaybackRecovery resolve 35s + prepare 20s = 55s, plus
// its bounded recoveries). Beta15 used 20s/12s, which cancelled valid
// cold resolves on device before Java could succeed or report its own
// error -- a previous-track play then failed even though the embedded
// path was still working. Attempt 0 gets 62s, retries 58s (the engine
// is warm but the same Java deadlines apply); the offline-file attempt
// is local, so 30s is ample.
inline constexpr std::int64_t kJavaResolveDeadlineMs = 35000;
inline constexpr std::int64_t kJavaPrepareDeadlineMs = 20000;
inline constexpr std::int64_t timeoutMs(int attempt) {
    if (attempt <= 0) return 62000;
    if (attempt == 1) return 58000;
    if (attempt == 2) return 58000;
    return 30000;
}

inline constexpr bool pendingTimedOut(std::int64_t elapsedMs, int attempt) {
    return elapsedMs >= timeoutMs(attempt);
}

// Beta16: a discovery result that arrives stale (ticket/epoch no
// longer current) must not leave catalogBusy stuck on. It clears the
// busy flag only when no newer search is pending (queued job or live
// ticket); when a newer search owns the flag, the stale result is
// dropped without touching it.
inline constexpr bool staleDiscoveryClearsBusy(bool stale,
                                               bool newerPending) {
    return stale && !newerPending;
}

// Temporary quality for the LowerQuality retry. Quality scale is the
// existing audioQuality setting: 0 Auto / 1 Low / 2 Normal / 3 High.
// Auto and High/Normal drop to Low; already-Low stays Low.
inline constexpr int droppedQuality(int quality) {
    (void)quality;
    return 1;
}

inline const char* pathName(Path path) {
    switch (path) {
        case Path::Embedded: return "embedded";
        case Path::Reresolve: return "re-resolve";
        case Path::LowerQuality: return "lower-quality";
        case Path::OfflineFile: return "offline-file";
        case Path::GiveUp: return "failed";
    }
    return "embedded";
}

// User-visible status for a retry (toast in Modern UI, info line in
// Classic). `retry` is 1-based; 0 means the initial attempt.
inline std::string statusText(Path path, int retry) {
    if (retry <= 0) return "Preparing stream...";
    const std::string suffix = " (retry " + std::to_string(retry) + "/" +
                               std::to_string(kMaxRetries) + ")";
    switch (path) {
        case Path::Reresolve: return "Stream hiccup - re-resolving" + suffix;
        case Path::LowerQuality:
            return "Stream slow - lowering quality" + suffix;
        case Path::OfflineFile:
            return "Stream unavailable - playing offline file" + suffix;
        case Path::GiveUp:
            return "Stream failed - check network and retry";
        case Path::Embedded: return "Preparing stream..." + suffix;
    }
    return "Preparing stream...";
}

inline std::string timeoutText(int retry) {
    return "Stream timed out - retrying (" + std::to_string(retry) + "/" +
           std::to_string(kMaxRetries) + ")";
}

// Early next-track resolve/prefetch window: how much of the current
// track may remain when prefetch starts. Performance profile starts
// earliest; Efficiency stays late to save battery/data. Crossfade
// needs the next track ready before the fade, so it widens the
// window to fade + 30s of resolve headroom.
inline constexpr int prefetchWindowMs(int engineProfile, bool crossfade,
                                      int crossfadeSeconds) {
    int window = engineProfile >= 2 ? 120000 : engineProfile == 1 ? 90000
                                                                  : 45000;
    if (crossfade) {
        window = std::max(window, std::clamp(crossfadeSeconds, 1, 10) * 1000 +
                                      30000);
    }
    return window;
}

inline constexpr bool shouldPrefetch(int remainingMs, int durationMs,
                                     int engineProfile, bool crossfade,
                                     int crossfadeSeconds, bool smartPrefetch) {
    if (!smartPrefetch && !crossfade) return false;
    if (engineProfile == 0 && !crossfade) return false;
    if (remainingMs <= 0) return false;
    if (remainingMs <= prefetchWindowMs(engineProfile, crossfade,
                                        crossfadeSeconds)) {
        return true;
    }
    // Short tracks: start at the halfway point even if that is
    // earlier than the fixed window.
    return durationMs > 0 && durationMs < 120000 &&
           remainingMs <= durationMs / 2;
}

// Minimum spacing between stream starts for the same track; a
// duplicate start inside this window is a no-op (double tap /
// coalesced job), a different track always wins immediately.
inline constexpr std::int64_t minStartIntervalMs() { return 350; }

inline constexpr bool duplicateStart(bool sameTrack, bool pending,
                                     std::int64_t sinceLastStartMs) {
    return sameTrack && pending && sinceLastStartMs >= 0 &&
           sinceLastStartMs < minStartIntervalMs();
}

inline constexpr bool longPause(std::int64_t pausedMs) {
    return pausedMs >= kLongPauseMs;
}

// Resume after a pause: reuse the loaded stream when the player
// still holds it (even after a long pause); only re-resolve when
// the stream is gone/failed/ended. Re-resolving a healthy loaded
// stream is what made long-pause resume slow and flaky.
inline constexpr bool reuseAfterPause(bool loadedPaused, bool failed,
                                      bool ended) {
    return loadedPaused && !failed && !ended;
}

// Listening-time credit for one worker tick. Credit only while
// playing on both sides of the tick; cap the credited span so a
// long stall (or a pause the worker slept through) cannot invent
// hours, but do not cap at the nominal 100ms tick either.
inline constexpr std::int64_t listeningCreditMs(std::int64_t elapsedMs,
                                                bool wasPlaying,
                                                bool isPlaying) {
    if (!wasPlaying || !isPlaying || elapsedMs <= 0) return 0;
    return std::min(elapsedMs, kListeningCreditCapMs);
}

// Estimate listening minutes from play-event timestamps when the
// per-day buckets have no data for the window (sessions recorded
// before the credit fix, or a lost listening file). Each play
// contributes the gap to the next play capped at 12 minutes; the
// last play in the window contributes a typical 3 minutes. This is
// only a fallback: callers prefer recorded buckets when present.
inline long long estimateMinutesFromEvents(
    const std::vector<std::int64_t>& eventTsMs, std::int64_t nowMs,
    int windowDays) {
    const std::int64_t floor =
        nowMs - static_cast<std::int64_t>(std::max(1, windowDays)) * 24 *
                    3600 * 1000;
    std::vector<std::int64_t> inside;
    for (std::int64_t ts : eventTsMs) {
        if (ts > floor && ts <= nowMs) inside.push_back(ts);
    }
    if (inside.empty()) return 0;
    std::sort(inside.begin(), inside.end());
    constexpr std::int64_t kGapCapMs = 12 * 60 * 1000;
    std::int64_t totalMs = 3 * 60 * 1000;  // last play
    for (std::size_t i = 1; i < inside.size(); ++i) {
        totalMs += std::min(inside[i] - inside[i - 1], kGapCapMs);
    }
    return static_cast<long long>(totalMs / 60000);
}

// Short-lived cache of resolved stream URLs per track id (LRU,
// bounded). URLs are signed/expiring, hence the short TTL; a stale
// entry is treated as absent so callers re-resolve.
//
// Beta16: empty / no-URL replies are never stored or served. A failed
// resolve must not poison the cache so the next play "hits" an empty
// entry and fails instantly without re-resolving; putting an empty
// reply also drops any older entry for that id.
class UrlCache {
public:
    static bool usableUrl(const std::string& url) {
        return url.rfind("https://", 0) == 0 && url.size() <= 16000;
    }

    void put(const std::string& id, std::vector<std::string> urls,
             std::int64_t nowMs) {
        if (id.empty()) return;
        std::erase_if(urls, [](const std::string& url) {
            return !usableUrl(url);
        });
        erase(id);
        if (urls.empty()) return;
        entries_.push_back(Entry{id, std::move(urls), nowMs});
        prune(nowMs);
        while (entries_.size() > kUrlCacheCapacity) {
            entries_.erase(entries_.begin());
        }
    }

    // Fresh URLs for `id`, or empty when absent/expired. A hit
    // refreshes LRU order but not the expiry (the URL still ages).
    std::vector<std::string> get(const std::string& id, std::int64_t nowMs) {
        prune(nowMs);
        for (std::size_t i = 0; i < entries_.size(); ++i) {
            if (entries_[i].id == id) {
                // Never serve an empty/no-URL entry, however it got in.
                std::erase_if(entries_[i].urls, [](const std::string& url) {
                    return !usableUrl(url);
                });
                if (entries_[i].urls.empty()) {
                    entries_.erase(entries_.begin() +
                                   static_cast<std::ptrdiff_t>(i));
                    return {};
                }
                Entry hit = entries_[i];
                entries_.erase(entries_.begin() +
                               static_cast<std::ptrdiff_t>(i));
                entries_.push_back(hit);
                return hit.urls;
            }
        }
        return {};
    }

    void invalidate(const std::string& id) { erase(id); }
    void clear() { entries_.clear(); }
    std::size_t size() const { return entries_.size(); }

private:
    struct Entry {
        std::string id;
        std::vector<std::string> urls;
        std::int64_t storedMs = 0;
    };
    void erase(const std::string& id) {
        std::erase_if(entries_,
                      [&](const Entry& e) { return e.id == id; });
    }
    void prune(std::int64_t nowMs) {
        std::erase_if(entries_, [&](const Entry& e) {
            return nowMs - e.storedMs >= kUrlCacheTtlMs ||
                   nowMs < e.storedMs;
        });
    }
    std::vector<Entry> entries_;  // oldest first
};

}  // namespace lyra_stream
