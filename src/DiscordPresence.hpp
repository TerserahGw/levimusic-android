#pragma once

// Discord Rich Presence (1.9.10 Beta10; bridge introduced in Beta8
// "Discord RPC Bridge", marker fix in Beta9).
//
// Beta5-Beta7 carried the proprietary Discord Social SDK native library
// inside the mod and loaded it after the toggle was turned on.  That
// design is removed completely: LeviLauncher already runs its own copy
// of the same-SONAME library, and loading a second copy with a
// presence-only dex crashed the game immediately on toggle (Beta7;
// Beta6 stuck launch on a black screen, Beta5 failed to load from
// shared storage).  No proprietary SDK, payload, extracted .so,
// native Discord library loading, or com.discord.* shim remains.
//
// The transport is an Aurelis-written Java bridge
// (standalone_browser/.../discord/DiscordBridge.java, compiled into the
// same embedded dex as the Modern UI and loaded from memory with
// InMemoryDexClassLoader, the proven pattern).  It binds the Discord
// app's RPC service over Binder with hand-written stubs.  The interface
// descriptors and transaction codes are interop facts verified by
// inspecting the SDK archive Ana supplied (javap on the extracted jar,
// kept local only, never committed):
//   IDiscordRpcService.connect(long, String, callback) -> connection (1)
//   IDiscordRpcConnection.sendFrame(String) (1), disconnect() (2)
//   IDiscordRpcCallback.onFrame(String) (1), onClose(int, String) (2)
// Frames are Discord RPC JSON built/parsed here: SET_ACTIVITY with
// args{pid, activity{...}} and a unique nonce; clear is activity:null.
// The service answers with a DISPATCH READY frame and per-nonce
// SET_ACTIVITY / ERROR replies; parsing is defensive and every failure
// is a catchable Java exception surfaced as a stage-named status
// (bind/connect/frame/close).  Nothing in this path can abort the
// process the way JNI_OnLoad of a second SDK copy did.
//
// Safety: a carried-over ON never binds during launch (stable-launch
// signal plus kLaunchDeferMs; an explicit in-session toggle may start
// sooner), all work runs on a dedicated Discord thread fed by a mailbox
// (tick() never blocks), and a persistent marker records the stage
// before bind so a process death there disables Discord on the next
// launch until toggled off/on.  The marker is a plain file in the mod
// config directory; no code is loaded from there.  The marker is
// honoured ONLY when it was written by this exact version at a current
// stage (bind / bridge-load); anything else is stale and cleared, so
// an update that fixes a crash is never blocked by an older marker.
//
// Beta10 hardening: no placeholder presence before a real track is
// chosen this session (Input::hasTrack), a four-step rejection
// fallback chain (chosen+cover -> chosen, no cover -> chosen, no cover
// or timestamps -> other type, no cover or timestamps -> tiered
// backoff, at most four sends per rejection episode), learned
// fallbacks reset on any Discord setting change / a different READY
// account / after ten minutes, setting changes cancel backoff (the
// 1.5 s send rate limit always stays), tiered backoff with jitter,
// binder liveness checks, a Java frame ring queue drained fully each
// poll, explicit rejected-presence status, stage-preserving
// close-code text, echo cleared on every new send, and a structured
// status snapshot beside the legacy detail string.
//
// Beta11 conservative error classification: only a DEFINITIVE
// rejection (invalid payload/activity/asset/timestamp) advances the
// fallback chain or learns a fallback. Rate-limit, transient and
// UNKNOWN error codes keep cover/timestamps/type exactly as chosen,
// learn nothing, and only back off before resending the same variant.
//
// Privacy contract: only song title, artist, optional cover URL and
// optional start/end timestamps are sent.  Profile name, private
// playlist, world/server, lyrics and tokens are never read by this code.  No OAuth/account login, no user token, no PC bridge: the
// installed, logged-in Discord app owns the session.

#include <algorithm>
#include <cctype>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>

#if defined(__ANDROID__)
#include <android/log.h>
#include <filesystem>
#include <fstream>
#include <jni.h>
#include <fcntl.h>
#include <unistd.h>
#include "MusicPanelDex.hpp"  // lm_webui::dex, generated at build time
#endif

namespace lm_discord {

// Non-secret Discord Application ID supplied by Ana (2026-12-30).
inline constexpr uint64_t kApplicationId = 1587795284900188325ULL;
inline constexpr int64_t kPauseClearMs = 60000;
inline constexpr int64_t kMinUpdateMs = 1500;
// Carried-over ON must not bind Discord during Minecraft launch.
inline constexpr int64_t kLaunchDeferMs = 45000;
// If no READY frame arrives this long after the handshake, send anyway
// (labelled sent-unconfirmed until a reply lands) instead of waiting
// forever on a protocol variant.
inline constexpr int64_t kReadyWaitMs = 8000;
// A SET_ACTIVITY with no reply after this long is reported as sent,
// unconfirmed (never Active) while the connection stays up.
inline constexpr int64_t kReplyWaitMs = 5000;
// Binding that never completes is abandoned and retried with backoff.
inline constexpr int64_t kBindTimeoutMs = 15000;
// Buffering longer than this is shown as Paused (short stalls do not
// flicker the presence).
inline constexpr int64_t kBufferingPauseMs = 3000;
// A learned rejection fallback is forgotten after this long.
inline constexpr int64_t kLearnedFallbackTtlMs = 600000;
// Binder liveness is checked this often while connected.  This is a
// local isBinderAlive() probe only; the activity is never resent as
// a keepalive.
inline constexpr int64_t kBinderAliveCheckMs = 5000;
// Version stamped into crash markers.  Only a marker carrying THIS
// exact version at a current stage disables Discord; anything else
// (older/newer version, missing version, legacy SDK-era stage) is
// stale and cleared.  Bump together with BETA_ITERATION/manifest.
inline constexpr const char* kMarkerVersion = "1.9.10013";

inline int64_t monotonicMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(
               steady_clock::now().time_since_epoch()).count();
}

// Tiered retry backoff: 5/15/30/60/120 s cap, jitter +-20% driven by
// jitter01 in [0,1] (0.5 = exact tier).  Discord app not installed
// (close 4000 from the bridge) retries only every 300 s.
inline int64_t backoffDelayMs(int attempt, double jitter01,
                              bool notInstalled = false) {
    if (notInstalled) return 300000;
    static constexpr int64_t kBaseMs[] = {5000, 15000, 30000, 60000,
                                          120000};
    const int index = std::clamp(attempt, 0, 4);
    const double jitter = std::clamp(jitter01, 0.0, 1.0);
    return static_cast<int64_t>(
        std::llround(kBaseMs[index] * (0.8 + 0.4 * jitter)));
}

// Whole seconds until a retry deadline, rounded up, never negative.
inline int64_t retryInSec(int64_t deadlineMs, int64_t nowMs) {
    if (deadlineMs <= nowMs) return 0;
    return (deadlineMs - nowMs + 999) / 1000;
}

// Specific user-facing text per close code.  4000 is the bridge's own
// "service cannot be resolved" code (Discord app missing); 1006 is the
// bridge's abnormal-close code; the rest are Discord gateway/RPC
// close codes worth naming instead of one generic sentence.
inline const char* closeCodeText(int code) {
    switch (code) {
        case 1000: return "Discord closed the connection";
        case 1006: return "connection to Discord was lost";
        case 4000: return "Discord app not installed";
        case 4003:
        case 4004: return "not logged in to Discord";
        case 4007: return "Discord rate limited the connection";
        case 4008:
        case 4009: return "Discord session expired";
        default: return "Discord unavailable, not logged in, or "
                        "activity sharing off";
    }
}

struct Marker {
    std::string stage;
    std::string version;
};

// Parse a marker file body ("stage=...\nversion=...\n").  Unknown
// lines are ignored; CR is trimmed so a CRLF file still matches.
inline Marker parseMarker(const std::string& body) {
    Marker marker;
    size_t pos = 0;
    while (pos < body.size()) {
        size_t end = body.find('\n', pos);
        if (end == std::string::npos) end = body.size();
        std::string line = body.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("stage=", 0) == 0) marker.stage = line.substr(6);
        else if (line.rfind("version=", 0) == 0)
            marker.version = line.substr(8);
        pos = end + 1;
    }
    return marker;
}

enum class MarkerDecision : int { None = 0, Stale = 1, Disable = 2 };

// Decide what a leftover marker means for this launch.  The crashed
// file wins over in-progress (it is the promoted record).  Disable
// only for a same-version marker at a current stage; a legacy stage
// (dex-load/native-load/init/native-start from the SDK era) or any
// other version is stale even if the stage looks current, because
// the update itself may be the fix.
inline MarkerDecision markerDecision(const Marker& crashed,
                                     const Marker& progress,
                                     std::string* stageOut = nullptr) {
    const Marker& marker = !crashed.stage.empty() ? crashed : progress;
    if (marker.stage.empty()) return MarkerDecision::None;
    if (stageOut) *stageOut = marker.stage;
    const bool currentStage =
        marker.stage == "bind" || marker.stage == "bridge-load";
    if (marker.version == kMarkerVersion && currentStage)
        return MarkerDecision::Disable;
    return MarkerDecision::Stale;
}

