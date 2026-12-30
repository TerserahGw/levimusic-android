#pragma once

// Discord Rich Presence (1.9.10 Beta9 "Discord Marker Fix"; bridge
// introduced in Beta8 "Discord RPC Bridge").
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
// Beta8 transport is an Aurelis-written Java bridge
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
// Safety kept from Beta7: a carried-over ON never binds during launch
// (stable-launch signal plus kLaunchDeferMs; an explicit in-session
// toggle may start sooner), all work runs on a dedicated Discord
// thread fed by a mailbox (tick() never blocks), and a persistent
// marker records the stage before bind so a process death there
// disables Discord on the next launch until toggled off/on.  The
// marker is a plain file in the mod config directory; no code is
// loaded from there.  Beta9: the marker is honoured ONLY when it was
// written by this exact version at a current stage (bind /
// bridge-load).  Beta8 ignored the version field, so Beta7's leftover
// native-stage marker kept Discord disabled in Beta8 with the same
// status text even though the SDK was gone.  A marker from any other
// version, or with a legacy SDK-era stage, is stale: it is deleted
// and Discord proceeds normally, so an update that fixes a crash can
// never be blocked by the previous version's marker.
//
// Privacy contract: only song title, artist, optional cover URL and
// optional start/end timestamps are sent.  Profile name, private
// playlist, world/server, lyrics and tokens are never read by this code.  No OAuth/account login, no user token, no PC bridge: the
// installed, logged-in Discord app owns the session.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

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
inline constexpr int64_t kRetryMs = 30000;
// Carried-over ON must not bind Discord during Minecraft launch.
inline constexpr int64_t kLaunchDeferMs = 45000;
// If no READY frame arrives this long after the handshake, send anyway
// (labelled sent-unconfirmed until a reply lands) instead of waiting
// forever on a protocol variant.
inline constexpr int64_t kReadyWaitMs = 8000;
// A SET_ACTIVITY with no reply after this long is reported as
// "Active (sent, unconfirmed)" while the connection stays up.
inline constexpr int64_t kReplyWaitMs = 5000;
// Binding that never completes is abandoned and retried with backoff.
inline constexpr int64_t kBindTimeoutMs = 15000;
// Version stamped into crash markers.  Only a marker carrying THIS
// exact version at a current stage disables Discord; anything else
// (older/newer version, missing version, legacy SDK-era stage) is
// stale and cleared.  Bump together with BETA_ITERATION/manifest.
inline constexpr const char* kMarkerVersion = "1.9.10009";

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