// Status shown while a same-version marker disables Discord: the
// previous launch of this version did not finish connecting.
inline std::string disabledDetail(const std::string& stage) {
    return "Discord didn't finish connecting last launch (stage: " +
           stage + ") - toggle off/on to retry";
}

enum class Status : int {
    Off = 0,
    Connecting = 1,
    Active = 2,
    Unavailable = 3,
    Error = 4,
};

inline const char* statusKey(Status s) {
    switch (s) {
        case Status::Connecting: return "connecting";
        case Status::Active: return "active";
        case Status::Unavailable: return "unavailable";
        case Status::Error: return "error";
        case Status::Off: default: return "off";
    }
}

struct Input {
    bool enabled = false;
    bool showCover = true;
    bool showProgress = true;
    // Chosen activity type: 0 Playing or 2 Listening (Listening is
    // the caller-side default, device-proven visible; see caller).
    int activityType = 0;
    bool playing = false;
    std::string title;
    std::string artist;
    std::string coverUrl;
    int64_t elapsedMs = 0;
    int64_t durationMs = 0;
    int64_t nowMs = 0;      // monotonic, for rate-limit/pause timing
    int64_t epochSec = 0;   // wall clock seconds (legacy; see epochMs)
    // True once the launch is demonstrably stable (world entered or
    // mod menu opened).  Auto-bind waits for this plus kLaunchDeferMs.
    bool launchStable = false;
    // Mod config directory, used ONLY for the plain-text marker files.
    std::string markerDir;
    // Beta10 fields are appended so existing aggregate/default
    // initialisation keeps compiling unchanged.
    // 1 = a real track was chosen this session, 0 = none yet (the
    // placeholder title/artist must never be sent as Paused),
    // -1 = legacy caller that does not report it: the planner then
    // suppresses only the known placeholder while not playing, so
    // an unwired caller is both safe and back-compatible.
    int hasTrack = -1;
    // Playback is buffering/loading; over kBufferingPauseMs the
    // presence is shown Paused without timestamps.
    bool buffering = false;
    // Wall clock milliseconds for Discord timestamps at full
    // precision; when 0 the planner falls back to epochSec * 1000.
    int64_t epochMs = 0;
};

struct Activity {
    int type = 2;  // 2 = Listening, 0 = Playing (fallback)
    std::string name = "Aurelis Lyra";
    std::string details;
    std::string state;
    std::string largeImage;
    std::string largeText;
    // Milliseconds since Unix epoch.  The Social SDK's
    // ActivityTimestamps are milliseconds (the SDK converts small
    // seconds values for its own callers, but this raw RPC frame
    // bypasses that conversion, and gateway activities are ms).
    uint64_t startMs = 0;
    uint64_t endMs = 0;
};

struct Command {
    bool clear = false;
    Activity activity;
};

inline std::string truncateUtf8(std::string value, size_t maxBytes) {
    if (value.size() <= maxBytes) return value;
    size_t n = maxBytes;
    while (n > 0 && (static_cast<unsigned char>(value[n]) & 0xC0) == 0x80) --n;
    value.resize(n);
    return value;
}

inline bool validCoverUrl(const std::string& url) {
    if (url.size() < 12 || url.size() > 256) return false;
    if (!url.starts_with("https://")) return false;
    for (unsigned char c : url)
        if (c <= 0x20 || c == '"' || c == '<' || c == '>') return false;
    return true;
}

enum class ErrorClass { Definitive, Transient, Unknown };

// Classify a SET_ACTIVITY ERROR frame. Conservative by design: the
// only definitive signal is Discord saying the payload itself is
// invalid (RPC 4001, or an invalid payload/activity/asset/timestamp
// message) -- that is the one case where dropping cover, then
// timestamps, then flipping type can help. Rate limits (429 /
// message), unknown-error 4000, 5xxx service errors and timeout /
// temporarily-unavailable messages are transient. Everything else
// (including a missing code) is Unknown and treated like transient:
// backoff, keep the chain, learn nothing.
inline ErrorClass classifyError(int code, const std::string& message) {
    std::string m = message;
    for (char& c : m)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    auto has = [&m](const char* needle) {
        return m.find(needle) != std::string::npos;
    };
    if (code == 429 || has("rate limit") || has("rate-limit") ||
        has("too many") || has("retry after") || has("retry_after"))
        return ErrorClass::Transient;
    if (code == 4001 || has("invalid payload") ||
        has("invalid activity") || has("invalid asset") ||
        has("invalid timestamp") || has("invalid image"))
        return ErrorClass::Definitive;
    if (code == 4000 || code >= 5000 || has("timeout") ||
        has("timed out") || has("temporarily") || has("unavailable") ||
        has("internal") || has("unknown error"))
        return ErrorClass::Transient;
    return ErrorClass::Unknown;
}

// Pure policy: dedupe, rate-limit, seek detection, pause-long clear,
// placeholder suppression, buffering-as-paused, and the rejection
// fallback chain.  Host-testable.
//
// Fallback chain per rejection episode (at most four sends):
//   step 0: chosen type + cover + timestamps (as settings allow)
//   step 1: chosen type, no cover
//   step 2: chosen type, no cover, no timestamps
//   step 3: other type, no cover, no timestamps
//   then tiered backoff.  Steps that would resend an identical
// variant (cover/timestamps already absent) are skipped.  The
// learned step survives reconnects and is reset by any Discord
// setting change, a different READY account, or after ten minutes.
class Planner {
public:
    std::optional<Command> update(const Input& in) {
        const int chosen = in.activityType == 2 ? 2 : 0;
        // Any Discord setting change resets the learned fallback and
        // cancels backoff.  The 1.5 s rate limit (lastSentMs_) is
        // deliberately kept.
        if (seenSettings_ &&
            (in.enabled != seenEnabled_ || in.showCover != seenCover_ ||
             in.showProgress != seenProgress_ || chosen != chosenType_)) {
            resetLearned();
            cancelBackoff();
            last_.reset();
        }
        seenSettings_ = true;
        seenEnabled_ = in.enabled;
        seenCover_ = in.showCover;
        seenProgress_ = in.showProgress;
        chosenType_ = chosen;

        if (!in.enabled || !effectiveHasTrack(in) || in.title.empty()) {
            pausedSinceMs_ = 0;
            bufferingSinceMs_ = 0;
            if (active_) {
                active_ = false;
                awaitingResend_ = false;
                last_.reset();
                Command c; c.clear = true; return c;
            }
            return std::nullopt;
        }
        if (step_ > 0 && learnedAtMs_ != 0 &&
            in.nowMs - learnedAtMs_ >= kLearnedFallbackTtlMs) {
            resetLearned();
            last_.reset();
        }
        if (in.nowMs < retryAfterMs_) return std::nullopt;

        bool playing = in.playing;
        if (playing && in.buffering) {
            if (bufferingSinceMs_ == 0) bufferingSinceMs_ = in.nowMs;
            if (in.nowMs - bufferingSinceMs_ > kBufferingPauseMs) {
                playing = false;
                if (pausedSinceMs_ == 0)
                    pausedSinceMs_ = bufferingSinceMs_;
            }
        } else {
            bufferingSinceMs_ = 0;
        }

        Activity want;
        want.type = type();
        want.details = truncateUtf8(in.title, 128);
        // Discord requires 2-128 characters for details/state.
        if (want.details.size() < 2) want.details += ' ';
        std::string state = in.artist.empty() ? "Aurelis Lyra" : in.artist;
        if (!playing) {
            if (pausedSinceMs_ == 0) pausedSinceMs_ = in.nowMs;
            if (in.nowMs - pausedSinceMs_ >= kPauseClearMs) {
                if (active_) {
                    active_ = false;
                    awaitingResend_ = false;
                    last_.reset();
                    Command c; c.clear = true; return c;
                }
                return std::nullopt;
            }
            state += " \xC2\xB7 Paused";
        } else {
            pausedSinceMs_ = 0;
        }
        want.state = truncateUtf8(state, 128);
        if (want.state.size() < 2) want.state += ' ';
        if (step_ == 0 && in.showCover && validCoverUrl(in.coverUrl)) {
            want.largeImage = in.coverUrl;
            // Ana's device screenshot: large_text renders as the
            // card's third line, duplicating the title.  Show the
            // app name there instead.
            want.largeText = "Aurelis Lyra";
        }
        const int64_t epochMs =
            in.epochMs > 0 ? in.epochMs : in.epochSec * 1000;
        if (playing && in.showProgress && step_ < 2 && epochMs > 0) {
            const int64_t elapsed = std::max<int64_t>(0, in.elapsedMs);
            want.startMs = static_cast<uint64_t>(
                std::max<int64_t>(0, epochMs - elapsed));
            if (in.durationMs > elapsed) {
                want.endMs = static_cast<uint64_t>(
                    epochMs + (in.durationMs - elapsed));
            }
        }

        if (last_ && same(*last_, want)) return std::nullopt;
        if (lastSentMs_ != 0 && in.nowMs - lastSentMs_ < kMinUpdateMs)
            return std::nullopt;  // latest state is sent on a later tick
        last_ = want;
        lastSentMs_ = in.nowMs;
        active_ = true;
        awaitingResend_ = false;
        rejected_ = false;
        transient_ = false;
        Command c; c.activity = want; return c;
    }

    // Discord answered the SET_ACTIVITY with an ERROR frame.  Advance
    // the fallback chain, skipping variants identical to the rejected
    // send; after the last distinct variant, tiered backoff instead
    // of spamming RPC.  Returns true when a fallback resend is due
    // (still subject to the 1.5 s rate limit in update()).
    bool rejected(int64_t nowMs, bool coverWasSent,
                  bool timestampsWereSent = true, double jitter01 = 0.5,
                  ErrorClass cls = ErrorClass::Definitive,
                  int64_t retryAfterHintMs = 0) {
        // Beta11: transient/unknown errors never advance or learn
        // the fallback chain; they only back off (see below).
        if (cls != ErrorClass::Definitive)
            return transientError(nowMs, jitter01, retryAfterHintMs);
        transient_ = false;
        active_ = false;
        last_.reset();
        int next = step_ + 1;
        while (next <= 3 && ((next == 1 && !coverWasSent) ||
                             (next == 2 && !timestampsWereSent)))
            ++next;
        if (step_ == 0) learnedAtMs_ = nowMs;
        if (next <= 3) {
            step_ = next;
            awaitingResend_ = true;
            rejected_ = false;
            return true;
        }
        step_ = 3;
        awaitingResend_ = false;
        rejected_ = true;
        retryAfterMs_ = nowMs + backoffDelayMs(attempt_++, jitter01);
        return false;
    }

    // Rate-limit / transient / unknown error: keep the chosen
    // variant (cover, timestamps, type) and any previously learned
    // step exactly as-is, learn nothing new, and resend the SAME
    // variant after tiered backoff (or Discord's retry_after hint,
    // capped at the 120 s tier). Returns false: no fallback resend.
    bool transientError(int64_t nowMs, double jitter01 = 0.5,
                        int64_t retryAfterHintMs = 0) {
        active_ = false;
        last_.reset();  // same variant must resend after backoff
        awaitingResend_ = false;
        rejected_ = false;
        transient_ = true;
        const int64_t hint =
            std::clamp<int64_t>(retryAfterHintMs, 0, 120000);
        retryAfterMs_ = nowMs + std::max(
            backoffDelayMs(attempt_++, jitter01), hint);
        return false;
    }

    void accepted() {
        retryAfterMs_ = 0;
        awaitingResend_ = false;
        transient_ = false;
    }
    // READY seen and a SET_ACTIVITY echo confirmed: the connection
    // and presence are proven, so the backoff tier resets.
    void confirmed() {
        accepted();
        rejected_ = false;
        transient_ = false;
        attempt_ = 0;
    }
    // Setting change: retry now (rate limit still applies in
    // update()) and restart the backoff tier.
    void cancelBackoff() {
        retryAfterMs_ = 0;
        rejected_ = false;
        transient_ = false;
        attempt_ = 0;
    }
    void resetLearned() {
        step_ = 0;
        learnedAtMs_ = 0;
        awaitingResend_ = false;
        last_.reset();
    }
    // READY handshake account.  A different account than last time
    // forgets the learned fallback (it was learned against the old
    // account's rendering).  Returns true when it reset.
    bool noteReadyUser(const std::string& username) {
        if (username.empty()) return false;
        const bool changed =
            !readyUser_.empty() && username != readyUser_;
        readyUser_ = username;
        if (changed) resetLearned();
        return changed;
    }
    // Connection dropped: forget what was sent so the next connection
    // re-sends, but keep the learned fallback step.
    void resetSession() {
        active_ = false;
        awaitingResend_ = false;
        last_.reset();
        pausedSinceMs_ = 0;
        bufferingSinceMs_ = 0;
    }
    // Effective type actually sent (chosen, or the other type at
    // fallback step 3).
    int type() const {
        return step_ >= 3 ? (chosenType_ == 2 ? 0 : 2) : chosenType_;
    }
    int chosenType() const { return chosenType_; }
    int step() const { return step_; }
    bool typeFallback() const { return step_ >= 3; }
    bool coverRejected() const { return step_ >= 1; }
    bool active() const { return active_; }
    bool awaitingResend() const { return awaitingResend_; }
    // Final-variant rejection: presence is explicitly rejected until
    // the backoff expires, a setting changes, or a send succeeds.
    bool rejectedEpisode() const { return rejected_; }
    // Transient/unknown error episode: backing off with the chosen
    // variant kept; never a learned fallback.
    bool transientEpisode() const { return transient_; }
    int64_t retryAfterMs() const { return retryAfterMs_; }
    int backoffAttempt() const { return attempt_; }

private:
    static bool effectiveHasTrack(const Input& in) {
        if (in.hasTrack > 0) return true;
        if (in.hasTrack == 0) return false;
        // Legacy caller: suppress only the known placeholder while
        // not playing; a real paused track still sends.
        return in.playing ||
               !(in.title == "Aurelis Lyra" &&
                 in.artist == "Online Music");
    }
    static bool same(const Activity& a, const Activity& b) {
        if (a.type != b.type || a.details != b.details || a.state != b.state ||
            a.largeImage != b.largeImage) return false;
        auto close = [](uint64_t x, uint64_t y) {
            if (x == 0 || y == 0) return x == y;
            return (x > y ? x - y : y - x) <= 2000;  // poll jitter, not a seek
        };
        return close(a.startMs, b.startMs) && close(a.endMs, b.endMs);
    }

    int chosenType_ = 2;
    bool seenSettings_ = false;
    bool seenEnabled_ = false;
    bool seenCover_ = true;
    bool seenProgress_ = true;
    int step_ = 0;
    int64_t learnedAtMs_ = 0;
    int attempt_ = 0;
    bool active_ = false;
    bool awaitingResend_ = false;
    bool rejected_ = false;
    bool transient_ = false;
    int64_t pausedSinceMs_ = 0;
    int64_t bufferingSinceMs_ = 0;
    int64_t lastSentMs_ = 0;
    int64_t retryAfterMs_ = 0;
    std::string readyUser_;
    std::optional<Activity> last_;
};

// ---------------------------------------------------------------------
// Discord RPC JSON frames (host-testable).
// ---------------------------------------------------------------------
inline std::string jsonEscape(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 8);
    static constexpr char hex[] = "0123456789abcdef";
    for (unsigned char c : value) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    out += "\\u00";
                    out += hex[c >> 4];
                    out += hex[c & 0xF];
                } else {
                    out += static_cast<char>(c);  // UTF-8 passes through
                }
        }
    }
    return out;
}

inline std::string buildSetActivityFrame(const Activity& a, int64_t pid,
                                         const std::string& nonce) {
    std::string out = "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":";
    out += std::to_string(pid);
    out += ",\"activity\":{\"name\":\"";
    out += jsonEscape(a.name);
    out += "\",\"type\":";
    out += std::to_string(a.type);
    out += ",\"details\":\"";
    out += jsonEscape(a.details);
    out += "\",\"state\":\"";
    out += jsonEscape(a.state);
    // status_display_type 2 = Details, so the profile line shows the
    // song title (same choice Beta5 made via the SDK when available).
    out += "\",\"status_display_type\":2";
    if (a.startMs != 0 || a.endMs != 0) {
        out += ",\"timestamps\":{";
        bool first = true;
        if (a.startMs != 0) {
            out += "\"start\":" + std::to_string(a.startMs);
            first = false;
        }
        if (a.endMs != 0) {
            if (!first) out += ",";
            out += "\"end\":" + std::to_string(a.endMs);
        }
        out += "}";
    }
    if (!a.largeImage.empty()) {
        out += ",\"assets\":{\"large_image\":\"";
        out += jsonEscape(a.largeImage);
        out += "\",\"large_text\":\"";
        out += jsonEscape(a.largeText);
        out += "\"}";
    }
    out += "}},\"nonce\":\"";
    out += jsonEscape(nonce);
    out += "\"}";
    return out;
}

inline std::string buildClearFrame(int64_t pid, const std::string& nonce) {
    return "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" +
           std::to_string(pid) + ",\"activity\":null},\"nonce\":\"" +
           jsonEscape(nonce) + "\"}";
}

enum class FrameKind { Other, Ready, SetActivityOk, Error };

struct ParsedFrame {
    FrameKind kind = FrameKind::Other;
    std::string nonce;
    int errorCode = 0;
    std::string errorMessage;   // data.message (sanitized)
    int retryAfterSec = 0;      // data.retry_after, 0 = absent
    // SET_ACTIVITY reply echo: what Discord says it stored, parsed
    // only from the reply's data object.  Sanitized, no tokens
    // (none exist in these frames).
    std::string echoName;
    std::string echoDetails;
    std::string echoAppId;
    int echoType = -1;
    bool echoAssets = false;
    bool echoTimestamps = false;
    // READY handshake: which account the service bound to.
    std::string readyUsername;
    int readyVersion = -1;
};

// Compact one-line echo summary for the status detail, e.g.
// "echo: Aurelis Lyra type 2, cover stored, timestamps stored".
inline std::string echoSummary(const ParsedFrame& parsed) {
    if (parsed.echoName.empty() && parsed.echoType < 0) return {};
    std::string out = "echo: ";
    out += parsed.echoName.empty() ? "?" : parsed.echoName;
    if (parsed.echoType >= 0)
        out += " type " + std::to_string(parsed.echoType);
    out += parsed.echoAssets ? ", cover stored" : ", no cover";
    out += parsed.echoTimestamps ? ", timestamps stored"
                                  : ", no timestamps";
    return out;
}