// Status shown while a same-version marker disables Discord.  It
// only ever describes a crash in this version, never a legacy one.
inline std::string disabledDetail(const std::string& stage) {
    return "Discord disabled after a crash in this version (stage: " +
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
    // Chosen activity type: 0 Playing (default; Discord renders it
    // for every application) or 2 Listening (optional; Beta8 device
    // test reached Active (Listening) with no profile card at all,
    // and the SDK header itself calls only Playing really relevant).
    int activityType = 0;
    bool playing = false;
    std::string title;
    std::string artist;
    std::string coverUrl;
    int64_t elapsedMs = 0;
    int64_t durationMs = 0;
    int64_t nowMs = 0;      // monotonic, for rate-limit/pause timing
    int64_t epochSec = 0;   // wall clock, for Discord timestamps
    // True once the launch is demonstrably stable (world entered or
    // mod menu opened).  Auto-bind waits for this plus kLaunchDeferMs.
    bool launchStable = false;
    // Mod config directory, used ONLY for the plain-text marker files.
    std::string markerDir;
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
    // Beta8 sent seconds, which read as a 1970 activity.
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

// Pure policy: dedupe, rate-limit, seek detection, pause-long clear,
// Listening -> Playing fallback, then cover-drop fallback.  The raw
// HTTPS cover URL goes in large_image first (the Social SDK documents
// external image URLs there); if Discord rejects the frame, the retry
// drops the cover instead of losing presence.  Host-testable.
class Planner {
public:
    std::optional<Command> update(const Input& in) {
        if (!in.enabled || in.title.empty()) {
            pausedSinceMs_ = 0;
            if (active_) {
                active_ = false;
                last_.reset();
                Command c; c.clear = true; return c;
            }
            return std::nullopt;
        }
        if (in.nowMs < retryAfterMs_) return std::nullopt;

        const int chosen = in.activityType == 2 ? 2 : 0;
        if (chosen != chosenType_) {
            // User changed the choice: fresh fallback chain.
            chosenType_ = chosen;
            typeFallback_ = false;
            coverRejected_ = false;
            last_.reset();
            lastSentMs_ = 0;
        }
        Activity want;
        want.type = type();
        want.details = truncateUtf8(in.title, 128);
        // Discord requires 2-128 characters for details/state.
        if (want.details.size() < 2) want.details += ' ';
        std::string state = in.artist.empty() ? "Aurelis Lyra" : in.artist;
        if (!in.playing) {
            if (pausedSinceMs_ == 0) pausedSinceMs_ = in.nowMs;
            if (in.nowMs - pausedSinceMs_ >= kPauseClearMs) {
                if (active_) {
                    active_ = false;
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
        if (in.showCover && !coverRejected_ && validCoverUrl(in.coverUrl)) {
            want.largeImage = in.coverUrl;
            // Ana's device screenshot: large_text renders as the
            // card's third line, duplicating the title.  Show the
            // app name there instead.
            want.largeText = "Aurelis Lyra";
        }
        if (in.playing && in.showProgress && in.epochSec > 0) {
            const int64_t elapsed = std::max<int64_t>(0, in.elapsedMs);
            want.startMs = static_cast<uint64_t>(
                std::max<int64_t>(0, in.epochSec * 1000 - elapsed));
            if (in.durationMs > elapsed) {
                want.endMs = static_cast<uint64_t>(
                    in.epochSec * 1000 + (in.durationMs - elapsed));
            }
        }

        if (last_ && same(*last_, want)) return std::nullopt;
        if (lastSentMs_ != 0 && in.nowMs - lastSentMs_ < kMinUpdateMs)
            return std::nullopt;  // latest state is sent on a later tick
        last_ = want;
        lastSentMs_ = in.nowMs;
        active_ = true;
        Command c; c.activity = want; return c;
    }

    // Discord answered the SET_ACTIVITY with an ERROR frame.  Fall
    // back to the other activity type once and resend; next drop the
    // cover and resend; only then back off instead of spamming RPC.
    void rejected(int64_t nowMs, bool coverWasSent) {
        if (!typeFallback_) {
            typeFallback_ = true;
            last_.reset();
            lastSentMs_ = 0;
            return;
        }
        if (coverWasSent && !coverRejected_) {
            coverRejected_ = true;
            last_.reset();
            lastSentMs_ = 0;
            return;
        }
        active_ = false;
        last_.reset();
        retryAfterMs_ = nowMs + kRetryMs;
    }

    void accepted() { retryAfterMs_ = 0; }
    // Connection dropped: forget what was sent so the next connection
    // re-sends, but keep the learned type/cover fallbacks.
    void resetSession() {
        active_ = false;
        last_.reset();
        lastSentMs_ = 0;
        pausedSinceMs_ = 0;
    }
    // Effective type actually sent (chosen, or the other type after
    // a rejection fallback).
    int type() const {
        return typeFallback_ ? (chosenType_ == 2 ? 0 : 2) : chosenType_;
    }
    int chosenType() const { return chosenType_; }
    bool typeFallback() const { return typeFallback_; }
    bool active() const { return active_; }
    bool coverRejected() const { return coverRejected_; }

private:
    static bool same(const Activity& a, const Activity& b) {
        if (a.type != b.type || a.details != b.details || a.state != b.state ||
            a.largeImage != b.largeImage) return false;
        auto close = [](uint64_t x, uint64_t y) {
            if (x == 0 || y == 0) return x == y;
            return (x > y ? x - y : y - x) <= 2000;  // poll jitter, not a seek
        };
        return close(a.startMs, b.startMs) && close(a.endMs, b.endMs);
    }

    int chosenType_ = -1;
    bool typeFallback_ = false;
    bool coverRejected_ = false;
    bool active_ = false;
    int64_t pausedSinceMs_ = 0;
    int64_t lastSentMs_ = 0;
    int64_t retryAfterMs_ = 0;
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
    // SET_ACTIVITY reply echo: what Discord says it stored.  Beta9
    // surfaces this in the status detail because Beta8 reached
    // "Active (Listening)" while Ana's profile showed nothing at
    // all; the echo proves whether Discord stored the activity,
    // and with which type/cover/timestamps.  Sanitized, no tokens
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

// Defensive substring parse: Discord's exact key order/spacing is not
// ours to assume, and a malformed frame must never break the bridge.
inline ParsedFrame parseFrame(const std::string& frame) {
    ParsedFrame out;
    auto stringField = [&](const char* key) -> std::string {
        const std::string needle = std::string("\"") + key + "\"";
        size_t at = frame.find(needle);
        if (at == std::string::npos) return {};
        at = frame.find(':', at + needle.size());
        if (at == std::string::npos) return {};
        at = frame.find('"', at);
        if (at == std::string::npos) return {};
        std::string value;
        for (size_t i = at + 1; i < frame.size(); ++i) {
            if (frame[i] == '\\' && i + 1 < frame.size()) {
                value += frame[++i];
            } else if (frame[i] == '"') {
                return value;
            } else {
                value += frame[i];
            }
        }
        return {};
    };
    auto intField = [&](const char* key) -> int {
        const std::string needle = std::string("\"") + key + "\"";
        size_t at = frame.find(needle);
        if (at == std::string::npos) return -1;
        at = frame.find(':', at + needle.size());
        if (at == std::string::npos) return -1;
        return std::atoi(frame.c_str() + at + 1);
    };
    auto clean = [](std::string value) {
        for (char& c : value)
            if (static_cast<unsigned char>(c) < 0x20) c = ' ';
        return truncateUtf8(value, 48);
    };
    out.nonce = stringField("nonce");
    const std::string cmd = stringField("cmd");
    const std::string evt = stringField("evt");
    if (evt == "READY") {
        out.kind = FrameKind::Ready;
        out.readyUsername = clean(stringField("username"));
        out.readyVersion = intField("v");
    } else if (evt == "ERROR") {
        out.kind = FrameKind::Error;
        const size_t at = frame.find("\"code\"");
        if (at != std::string::npos) {
            const size_t colon = frame.find(':', at);
            if (colon != std::string::npos)
                out.errorCode = std::atoi(frame.c_str() + colon + 1);
        }
    } else if (cmd == "SET_ACTIVITY") {
        out.kind = FrameKind::SetActivityOk;
        out.echoName = clean(stringField("name"));
        out.echoDetails = clean(stringField("details"));
        out.echoAppId = clean(stringField("application_id"));
        out.echoType = intField("type");
        out.echoAssets = frame.find("\"assets\"") != std::string::npos;
        out.echoTimestamps =
            frame.find("\"timestamps\"") != std::string::npos;
    }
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

    // Called from the music worker thread.  Mailbox only: never binds,
    // never blocks.  A dedicated Discord thread does every stage
    // (dex load, bind, connect, frame send, clear), so Discord can
    // never stall the music worker, render thread or main thread,
    // and launch is never gated on it.
    void tick(JNIEnv* env, const Input& in) {
        if (!env) return;
        if (!vm_) env->GetJavaVM(&vm_);
        {
            std::lock_guard lock(mailMu_);
            if (firstTickMs_ == 0) firstTickMs_ = in.nowMs;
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
                if (crashDisabled_) {
                    crashDisabled_ = false;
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
        if (thread_.joinable()) thread_.detach();
        status_ = Status::Off;
    }

private:
    Planner planner_;
    std::atomic<Status> status_{Status::Off};
    mutable std::mutex mu_;
    std::string detail_ = "Off";
    jclass bridgeClass_ = nullptr;  // global ref, kept for process life
    jobject loaderRef_ = nullptr;   // global ref: dex loader stays alive
    bool loadOk_ = false;
    int64_t loadRetryAfterMs_ = 0;
    bool started_ = false;          // bind requested, not yet stopped
    bool ready_ = false;            // READY (or first) frame seen
    int64_t connectStartMs_ = 0;
    int64_t retryAfterMs_ = 0;
    int lastFrameSeq_ = 0;
    uint64_t nonceCounter_ = 0;
    std::string pendingNonce_;
    bool pendingCover_ = false;
    int64_t pendingSentMs_ = 0;
    bool pendingUnconfirmed_ = false;
    JavaVM* vm_ = nullptr;
    std::thread thread_;
    bool threadStarted_ = false;
    std::mutex mailMu_;
    std::condition_variable mailCv_;
    Input latest_;
    bool hasLatest_ = false;
    bool stopping_ = false;
    bool manualArm_ = false;
    bool seenTick_ = false;
    bool prevEnabled_ = false;
    int64_t firstTickMs_ = 0;
    std::string echoSummary_;   // last SET_ACTIVITY reply echo
    std::string readyUser_;     // READY handshake account name
    bool markerChecked_ = false;
    bool crashDisabled_ = false;
    std::string crashStage_;

    void setStatus(Status s, const std::string& detail) {
        status_ = s;
        std::lock_guard lock(mu_);
        detail_ = detail;
    }

    std::string activeDetail(bool unconfirmed) {
        std::string detail = planner_.type() == 2
                ? "Active (Listening" : "Active (Playing";
        if (planner_.typeFallback()) detail += " fallback";
        detail += ")";
        if (planner_.coverRejected()) detail += " (cover rejected)";
        if (unconfirmed) detail += " (sent, unconfirmed)";
        // Active means Discord accepted the frame; another activity
        // may still be displayed first on the profile.  The echo
        // shows what Discord stored, for screenshot diagnosis.
        if (!echoSummary_.empty()) detail += " [" + echoSummary_ + "]";
        return detail;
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
        setStatus(Status::Connecting,
                  std::string("Connecting to Discord (") + stage + ")");
    }
    void clearMarker(const Input& in) {
        if (in.markerDir.empty()) return;
        std::error_code ec;
        std::filesystem::remove(
            markerPath(in.markerDir, "discord-load-in-progress.txt"), ec);
    }
    // Once per launch: a leftover marker means the process died
    // during that stage last time.  Only a same-version marker at a
    // current stage keeps Discord off this launch (until the user
    // toggles off/on); a stale marker - older version or legacy
    // SDK-era stage, e.g. Beta7's native crash surviving into
    // Beta8/Beta9 - is deleted and Discord proceeds normally.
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
        clearMarker(in);
        crashDisabled_ = true;
        crashStage_ = stage;
    }

    // ---- thread / mailbox -------------------------------------------
    void ensureThread() {
        std::lock_guard lock(mailMu_);
        if (threadStarted_) return;
        threadStarted_ = true;
        thread_ = std::thread([this] { threadMain(); });
    }

    void threadMain() {
        JNIEnv* env = nullptr;
        if (!vm_ || vm_->AttachCurrentThread(&env, nullptr) != JNI_OK || !env)
            return;
        while (true) {
            Input in;
            bool stopping = false;
            {
                std::unique_lock lock(mailMu_);
                mailCv_.wait_for(lock, std::chrono::milliseconds(250),
                                 [&] { return hasLatest_ || stopping_; });
                in = latest_;
                hasLatest_ = false;
                stopping = stopping_;
                // Periodic re-process while active so pause-clear,
                // reply timeouts and retries advance without input.
                if (!stopping && (started_ || in.enabled))
                    in.nowMs = std::max(in.nowMs, monotonicMs());
            }
            if (stopping) {
                stopPresence(env, in, true);
                break;
            }
            process(env, in);
        }
        vm_->DetachCurrentThread();
    }

    static int64_t monotonicMs() {
        using namespace std::chrono;
        return duration_cast<milliseconds>(
                   steady_clock::now().time_since_epoch()).count();
    }

    // ---- JNI helpers --------------------------------------------------
    std::string captureExc(JNIEnv* env, const char* stage) {
        if (!env->ExceptionCheck()) return {};
        jthrowable exc = env->ExceptionOccurred();
        env->ExceptionClear();
        std::string name = "Throwable", message;
        if (exc) {
            jclass cls = env->GetObjectClass(exc);
            if (cls) {
                jmethodID getName = env->GetMethodID(
                    env->FindClass("java/lang/Class"), "getName",
                    "()Ljava/lang/String;");
                if (getName) {
                    auto s = static_cast<jstring>(
                        env->CallObjectMethod(cls, getName));
                    if (s) {
                        const char* chars = env->GetStringUTFChars(s, nullptr);
                        if (chars) { name = chars; env->ReleaseStringUTFChars(s, chars); }
                        env->DeleteLocalRef(s);
                    }
                }
                env->DeleteLocalRef(cls);
            }
            jmethodID getMessage = env->GetMethodID(
                env->FindClass("java/lang/Throwable"), "getMessage",
                "()Ljava/lang/String;");
            if (getMessage) {
                auto s = static_cast<jstring>(
                    env->CallObjectMethod(exc, getMessage));
                if (s) {
                    const char* chars = env->GetStringUTFChars(s, nullptr);
                    if (chars) { message = chars; env->ReleaseStringUTFChars(s, chars); }
                    env->DeleteLocalRef(s);
                }
            }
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

    jmethodID bridgeMethod(JNIEnv* env, const char* name, const char* sig) {
        if (!bridgeClass_) return nullptr;
        jmethodID mid = env->GetStaticMethodID(bridgeClass_, name, sig);
        if (!mid) captureExc(env, "bridge-method");
        return mid;
    }

    int callInt(JNIEnv* env, const char* name) {
        jmethodID mid = bridgeMethod(env, name, "()I");
        if (!mid) return -100;
        const int value = env->CallStaticIntMethod(bridgeClass_, mid);
        if (env->ExceptionCheck()) { captureExc(env, name); return -100; }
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
            loadRetryAfterMs_ = in.nowMs + kRetryMs;
            clearMarker(in);
            setStatus(Status::Unavailable,
                      "Discord unavailable (bridge-load: " + why + ")");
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
                   bool coverWasSent, bool isClear) {
        jmethodID mid = bridgeMethod(env, "send", "(Ljava/lang/String;)I");
        if (!mid) return false;
        jstring text = env->NewStringUTF(frame.c_str());
        const int rc = env->CallStaticIntMethod(bridgeClass_, mid, text);
        if (text) env->DeleteLocalRef(text);
        if (env->ExceptionCheck()) captureExc(env, "frame");
        if (rc != 0) {
            const std::string why = sanitize(callString(env, "lastError"));
            setStatus(Status::Unavailable,
                      "Discord unavailable (frame: " +
                      (why.empty() ? std::string("send failed") : why) + ")");
            handleClosed(env, in);
            return false;
        }
        if (!isClear) {
            pendingCover_ = coverWasSent;
            pendingSentMs_ = in.nowMs;
            pendingUnconfirmed_ = false;
        }
        return true;
    }

    // Connection ended (onClose, bind/connect failure, send failure):
    // stop cleanly, forget sent state, back off, name the stage.
    void handleClosed(JNIEnv* env, const Input& in) {
        const int code = callInt(env, "closeCode");
        std::string reason = sanitize(callString(env, "closeReason"));
        if (reason.empty()) reason = sanitize(callString(env, "lastError"));
        jmethodID stop = bridgeMethod(env, "stop", "()V");
        if (stop) env->CallStaticVoidMethod(bridgeClass_, stop);
        if (env->ExceptionCheck()) captureExc(env, "close");
        started_ = false;
        ready_ = false;
        pendingNonce_.clear();
        echoSummary_.clear();
        planner_.resetSession();
        retryAfterMs_ = in.nowMs + kRetryMs;
        clearMarker(in);
        std::string detail = "Discord unavailable, not logged in, or "
                             "activity sharing off";
        detail += " (close " + std::to_string(code);
        if (!reason.empty()) detail += ": " + reason;
        detail += ")";
        setStatus(Status::Unavailable, detail);
    }

    void stopPresence(JNIEnv* env, const Input& in, bool sendClear) {
        if (!started_) return;
        if (sendClear && loadOk_) {
            const std::string nonce = nextNonce();
            pendingNonce_ = nonce;
            sendFrame(env, in, buildClearFrame(::getpid(), nonce),
                      false, true);
        }
        jmethodID stop = bridgeMethod(env, "stop", "()V");
        if (stop) env->CallStaticVoidMethod(bridgeClass_, stop);
        if (env->ExceptionCheck()) captureExc(env, "close");
        started_ = false;
        ready_ = false;
        pendingNonce_.clear();
        echoSummary_.clear();
        planner_.resetSession();
        clearMarker(in);
    }

    void process(JNIEnv* env, const Input& in) {
        checkCrashMarker(in);
        if (!in.enabled) {
            if (started_) stopPresence(env, in, true);
            retryAfterMs_ = 0;
            // Toggle OFF always reads Off, even while a marker
            // disable is still armed internally for the next ON.
            setStatus(Status::Off, "Off");
            return;
        }
        if (crashDisabled_) {
            setStatus(Status::Error, disabledDetail(crashStage_));
            return;
        }
        if (!started_) {
            // Launch deferral for a carried-over ON: never bind while
            // Minecraft is still launching.
            bool manual = false;
            {
                std::lock_guard lock(mailMu_);
                manual = manualArm_;
            }
            if (!manual &&
                (!in.launchStable ||
                 in.nowMs - firstTickMs_ < kLaunchDeferMs)) {
                setStatus(Status::Connecting,
                          "Discord waiting for stable launch");
                return;
            }
            if (in.nowMs < retryAfterMs_) return;
            if (!ensureBridgeLoaded(env, in)) return;
            markStage(in, "bind");
            jmethodID start = bridgeMethod(env, "start", "(J)I");
            if (!start) {
                clearMarker(in);
                retryAfterMs_ = in.nowMs + kRetryMs;
                return;
            }
            const int rc = env->CallStaticIntMethod(
                bridgeClass_, start, static_cast<jlong>(kApplicationId));
            if (env->ExceptionCheck()) captureExc(env, "bind");
            if (rc == -1) {
                // No Activity yet; retry on the next tick, no backoff.
                clearMarker(in);
                setStatus(Status::Connecting,
                          "Connecting to Discord (bind: waiting for activity)");
                return;
            }
            if (rc < 0) {
                handleClosed(env, in);
                return;
            }
            started_ = true;
            ready_ = false;
            connectStartMs_ = in.nowMs;
            lastFrameSeq_ = callInt(env, "frameSeq");
            setStatus(Status::Connecting, "Connecting to Discord (bind)");
            return;
        }

        // Started: poll bridge state and incoming frames.
        const int state = callInt(env, "state");
        if (state == 4) {  // STATE_CLOSED
            handleClosed(env, in);
            return;
        }
        if (state == 1 && in.nowMs - connectStartMs_ > kBindTimeoutMs) {
            setStatus(Status::Unavailable,
                      "Discord unavailable (bind: timeout)");
            handleClosed(env, in);
            return;
        }
        if (state >= 2) clearMarker(in);  // handshake survived
        const int seq = callInt(env, "frameSeq");
        if (seq != lastFrameSeq_) {
            lastFrameSeq_ = seq;
            const ParsedFrame parsed =
                parseFrame(callString(env, "lastFrame"));
            if (parsed.kind == FrameKind::Ready) {
                ready_ = true;
                readyUser_ = parsed.readyUsername;
                __android_log_print(ANDROID_LOG_INFO, "AurelisDiscord",
                                    "READY user=%s v=%d",
                                    readyUser_.c_str(),
                                    parsed.readyVersion);
            } else if (parsed.kind == FrameKind::Error &&
                       !pendingNonce_.empty() &&
                       parsed.nonce == pendingNonce_) {
                pendingNonce_.clear();
                planner_.rejected(in.nowMs, pendingCover_);
                setStatus(Status::Connecting,
                          "Connecting to Discord (frame rejected " +
                          std::to_string(parsed.errorCode) + ", retrying)");
            } else if (parsed.kind == FrameKind::SetActivityOk &&
                       !pendingNonce_.empty() &&
                       parsed.nonce == pendingNonce_) {
                pendingNonce_.clear();
                planner_.accepted();
                echoSummary_ = echoSummary(parsed);
                __android_log_print(
                    ANDROID_LOG_INFO, "AurelisDiscord",
                    "SET_ACTIVITY echo name=%s type=%d details=%s "
                    "app=%s assets=%d timestamps=%d user=%s",
                    parsed.echoName.c_str(), parsed.echoType,
                    parsed.echoDetails.c_str(), parsed.echoAppId.c_str(),
                    parsed.echoAssets ? 1 : 0,
                    parsed.echoTimestamps ? 1 : 0, readyUser_.c_str());
                setStatus(Status::Active, activeDetail(false));
            }
        }
        if (state == 3) ready_ = true;

        const bool canSend = state >= 2 &&
            (ready_ || in.nowMs - connectStartMs_ > kReadyWaitMs);
        if (!canSend) {
            if (status_.load() != Status::Active)
                setStatus(Status::Connecting,
                          state >= 2 ? "Connecting to Discord (connect)"
                                     : "Connecting to Discord (bind)");
            return;
        }

        if (auto cmd = planner_.update(in)) {
            const std::string nonce = nextNonce();
            pendingNonce_ = nonce;
            if (cmd->clear) {
                if (sendFrame(env, in, buildClearFrame(::getpid(), nonce),
                              false, true)) {
                    pendingNonce_.clear();
                    setStatus(Status::Connecting,
                              "Connected; nothing playing");
                }
            } else if (sendFrame(env, in,
                                 buildSetActivityFrame(cmd->activity,
                                                       ::getpid(), nonce),
                                 !cmd->activity.largeImage.empty(),
                                 false)) {
                if (status_.load() != Status::Active)
                    setStatus(Status::Connecting,
                              "Connecting to Discord (frame)");
            }
            return;
        }

        // Nothing new to send: settle the status line.
        if (!pendingNonce_.empty() && !pendingUnconfirmed_ &&
            in.nowMs - pendingSentMs_ > kReplyWaitMs) {
            pendingUnconfirmed_ = true;
            planner_.accepted();
            setStatus(Status::Active, activeDetail(true));
        } else if (pendingNonce_.empty() && !planner_.active()) {
            setStatus(Status::Connecting, "Connected; nothing playing");
        }
    }
};
#endif  // __ANDROID__

}  // namespace lm_discord