// Status detail builders (pure, host-tested).  Active is only ever
// claimed after Discord's reply echo; a send without a reply is
// "sent, unconfirmed", and a final rejection says so explicitly.
inline std::string activeDetailText(int type, bool typeFallback,
                                    bool coverRejected,
                                    const std::string& echo) {
    std::string detail = type == 2 ? "Active (Listening"
                                   : "Active (Playing";
    if (typeFallback) detail += " fallback";
    detail += ")";
    if (coverRejected) detail += " (cover rejected)";
    if (!echo.empty()) detail += " [" + echo + "]";
    return detail;
}
inline std::string sentUnconfirmedDetailText(int type,
                                             bool typeFallback) {
    std::string detail = "Discord presence sent (";
    detail += type == 2 ? "Listening" : "Playing";
    if (typeFallback) detail += " fallback";
    detail += "), unconfirmed - waiting for Discord reply";
    return detail;
}
inline std::string rejectedDetailText(int errorCode, int64_t retrySec) {
    std::string detail = "Discord rejected the presence";
    if (errorCode != 0)
        detail += " (error " + std::to_string(errorCode) + ")";
    if (retrySec > 0)
        detail += "; retrying in " + std::to_string(retrySec) + "s";
    return detail;
}

inline std::string transientDetailText(int errorCode, int64_t retrySec,
                                       bool rateLimited) {
    std::string detail = rateLimited
        ? "Discord rate limited the presence update"
        : "Discord presence update failed temporarily";
    if (errorCode != 0)
        detail += " (error " + std::to_string(errorCode) + ")";
    detail += "; keeping cover and progress";
    if (retrySec > 0)
        detail += ", retrying in " + std::to_string(retrySec) + "s";
    return detail;
}

namespace detail {

// Decode one JSON string starting at s[pos] == '"', with full escape
// handling including \uXXXX and surrogate pairs -> UTF-8.  Returns
// false on malformed input; endPos lands past the closing quote.
inline bool parseJsonString(const std::string& s, size_t pos,
                            std::string& out, size_t& endPos) {
    if (pos >= s.size() || s[pos] != '"') return false;
    out.clear();
    auto appendUtf8 = [&out](uint32_t cp) {
        if (cp < 0x80) {
            out += static_cast<char>(cp);
        } else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    };
    auto hex4 = [&s](size_t at, uint32_t& value) {
        if (at + 4 > s.size()) return false;
        value = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = s[at + i];
            value <<= 4;
            if (c >= '0' && c <= '9') value |= uint32_t(c - '0');
            else if (c >= 'a' && c <= 'f') value |= uint32_t(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= uint32_t(c - 'A' + 10);
            else return false;
        }
        return true;
    };
    size_t i = pos + 1;
    while (i < s.size()) {
        const char c = s[i];
        if (c == '"') {
            endPos = i + 1;
            return true;
        }
        if (c != '\\') {
            out += c;
            ++i;
            continue;
        }
        if (i + 1 >= s.size()) return false;
        const char esc = s[i + 1];
        i += 2;
        switch (esc) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {
                uint32_t cp = 0;
                if (!hex4(i, cp)) return false;
                i += 4;
                if (cp >= 0xD800 && cp <= 0xDBFF && i + 6 <= s.size() &&
                    s[i] == '\\' && s[i + 1] == 'u') {
                    uint32_t low = 0;
                    if (hex4(i + 2, low) && low >= 0xDC00 &&
                        low <= 0xDFFF) {
                        cp = 0x10000 + ((cp - 0xD800) << 10) +
                             (low - 0xDC00);
                        i += 6;
                    }
                }
                if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;
                appendUtf8(cp);
                break;
            }
            default: return false;
        }
    }
    return false;
}

// Find a depth-1 key in a JSON object scope and return the position
// of its value, or npos.  Nested objects and string contents (a song
// title containing "\"assets\"" etc.) never match.
inline size_t objectValuePos(const std::string& scope, const char* key) {
    int depth = 0;
    size_t i = 0;
    while (i < scope.size()) {
        const char c = scope[i];
        if (c == '"') {
            std::string token;
            size_t end = i;
            if (!parseJsonString(scope, i, token, end)) return std::string::npos;
            if (depth == 1 && token == key) {
                size_t j = end;
                while (j < scope.size() &&
                       (scope[j] == ' ' || scope[j] == '\t' ||
                        scope[j] == '\n' || scope[j] == '\r'))
                    ++j;
                if (j < scope.size() && scope[j] == ':') {
                    ++j;
                    while (j < scope.size() &&
                           (scope[j] == ' ' || scope[j] == '\t' ||
                            scope[j] == '\n' || scope[j] == '\r'))
                        ++j;
                    return j;
                }
            }
            i = end;
            continue;
        }
        if (c == '{' || c == '[') ++depth;
        else if (c == '}' || c == ']') --depth;
        ++i;
    }
    return std::string::npos;
}

inline std::string objectStringField(const std::string& scope,
                                     const char* key) {
    const size_t at = objectValuePos(scope, key);
    if (at == std::string::npos) return {};
    std::string value;
    size_t end = at;
    if (!parseJsonString(scope, at, value, end)) return {};
    return value;
}

inline int objectIntField(const std::string& scope, const char* key) {
    const size_t at = objectValuePos(scope, key);
    if (at == std::string::npos) return -1;
    return std::atoi(scope.c_str() + at);
}

// The object substring for a depth-1 key, or "" when the value is
// null / not an object (so "assets":null reads as no cover).
inline std::string objectField(const std::string& scope, const char* key) {
    const size_t at = objectValuePos(scope, key);
    if (at == std::string::npos || at >= scope.size() || scope[at] != '{')
        return {};
    int depth = 0;
    size_t i = at;
    while (i < scope.size()) {
        const char c = scope[i];
        if (c == '"') {
            std::string token;
            size_t end = i;
            if (!parseJsonString(scope, i, token, end)) return {};
            i = end;
            continue;
        }
        if (c == '{' || c == '[') ++depth;
        else if (c == '}' || c == ']') {
            if (--depth == 0) return scope.substr(at, i - at + 1);
        }
        ++i;
    }
    return {};
}

}  // namespace detail

// Defensive parse, scoped: cmd/evt/nonce from the top level only, the
// echo/error/READY payload from the data object only.  Discord's key
// order/spacing is not ours to assume, and a malformed frame must
// never break the bridge.
inline ParsedFrame parseFrame(const std::string& frame) {
    ParsedFrame out;
    auto clean = [](std::string value) {
        for (char& c : value)
            if (static_cast<unsigned char>(c) < 0x20) c = ' ';
        return truncateUtf8(value, 48);
    };
    out.nonce = detail::objectStringField(frame, "nonce");
    const std::string cmd = detail::objectStringField(frame, "cmd");
    const std::string evt = detail::objectStringField(frame, "evt");
    const std::string data = detail::objectField(frame, "data");
    if (evt == "READY") {
        out.kind = FrameKind::Ready;
        const std::string user = detail::objectField(data, "user");
        out.readyUsername = clean(detail::objectStringField(
            user.empty() ? data : user, "username"));
        out.readyVersion = detail::objectIntField(data, "v");
    } else if (evt == "ERROR") {
        out.kind = FrameKind::Error;
        const int code = detail::objectIntField(data, "code");
        out.errorCode = code < 0 ? 0 : code;
        out.errorMessage =
            clean(detail::objectStringField(data, "message"));
        const int retry = detail::objectIntField(data, "retry_after");
        out.retryAfterSec = retry < 0 ? 0 : retry;
    } else if (cmd == "SET_ACTIVITY") {
        out.kind = FrameKind::SetActivityOk;
        out.echoName = clean(detail::objectStringField(data, "name"));
        out.echoDetails =
            clean(detail::objectStringField(data, "details"));
        out.echoAppId =
            clean(detail::objectStringField(data, "application_id"));
        out.echoType = detail::objectIntField(data, "type");
        out.echoAssets = !detail::objectField(data, "assets").empty();
        out.echoTimestamps =
            !detail::objectField(data, "timestamps").empty();
    }
    return out;
}

// Structured status for the snapshot JSON, beside the legacy
// status/detail strings (kept for compatibility).  code is a stable
// machine token; the params let the UI localise/compose without
// parsing the English detail.
struct StatusSnapshot {
    Status status = Status::Off;
    std::string code = "off";
    std::string detail = "Off";
    std::string stage;
    int closeCode = 0;
    int64_t retryInSec = 0;
    int activityType = 2;
    bool typeFallback = false;
    bool coverRejected = false;
    bool rejected = false;
    std::string echo;
    std::string readyUser;
};

// JSON object fields (no surrounding braces) for direct splicing
// into the caller-built snapshot.
inline std::string buildStatusFieldsJson(const StatusSnapshot& snap) {
    std::string out = "\"discordStatus\":\"";
    out += statusKey(snap.status);
    out += "\",\"discordDetail\":\"";
    out += jsonEscape(snap.detail);
    out += "\",\"discordStatusCode\":\"";
    out += jsonEscape(snap.code);
    out += "\",\"discordStage\":\"";
    out += jsonEscape(snap.stage);
    out += "\",\"discordCloseCode\":";
    out += std::to_string(snap.closeCode);
    out += ",\"discordRetryInSec\":";
    out += std::to_string(snap.retryInSec);
    out += ",\"discordActivityTypeSent\":";
    out += std::to_string(snap.activityType);
    out += ",\"discordTypeFallback\":";
    out += snap.typeFallback ? "true" : "false";
    out += ",\"discordCoverRejected\":";
    out += snap.coverRejected ? "true" : "false";
    out += ",\"discordRejected\":";
    out += snap.rejected ? "true" : "false";
    out += ",\"discordEcho\":\"";
    out += jsonEscape(snap.echo);
    out += "\",\"discordReadyUser\":\"";
    out += jsonEscape(snap.readyUser);
    out += "\"";
    return out;
}

#if defined(__ANDROID__)
class Bridge {
public:
    Status status() const { return status_.load(); }
    std::string detail() const {
        std::lock_guard lock(mu_);
        return detail_;
    }
    StatusSnapshot snapshot() const {
        StatusSnapshot snap;
        snap.status = status_.load();
        {
            std::lock_guard lock(mu_);
            snap.code = code_;
            snap.detail = detail_;
            snap.stage = stage_;
            snap.closeCode = closeCode_;
            snap.activityType = snapActivityType_;
            snap.typeFallback = snapTypeFallback_;
            snap.coverRejected = snapCoverRejected_;
            snap.rejected = snapRejected_;
            snap.echo = echoSummary_;
            snap.readyUser = readyUser_;
        }
        snap.retryInSec =
            retryInSec(retryDeadlineMs_.load(), monotonicMs());
        return snap;
    }
    // Structured snapshot fields; keeps discordStatus/discordDetail
    // for existing consumers.
    std::string statusFieldsJson() const {
        return buildStatusFieldsJson(snapshot());
    }
    // Beta10 Retry connection row: manual retry cancels backoff
    // (1.5 s send rate limit still applies in the planner).
    void requestRetry() { retryRequested_.store(true); mailCv_.notify_all(); }

    // Called from the music worker thread.  Mailbox only: never binds,
    // never blocks.  A dedicated Discord thread does every stage
    // (dex load, bind, connect, frame send, clear), so Discord can
    // never stall the music worker, render thread or main thread,
    // and launch is never gated on it.
    void tick(JNIEnv* env, const Input& in) {
        if (!env) return;
        if (!vm_.load()) {
            JavaVM* vm = nullptr;
            env->GetJavaVM(&vm);
            vm_.store(vm);
        }
        {
            std::lock_guard lock(mailMu_);
            if (firstTickMs_.load() == 0) firstTickMs_.store(in.nowMs);
            const bool transition = seenTick_ && in.enabled != prevEnabled_;
            // First tick already at a stable launch means the user
            // toggled it on in-session (a carried-over ON ticks
            // during launch, before any stable signal).
            if (!seenTick_ && in.enabled && in.launchStable)
                manualArm_ = true;
            if (transition && in.enabled) {
                // Explicit in-session toggle: may start without the
                // launch deferral, and is the manual retry that
                // clears a marker-disable.
                manualArm_ = true;
                if (crashDisabled_.load()) {
                    crashDisabled_.store(false);
                    clearCrashFiles(in.markerDir);
                }
            }
            if (!in.enabled) manualArm_ = false;
            prevEnabled_ = in.enabled;
            seenTick_ = true;
            latest_ = in;
            hasLatest_ = true;
        }
        ensureThread();
        mailCv_.notify_all();
    }

    // Never joins the Discord thread: signal and detach.  The Bridge
    // lives in the mod singleton for the process lifetime.
    void shutdown(JNIEnv* env) {
        (void)env;
        {
            std::lock_guard lock(mailMu_);
            stopping_ = true;
            hasLatest_ = true;  // wake the thread to clear presence
        }
        mailCv_.notify_all();
        {
            std::lock_guard lock(mailMu_);
            if (thread_.joinable()) thread_.detach();
        }
        retryDeadlineMs_.store(0);
        setStatus(Status::Off, "Off", "off", "");
    }

private:
    Planner planner_;
    std::atomic<Status> status_{Status::Off};
    mutable std::mutex mu_;  // guards the snapshot cache below
    std::string detail_ = "Off";
    std::string code_ = "off";
    std::string stage_;
    int closeCode_ = 0;
    int snapActivityType_ = 2;
    bool snapTypeFallback_ = false;
    bool snapCoverRejected_ = false;
    bool snapRejected_ = false;
    std::string echoSummary_;   // last SET_ACTIVITY reply echo
    std::string readyUser_;     // READY handshake account name
    std::atomic<int64_t> retryDeadlineMs_{0};
    std::atomic<bool> retryRequested_{false};
    jclass bridgeClass_ = nullptr;  // global ref, kept for process life
    jobject loaderRef_ = nullptr;   // global ref: dex loader stays alive
    jclass classClass_ = nullptr;       // cached java/lang/Class
    jclass throwableClass_ = nullptr;   // cached java/lang/Throwable
    jmethodID classGetName_ = nullptr;
    jmethodID throwableGetMessage_ = nullptr;
    std::unordered_map<std::string, jmethodID> methodCache_;
    bool loadOk_ = false;
    int64_t loadRetryAfterMs_ = 0;
    std::atomic<bool> started_{false};  // bind requested, not stopped
    bool ready_ = false;            // READY (or first) frame seen
    bool readySeen_ = false;        // real READY frame this connection
    bool echoConfirmed_ = false;    // SET_ACTIVITY echo this connection
    int64_t connectStartMs_ = 0;
    int64_t retryAfterMs_ = 0;
    int bridgeAttempt_ = 0;         // tiered-backoff attempt counter
    std::string retryDetailBase_;   // countdown composed per poll
    std::string retryCode_ = "unavailable";
    std::string retryStage_ = "bind";
    int retryCloseCode_ = 0;
    uint64_t nonceCounter_ = 0;
    uint64_t jitterCounter_ = 0;
    std::string pendingNonce_;
    bool pendingCover_ = false;
    bool pendingTimestamps_ = false;
    int64_t pendingSentMs_ = 0;
    bool pendingUnconfirmed_ = false;
    int lastRejectCode_ = 0;
    int64_t lastAliveCheckMs_ = 0;
    bool markerClearPending_ = false;
    std::atomic<JavaVM*> vm_{nullptr};
    std::thread thread_;
    std::atomic<bool> threadStarted_{false};
    std::mutex mailMu_;
    std::condition_variable mailCv_;
    Input latest_;
    bool hasLatest_ = false;
    bool stopping_ = false;
    bool manualArm_ = false;
    bool seenTick_ = false;
    bool prevEnabled_ = false;
    std::atomic<int64_t> firstTickMs_{0};
    bool markerChecked_ = false;
    std::atomic<bool> crashDisabled_{false};
    std::string crashStage_;  // Discord thread only
    bool seenProcessSettings_ = false;
    bool procEnabled_ = false;
    bool procCover_ = true;
    bool procProgress_ = true;
    int procType_ = 2;

    void setStatus(Status s, const std::string& detail,
                   const std::string& code, const std::string& stage,
                   int closeCode = 0) {
        status_.store(s);
        std::lock_guard lock(mu_);
        detail_ = detail;
        code_ = code;
        stage_ = stage;
        closeCode_ = closeCode;
    }

    // Planner-derived snapshot fields + retry deadline, refreshed on
    // the Discord thread after every process() pass so snapshot()
    // readers never touch planner state directly.
    void cachePlannerState() {
        const int64_t deadline =
            std::max({retryAfterMs_, loadRetryAfterMs_,
                      planner_.retryAfterMs()});
        retryDeadlineMs_.store(deadline);
        std::lock_guard lock(mu_);
        snapActivityType_ = planner_.type();
        snapTypeFallback_ = planner_.typeFallback();
        snapCoverRejected_ = planner_.coverRejected();
        snapRejected_ = planner_.rejectedEpisode();
    }

    std::string activeDetail() {
        std::string echo;
        {
            std::lock_guard lock(mu_);
            echo = echoSummary_;
        }
        // Active means Discord accepted the frame; another activity
        // may still be displayed first on the profile.  The echo
        // shows what Discord stored, for screenshot diagnosis.
        return activeDetailText(planner_.type(), planner_.typeFallback(),
                                planner_.coverRejected(), echo);
    }

    double jitter01(int64_t nowMs) {
        // Cheap deterministic spread; exact distribution is irrelevant,
        // only that retries do not align to the tier boundary.
        uint64_t x = static_cast<uint64_t>(nowMs) * 2654435761ULL +
                     (++jitterCounter_ * 40503ULL);
        x ^= x >> 33;
        return static_cast<double>(x % 1000) / 999.0;
    }

    // ---- marker files (general guard, stages are no longer native) --
    static std::filesystem::path markerPath(const std::string& dir,
                                            const char* name) {
        return std::filesystem::path(dir) / name;
    }
    static void writeMarker(const std::string& dir, const char* name,
                            const std::string& body) {
        if (dir.empty()) return;
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        const auto path = markerPath(dir, name);
        const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (fd < 0) return;
        const ssize_t written = ::write(fd, body.data(), body.size());
        (void)written;
        ::fsync(fd);
        ::close(fd);
    }
    static Marker readMarker(const std::string& dir, const char* name) {
        if (dir.empty()) return {};
        std::ifstream in(markerPath(dir, name));
        std::string body, line;
        while (std::getline(in, line)) { body += line; body += '\n'; }
        return parseMarker(body);
    }
    static void clearCrashFiles(const std::string& dir) {
        if (dir.empty()) return;
        std::error_code ec;
        std::filesystem::remove(markerPath(dir, "discord-load-in-progress.txt"), ec);
        ec.clear();
        std::filesystem::remove(markerPath(dir, "discord-load-crashed.txt"), ec);
    }
    void markStage(const Input& in, const char* stage) {
        writeMarker(in.markerDir, "discord-load-in-progress.txt",
                    std::string("stage=") + stage + "\nversion=" +
                    kMarkerVersion + "\n");
        markerClearPending_ = true;
        setStatus(Status::Connecting,
                  std::string("Connecting to Discord (") + stage + ")",
                  "connecting", stage);
    }
    // Remove the in-progress marker at most once per connection
    // (it used to be an unlink on every 250 ms poll).
    void clearMarker(const Input& in) {
        if (!markerClearPending_ || in.markerDir.empty()) return;
        markerClearPending_ = false;
        std::error_code ec;
        std::filesystem::remove(
            markerPath(in.markerDir, "discord-load-in-progress.txt"), ec);
    }
    // Once per launch: a leftover marker means the process died
    // during that stage last time.  Only a same-version marker at a
    // current stage keeps Discord off this launch (until the user
    // toggles off/on); a stale marker - older version or legacy
    // SDK-era stage - is deleted and Discord proceeds normally.
    void checkCrashMarker(const Input& in) {
        if (markerChecked_) return;
        markerChecked_ = true;
        if (!in.markerDir.empty()) {
            // Beta5 extracted the proprietary SDK into this folder
            // under the config dir; nothing reads it since Beta8.
            // Remove our own legacy extraction once, best effort.
            std::error_code ec;
            std::filesystem::remove_all(
                markerPath(in.markerDir, "discord-private"), ec);
        }
        std::string stage;
        const MarkerDecision decision = markerDecision(
            readMarker(in.markerDir, "discord-load-crashed.txt"),
            readMarker(in.markerDir, "discord-load-in-progress.txt"),
            &stage);
        if (decision == MarkerDecision::None) return;
        if (decision == MarkerDecision::Stale) {
            clearCrashFiles(in.markerDir);
            return;
        }
        writeMarker(in.markerDir, "discord-load-crashed.txt",
                    "stage=" + stage + "\nversion=" + kMarkerVersion +
                    "\n");
        if (!in.markerDir.empty()) {
            std::error_code ec;
            std::filesystem::remove(
                markerPath(in.markerDir, "discord-load-in-progress.txt"),
                ec);
        }
        crashDisabled_.store(true);
        crashStage_ = stage;
    }

    // ---- thread / mailbox -------------------------------------------
    void ensureThread() {
        bool expected = false;
        if (!threadStarted_.compare_exchange_strong(expected, true))
            return;
        std::lock_guard lock(mailMu_);
        thread_ = std::thread([this] { threadMain(); });
    }

    void threadMain() {
        JNIEnv* env = nullptr;
        JavaVM* vm = vm_.load();
        if (!vm || vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env)
            return;
        while (true) {
            Input in;
            bool stopping = false;
            {
                std::unique_lock lock(mailMu_);
                const auto wake = [&] { return hasLatest_ || stopping_; };
                // Poll at 250 ms only while enabled/started (frames,
                // countdowns, pause-clear).  While off, wait without
                // a timeout: the caller gate stops ticking, and the
                // next tick/shutdown wakes us.
                if (started_.load() || latest_.enabled)
                    mailCv_.wait_for(lock,
                                     std::chrono::milliseconds(250),
                                     wake);
                else
                    mailCv_.wait(lock, wake);
                in = latest_;
                hasLatest_ = false;
                stopping = stopping_;
                // Periodic re-process while active so pause-clear,
                // reply timeouts and retries advance without input.
                if (!stopping && (started_.load() || in.enabled))
                    in.nowMs = std::max(in.nowMs, monotonicMs());
            }
            if (stopping) {
                stopPresence(env, in, true);
                break;
            }
            process(env, in);
            cachePlannerState();
        }
        vm->DetachCurrentThread();
    }

    // ---- JNI helpers --------------------------------------------------
    std::string captureExc(JNIEnv* env, const char* stage) {
        if (!env->ExceptionCheck()) return {};
        jthrowable exc = env->ExceptionOccurred();
        env->ExceptionClear();
        std::string name = "Throwable", message;
        if (!classClass_) {
            jclass cls = env->FindClass("java/lang/Class");
            if (cls) {
                classClass_ = static_cast<jclass>(env->NewGlobalRef(cls));
                env->DeleteLocalRef(cls);
                classGetName_ = env->GetMethodID(
                    classClass_, "getName", "()Ljava/lang/String;");
            }
        }
        if (!throwableClass_) {
            jclass cls = env->FindClass("java/lang/Throwable");
            if (cls) {
                throwableClass_ =
                    static_cast<jclass>(env->NewGlobalRef(cls));
                env->DeleteLocalRef(cls);
                throwableGetMessage_ = env->GetMethodID(
                    throwableClass_, "getMessage",
                    "()Ljava/lang/String;");
            }
        }
        if (env->ExceptionCheck()) env->ExceptionClear();
        auto readString = [env](jobject obj, jmethodID mid) {
            std::string out;
            if (!obj || !mid) return out;
            auto s = static_cast<jstring>(env->CallObjectMethod(obj, mid));
            if (env->ExceptionCheck()) env->ExceptionClear();
            if (s) {
                const char* chars = env->GetStringUTFChars(s, nullptr);
                if (chars) {
                    out = chars;
                    env->ReleaseStringUTFChars(s, chars);
                }
                env->DeleteLocalRef(s);
            }
            return out;
        };
        if (exc) {
            jclass cls = env->GetObjectClass(exc);
            if (cls) {
                const std::string full = readString(cls, classGetName_);
                if (!full.empty()) name = full;
                env->DeleteLocalRef(cls);
            }
            message = readString(exc, throwableGetMessage_);
            env->DeleteLocalRef(exc);
        }
        if (env->ExceptionCheck()) env->ExceptionClear();
        const size_t dot = name.find_last_of('.');
        if (dot != std::string::npos) name = name.substr(dot + 1);
        std::string detail = name;
        if (!message.empty()) detail += ": " + message;
        __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                            "%s failed: %s", stage, detail.c_str());
        return sanitize(detail);
    }

    static std::string sanitize(std::string value) {
        for (char& c : value)
            if (static_cast<unsigned char>(c) < 0x20) c = ' ';
        if (value.size() > 120) value.resize(120);
        return value;
    }

    // Method IDs are cached after first lookup (the bridge class is
    // loaded once and kept for the process lifetime).
    jmethodID bridgeMethod(JNIEnv* env, const char* name, const char* sig) {
        if (!bridgeClass_) return nullptr;
        const std::string key = std::string(name) + sig;
        const auto it = methodCache_.find(key);
        if (it != methodCache_.end()) return it->second;
        jmethodID mid = env->GetStaticMethodID(bridgeClass_, name, sig);
        if (!mid) captureExc(env, "bridge-method");
        if (mid) methodCache_.emplace(key, mid);
        return mid;
    }

    int callInt(JNIEnv* env, const char* name) {
        jmethodID mid = bridgeMethod(env, name, "()I");
        if (!mid) return -100;
        const int value = env->CallStaticIntMethod(bridgeClass_, mid);
        if (env->ExceptionCheck()) { captureExc(env, name); return -100; }
        return value;
    }

    bool callBoolean(JNIEnv* env, const char* name) {
        jmethodID mid = bridgeMethod(env, name, "()Z");
        if (!mid) return false;
        const bool value =
            env->CallStaticBooleanMethod(bridgeClass_, mid) == JNI_TRUE;
        if (env->ExceptionCheck()) { captureExc(env, name); return false; }
        return value;
    }

    std::string callString(JNIEnv* env, const char* name) {
        jmethodID mid = bridgeMethod(env, name, "()Ljava/lang/String;");
        if (!mid) return {};
        auto s = static_cast<jstring>(
            env->CallStaticObjectMethod(bridgeClass_, mid));
        if (env->ExceptionCheck()) { captureExc(env, name); return {}; }
        if (!s) return {};
        std::string out;
        const char* chars = env->GetStringUTFChars(s, nullptr);
        if (chars) { out = chars; env->ReleaseStringUTFChars(s, chars); }
        env->DeleteLocalRef(s);
        return out;
    }

    // Load DiscordBridge from the embedded dex, in memory only.  This
    // is Aurelis code in the same dex as the Modern UI; there is no
    // payload, no extracted file and no native library to load.
    bool ensureBridgeLoaded(JNIEnv* env, const Input& in) {
        if (loadOk_) return true;
        if (in.nowMs < loadRetryAfterMs_) return false;
        markStage(in, "bridge-load");
        auto fail = [&](const std::string& why) {
            const int64_t delay =
                backoffDelayMs(bridgeAttempt_++, jitter01(in.nowMs));
            loadRetryAfterMs_ = in.nowMs + delay;
            clearMarker(in);
            retryDetailBase_ =
                "Discord unavailable (bridge-load: " + why + ")";
            retryCode_ = "unavailable";
            retryStage_ = "bridge-load";
            retryCloseCode_ = 0;
            setStatus(Status::Unavailable,
                      retryDetailBase_ + "; retrying in " +
                          std::to_string(retryInSec(loadRetryAfterMs_,
                                                    in.nowMs)) + "s",
                      retryCode_, "bridge-load");
            return false;
        };
        jclass loaderClass =
            env->FindClass("dalvik/system/InMemoryDexClassLoader");
        if (!loaderClass) return fail(captureExc(env, "dex-loader"));
        jmethodID ctor = env->GetMethodID(
            loaderClass, "<init>",
            "(Ljava/nio/ByteBuffer;Ljava/lang/ClassLoader;)V");
        if (!ctor) return fail(captureExc(env, "dex-loader"));
        jobject buffer = env->NewDirectByteBuffer(
            const_cast<unsigned char*>(lm_webui::dex), sizeof(lm_webui::dex));
        if (!buffer) return fail(captureExc(env, "dex-loader"));
        jclass classLoaderClass = env->FindClass("java/lang/ClassLoader");
        jmethodID getSystem = classLoaderClass
            ? env->GetStaticMethodID(classLoaderClass, "getSystemClassLoader",
                                     "()Ljava/lang/ClassLoader;")
            : nullptr;
        jobject parent = getSystem
            ? env->CallStaticObjectMethod(classLoaderClass, getSystem)
            : nullptr;
        if (env->ExceptionCheck()) captureExc(env, "dex-loader");
        jobject loader = env->NewObject(loaderClass, ctor, buffer, parent);
        if (!loader) return fail(captureExc(env, "dex-loader"));
        jmethodID loadClass = env->GetMethodID(
            classLoaderClass, "loadClass",
            "(Ljava/lang/String;)Ljava/lang/Class;");
        jstring className = env->NewStringUTF(
            "com.reaaurelis.levimusic.discord.DiscordBridge");
        auto cls = static_cast<jclass>(
            env->CallObjectMethod(loader, loadClass, className));
        if (!cls) return fail(captureExc(env, "bridge-class"));
        bridgeClass_ = static_cast<jclass>(env->NewGlobalRef(cls));
        loaderRef_ = env->NewGlobalRef(loader);
        env->DeleteLocalRef(cls);
        env->DeleteLocalRef(loader);
        env->DeleteLocalRef(buffer);
        if (parent) env->DeleteLocalRef(parent);
        if (className) env->DeleteLocalRef(className);
        loadOk_ = bridgeClass_ != nullptr;
        if (loadOk_) clearMarker(in);
        return loadOk_;
    }

    std::string nextNonce() {
        return "aurelis-" + std::to_string(++nonceCounter_);
    }

    bool sendFrame(JNIEnv* env, const Input& in, const std::string& frame,
                   bool coverWasSent, bool timestampsWereSent,
                   bool isClear) {
        jmethodID mid = bridgeMethod(env, "send", "(Ljava/lang/String;)I");
        if (!mid) return false;
        // A new send invalidates the previous reply echo.
        {
            std::lock_guard lock(mu_);
            echoSummary_.clear();
        }
        jstring text = env->NewStringUTF(frame.c_str());
        const int rc = env->CallStaticIntMethod(bridgeClass_, mid, text);
        if (text) env->DeleteLocalRef(text);
        if (env->ExceptionCheck()) captureExc(env, "frame");
        if (rc != 0) {
            const std::string why = sanitize(callString(env, "lastError"));
            handleClosed(env, in, "frame", -1,
                         why.empty() ? "send failed" : why);
            return false;
        }
        if (!isClear) {
            pendingCover_ = coverWasSent;
            pendingTimestamps_ = timestampsWereSent;
            pendingSentMs_ = in.nowMs;
            pendingUnconfirmed_ = false;
        }
        return true;
    }

    // Connection ended (onClose, bind/connect failure, send failure,
    // dead binder): stop cleanly, forget sent state, tiered backoff,
    // and keep the failing stage + specific close-code text in the
    // status instead of overwriting it with a generic sentence.
    void handleClosed(JNIEnv* env, const Input& in, const char* stage,
                      int forcedCode = -1,
                      const std::string& forcedReason = "") {
        const int code =
            forcedCode >= 0 ? forcedCode : callInt(env, "closeCode");
        std::string reason = forcedReason;
        if (reason.empty())
            reason = sanitize(callString(env, "closeReason"));
        if (reason.empty()) reason = sanitize(callString(env, "lastError"));
        jmethodID stop = bridgeMethod(env, "stop", "()V");
        if (stop) env->CallStaticVoidMethod(bridgeClass_, stop);
        if (env->ExceptionCheck()) captureExc(env, "close");
        started_.store(false);
        ready_ = false;
        readySeen_ = false;
        echoConfirmed_ = false;
        pendingNonce_.clear();
        {
            std::lock_guard lock(mu_);
            echoSummary_.clear();
        }
        planner_.resetSession();
        const int64_t delay = backoffDelayMs(bridgeAttempt_++,
                                             jitter01(in.nowMs),
                                             code == 4000);
        retryAfterMs_ = in.nowMs + delay;
        clearMarker(in);
        retryDetailBase_ = std::string(closeCodeText(code));
        retryDetailBase_ += " (stage: ";
        retryDetailBase_ += stage;
        retryDetailBase_ += ", close " + std::to_string(code);
        if (!reason.empty() && retryDetailBase_.find(reason) ==
                                   std::string::npos)
            retryDetailBase_ += ": " + reason;
        retryDetailBase_ += ")";
        retryCode_ =
            code == 4000 ? "unavailable_not_installed" : "unavailable";
        retryStage_ = stage;
        retryCloseCode_ = code;
        setStatus(Status::Unavailable,
                  retryDetailBase_ + "; retrying in " +
                      std::to_string(retryInSec(retryAfterMs_,
                                                in.nowMs)) + "s",
                  retryCode_, stage, code);
    }

    void stopPresence(JNIEnv* env, const Input& in, bool sendClear) {
        if (!started_.load()) return;
        if (sendClear && loadOk_) {
            const std::string nonce = nextNonce();
            pendingNonce_ = nonce;
            sendFrame(env, in, buildClearFrame(::getpid(), nonce),
                      false, false, true);
        }
        jmethodID stop = bridgeMethod(env, "stop", "()V");
        if (stop) env->CallStaticVoidMethod(bridgeClass_, stop);
        if (env->ExceptionCheck()) captureExc(env, "close");
        started_.store(false);
        ready_ = false;
        readySeen_ = false;
        echoConfirmed_ = false;
        pendingNonce_.clear();
        {
            std::lock_guard lock(mu_);
            echoSummary_.clear();
        }
        planner_.resetSession();
        clearMarker(in);
    }

    void handleFrame(const ParsedFrame& parsed, const Input& in) {
        if (parsed.kind == FrameKind::Ready) {
            ready_ = true;
            readySeen_ = true;
            // A different READY account forgets the learned fallback.
            planner_.noteReadyUser(parsed.readyUsername);
            {
                std::lock_guard lock(mu_);
                readyUser_ = parsed.readyUsername;
            }
            if (echoConfirmed_) {
                bridgeAttempt_ = 0;
                planner_.confirmed();
            }
            __android_log_print(ANDROID_LOG_INFO, "AurelisDiscord",
                                "READY user=%s v=%d",
                                parsed.readyUsername.c_str(),
                                parsed.readyVersion);
        } else if (parsed.kind == FrameKind::Error &&
                   !pendingNonce_.empty() &&
                   parsed.nonce == pendingNonce_) {
            pendingNonce_.clear();
            lastRejectCode_ = parsed.errorCode;
            // Beta11: only a definitive rejection advances/learns
            // the fallback chain; rate-limit/transient/unknown
            // errors keep cover/timestamps/type and only back off.
            const ErrorClass cls = classifyError(
                parsed.errorCode, parsed.errorMessage);
            const bool resend = planner_.rejected(
                in.nowMs, pendingCover_, pendingTimestamps_,
                jitter01(in.nowMs), cls,
                int64_t(parsed.retryAfterSec) * 1000);
            if (cls != ErrorClass::Definitive) {
                const bool rateLimited =
                    parsed.errorCode == 429 ||
                    parsed.retryAfterSec > 0;
                setStatus(Status::Error,
                          transientDetailText(
                              parsed.errorCode,
                              retryInSec(planner_.retryAfterMs(),
                                         in.nowMs),
                              rateLimited),
                          rateLimited ? "rate_limited"
                                      : "transient_error",
                          "frame", parsed.errorCode);
            } else if (resend) {
                setStatus(Status::Connecting,
                          "Discord rejected the presence (error " +
                              std::to_string(parsed.errorCode) +
                              "); retrying with fallback",
                          "rejected_fallback", "frame",
                          parsed.errorCode);
            } else {
                setStatus(Status::Error,
                          rejectedDetailText(
                              parsed.errorCode,
                              retryInSec(planner_.retryAfterMs(),
                                         in.nowMs)),
                          "rejected", "frame", parsed.errorCode);
            }
        } else if (parsed.kind == FrameKind::SetActivityOk &&
                   !pendingNonce_.empty() &&
                   parsed.nonce == pendingNonce_) {
            pendingNonce_.clear();
            echoConfirmed_ = true;
            if (readySeen_) {
                // READY + echo: proven end to end, reset backoff.
                bridgeAttempt_ = 0;
                planner_.confirmed();
            } else {
                planner_.accepted();
            }
            {
                std::lock_guard lock(mu_);
                echoSummary_ = echoSummary(parsed);
            }
            __android_log_print(
                ANDROID_LOG_INFO, "AurelisDiscord",
                "SET_ACTIVITY echo name=%s type=%d details=%s "
                "app=%s assets=%d timestamps=%d",
                parsed.echoName.c_str(), parsed.echoType,
                parsed.echoDetails.c_str(), parsed.echoAppId.c_str(),
                parsed.echoAssets ? 1 : 0,
                parsed.echoTimestamps ? 1 : 0);
            setStatus(Status::Active, activeDetail(), "active", "frame");
        }
    }

    void process(JNIEnv* env, const Input& in) {
        checkCrashMarker(in);
        // Any Discord setting change cancels backoff (connection and
        // presence) and resets the learned fallback, even while not
        // started.  The planner applies the same rule in update();
        // its 1.5 s rate limit is never reset.
        const int chosen = in.activityType == 2 ? 2 : 0;
        if ((seenProcessSettings_ &&
            (in.enabled != procEnabled_ || in.showCover != procCover_ ||
             in.showProgress != procProgress_ || chosen != procType_)) ||
            retryRequested_.exchange(false)) {
            retryAfterMs_ = 0;
            loadRetryAfterMs_ = 0;
            planner_.cancelBackoff();
            planner_.resetLearned();
        }
        seenProcessSettings_ = true;
        procEnabled_ = in.enabled;
        procCover_ = in.showCover;
        procProgress_ = in.showProgress;
        procType_ = chosen;

        if (!in.enabled) {
            if (started_.load()) stopPresence(env, in, true);
            retryAfterMs_ = 0;
            // Toggle OFF always reads Off, even while a marker
            // disable is still armed internally for the next ON.
            setStatus(Status::Off, "Off", "off", "");
            return;
        }
        if (crashDisabled_.load()) {
            setStatus(Status::Error, disabledDetail(crashStage_),
                      "disabled_marker", crashStage_);
            return;
        }
        if (!started_.load()) {
            // Launch deferral for a carried-over ON: never bind while
            // Minecraft is still launching.
            bool manual = false;
            {
                std::lock_guard lock(mailMu_);
                manual = manualArm_;
            }
            if (!manual &&
                (!in.launchStable ||
                 in.nowMs - firstTickMs_.load() < kLaunchDeferMs)) {
                setStatus(Status::Connecting,
                          "Discord waiting for stable launch",
                          "waiting_launch", "bind");
                return;
            }
            if (in.nowMs < retryAfterMs_ ||
                in.nowMs < loadRetryAfterMs_) {
                const int64_t deadline =
                    std::max(retryAfterMs_, loadRetryAfterMs_);
                if (!retryDetailBase_.empty())
                    setStatus(Status::Unavailable,
                              retryDetailBase_ + "; retrying in " +
                                  std::to_string(
                                      retryInSec(deadline, in.nowMs)) +
                                  "s",
                              retryCode_, retryStage_,
                              retryCloseCode_);
                return;
            }
            if (!ensureBridgeLoaded(env, in)) return;
            markStage(in, "bind");
            jmethodID start = bridgeMethod(env, "start", "(J)I");
            if (!start) {
                clearMarker(in);
                retryAfterMs_ = in.nowMs + backoffDelayMs(
                    bridgeAttempt_++, jitter01(in.nowMs));
                retryDetailBase_ =
                    "Discord unavailable (stage: bind, bridge method "
                    "missing)";
                retryCode_ = "unavailable";
                retryStage_ = "bind";
                retryCloseCode_ = 0;
                return;
            }
            const int rc = env->CallStaticIntMethod(
                bridgeClass_, start, static_cast<jlong>(kApplicationId));
            if (env->ExceptionCheck()) captureExc(env, "bind");
            if (rc == -1) {
                // No Activity yet; retry on the next tick, no backoff.
                clearMarker(in);
                setStatus(Status::Connecting,
                          "Connecting to Discord (bind: waiting for activity)",
                          "connecting", "bind");
                return;
            }
            if (rc < 0) {
                handleClosed(env, in, "bind");
                return;
            }
            started_.store(true);
            ready_ = false;
            readySeen_ = false;
            echoConfirmed_ = false;
            connectStartMs_ = in.nowMs;
            lastAliveCheckMs_ = in.nowMs;
            setStatus(Status::Connecting, "Connecting to Discord (bind)",
                      "connecting", "bind");
            return;
        }

        // Started: poll bridge state, drain every queued frame, and
        // probe binder liveness (local check only, no resend).
        const int state = callInt(env, "state");
        if (state == 4) {  // STATE_CLOSED
            handleClosed(env, in, "close");
            return;
        }
        if (state == 1 && in.nowMs - connectStartMs_ > kBindTimeoutMs) {
            handleClosed(env, in, "bind", 1006, "bind timed out");
            return;
        }
        if (state >= 2) clearMarker(in);  // handshake survived, once
        for (int drained = 0; drained < 32; ++drained) {
            const std::string frame = callString(env, "pollFrame");
            if (frame.empty()) break;
            handleFrame(parseFrame(frame), in);
        }
        if (state == 3) ready_ = true;
        if (state >= 2 &&
            in.nowMs - lastAliveCheckMs_ >= kBinderAliveCheckMs) {
            lastAliveCheckMs_ = in.nowMs;
            if (!callBoolean(env, "isBinderAlive")) {
                handleClosed(env, in, "binder", 1006,
                             "connection binder died");
                return;
            }
        }

        const bool canSend = state >= 2 &&
            (ready_ || in.nowMs - connectStartMs_ > kReadyWaitMs);
        if (!canSend) {
            if (status_.load() != Status::Active)
                setStatus(Status::Connecting,
                          state >= 2 ? "Connecting to Discord (connect)"
                                     : "Connecting to Discord (bind)",
                          "connecting", state >= 2 ? "connect" : "bind");
            return;
        }

        if (auto cmd = planner_.update(in)) {
            const std::string nonce = nextNonce();
            pendingNonce_ = nonce;
            if (cmd->clear) {
                if (sendFrame(env, in, buildClearFrame(::getpid(), nonce),
                              false, false, true)) {
                    pendingNonce_.clear();
                    setStatus(Status::Connecting,
                              "Connected; nothing playing",
                              "nothing_playing", "frame");
                }
            } else if (sendFrame(
                           env, in,
                           buildSetActivityFrame(cmd->activity,
                                                 ::getpid(), nonce),
                           !cmd->activity.largeImage.empty(),
                           cmd->activity.startMs != 0 ||
                               cmd->activity.endMs != 0,
                           false)) {
                setStatus(Status::Connecting,
                          "Connecting to Discord (frame)",
                          "connecting", "frame");
            }
            return;
        }

        // Nothing new to send: settle the status line.  A rejected
        // presence is never reported as "nothing playing".
        if (planner_.transientEpisode()) {
            setStatus(Status::Error,
                      transientDetailText(
                          lastRejectCode_,
                          retryInSec(planner_.retryAfterMs(), in.nowMs),
                          lastRejectCode_ == 429),
                      lastRejectCode_ == 429 ? "rate_limited"
                                             : "transient_error",
                      "frame", lastRejectCode_);
        } else if (planner_.rejectedEpisode()) {
            setStatus(Status::Error,
                      rejectedDetailText(
                          lastRejectCode_,
                          retryInSec(planner_.retryAfterMs(), in.nowMs)),
                      "rejected", "frame", lastRejectCode_);
        } else if (planner_.awaitingResend()) {
            setStatus(Status::Connecting,
                      "Discord rejected the presence (error " +
                          std::to_string(lastRejectCode_) +
                          "); retrying with fallback",
                      "rejected_fallback", "frame", lastRejectCode_);
        } else if (!pendingNonce_.empty() && !pendingUnconfirmed_ &&
                   in.nowMs - pendingSentMs_ > kReplyWaitMs) {
            pendingUnconfirmed_ = true;
            setStatus(Status::Connecting,
                      sentUnconfirmedDetailText(planner_.type(),
                                                planner_.typeFallback()),
                      "sent_unconfirmed", "frame");
        } else if (pendingNonce_.empty() && !planner_.active()) {
            setStatus(Status::Connecting, "Connected; nothing playing",
                      "nothing_playing", "frame");
        }
    }
};
#endif  // __ANDROID__

}  // namespace lm_discord
