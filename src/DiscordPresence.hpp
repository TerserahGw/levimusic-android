#pragma once

// Discord Rich Presence (1.9.10 Beta5, loader fixed in Beta6,
// launch-safety rework in Beta7 after Beta6 stuck Ana's launch on a
// black screen with the toggle carried over ON).
//
// Public source contains only Aurelis' own bridge/policy code.  The
// proprietary Discord Social SDK is never committed: a public/CI build
// embeds an empty Discord payload, so the bridge reports "unavailable"
// and music is untouched.  A local beta build embeds discord.dex + the
// arm64 SDK library inside liblevimusic.so itself, because the
// LeviLauncher Android .levipack importer requires exactly one .so in
// the archive (Beta5's first packages, with a second .so entry, could
// not be imported).  Beta5 then extracted the dex + SDK library into
// the mod config directory and loaded them from there; Ana's device
// reported "Discord bridge failed to load" because that directory is
// shared/user-visible storage, not app-private, and Android refuses
// to load dynamic code from it.  Beta6 loads the dex from memory
// (InMemoryDexClassLoader over the resident payload, the same pattern
// as the Modern UI dex) and extracts only the SDK library into
// validated app-private cache (the EmbeddedEngine pattern).  Code is
// never loaded from shared storage, extraction happens only after the
// user turns the setting on, and every failure is contained here.
// Beta7 launch safety: with the toggle carried over ON, Beta6 ran the
// whole load (dex, System.load/JNI_OnLoad of a second copy of the SDK
// library whose SONAME matches LeviLauncher's own, a main-thread
// setEngineActivity post, client init) on the music worker during
// Minecraft launch and Ana stuck on a black screen.  Beta7 never
// auto-loads during launch: a carried-over ON waits for a stable
// launch signal plus a delay (an explicit in-session toggle may start
// sooner), every risky stage runs on a dedicated Discord thread so a
// hang cannot stall the music worker, render or main thread, and a
// persistent marker records the stage before each risky step so a
// crash/hang disables Discord on the next launch until the user
// toggles it off/on.  The marker is a plain file in the mod config
// directory; no code is ever loaded from there.
//
// Privacy contract: only song title, artist, optional cover URL and
// optional start/end timestamps are sent.  Profile name, playlist,
// world/server, lyrics and tokens are never read by this code.  There
// is no OAuth/account login, no user token and no PC bridge: the SDK's
// unauthenticated Android RPC talks to the installed Discord app.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <optional>
#include <string>
#include <vector>

#if defined(__ANDROID__)
#include <android/log.h>
#include <dlfcn.h>
#include <cstdarg>
#include <filesystem>
#include <fstream>
#include <jni.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace lm_discord {

// Non-secret Discord Application ID supplied by Ana (2026-12-30).
inline constexpr uint64_t kApplicationId = 1587795284900188325ULL;
inline constexpr int64_t kPauseClearMs = 60000;
inline constexpr int64_t kMinUpdateMs = 1500;
inline constexpr int64_t kRetryMs = 30000;
// Carried-over ON must not load Discord during Minecraft launch.
inline constexpr int64_t kLaunchDeferMs = 45000;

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
    bool playing = false;
    std::string title;
    std::string artist;
    std::string coverUrl;
    int64_t elapsedMs = 0;
    int64_t durationMs = 0;
    int64_t nowMs = 0;      // monotonic, for rate-limit/pause timing
    int64_t epochSec = 0;   // wall clock, for Discord timestamps
    // True once the launch is demonstrably stable (world entered or
    // mod menu opened).  Auto-load waits for this plus kLaunchDeferMs.
    bool launchStable = false;
    // Mod config directory, used ONLY for the plain-text crash marker
    // files.  No code is loaded from here (Beta5's failure).
    std::string markerDir;
};

struct Activity {
    int type = 2;  // 2 = Listening, 0 = Playing (fallback)
    std::string name = "Aurelis Lyra";
    std::string details;
    std::string state;
    std::string largeImage;
    std::string largeText;
    uint64_t startSec = 0;
    uint64_t endSec = 0;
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
    for (unsigned char c : url) if (c <= 0x20 || c == '"' || c == '<' || c == '>') return false;
    return true;
}

// Pure policy: dedupe, rate-limit, seek detection, pause-long clear and
// Listening -> Playing fallback.  Host-testable without the SDK.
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

        Activity want;
        want.type = type_;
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
        if (in.showCover && validCoverUrl(in.coverUrl)) {
            want.largeImage = in.coverUrl;
            want.largeText = want.details;
        }
        if (in.playing && in.showProgress && in.epochSec > 0) {
            const int64_t elapsed = std::max<int64_t>(0, in.elapsedMs);
            want.startSec = static_cast<uint64_t>(
                std::max<int64_t>(0, in.epochSec - elapsed / 1000));
            if (in.durationMs > elapsed) {
                want.endSec = static_cast<uint64_t>(
                    in.epochSec + (in.durationMs - elapsed) / 1000);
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

    // SDK rejected the update.  Listening is not guaranteed by the
    // Social SDK docs (Playing is the documented type), so fall back
    // once and resend; a Playing rejection backs off instead of
    // spamming RPC when Discord is absent / not logged in.
    void rejected(int64_t nowMs) {
        if (type_ == 2) {
            type_ = 0;
            last_.reset();
            lastSentMs_ = 0;
            return;
        }
        active_ = false;
        last_.reset();
        retryAfterMs_ = nowMs + kRetryMs;
    }

    void accepted() { retryAfterMs_ = 0; }
    int type() const { return type_; }
    bool active() const { return active_; }

private:
    static bool same(const Activity& a, const Activity& b) {
        if (a.type != b.type || a.details != b.details || a.state != b.state ||
            a.largeImage != b.largeImage) return false;
        auto close = [](uint64_t x, uint64_t y) {
            if (x == 0 || y == 0) return x == y;
            return (x > y ? x - y : y - x) <= 2;  // poll jitter, not a seek
        };
        return close(a.startSec, b.startSec) && close(a.endSec, b.endSec);
    }

    int type_ = 2;
    bool active_ = false;
    int64_t pausedSinceMs_ = 0;
    int64_t lastSentMs_ = 0;
    int64_t retryAfterMs_ = 0;
    std::optional<Activity> last_;
};

#if defined(__ANDROID__)
namespace detail {
// Minimal C ABI declarations for the dynamically loaded SDK.  These are
// Aurelis' own declarations of the opaque-handle calling convention;
// no proprietary header is copied into the repository.
struct Opaque { void* p = nullptr; };
struct DString { uint8_t* ptr = nullptr; size_t size = 0; };
using FreeFn = void (*)(void*);
using StatusCb = void (*)(int status, int error, int32_t detail, void* user);
using ResultCb = void (*)(Opaque* result, void* user);


extern "C" {
extern const unsigned char lm_discord_payload_start[];
extern const unsigned char lm_discord_payload_end[];
}

inline std::array<uint8_t, 32> sha256(const uint8_t* data, size_t size) {
    static constexpr uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                     0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    auto rotr = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    std::vector<uint8_t> msg(data, data + size);
    const uint64_t bits = static_cast<uint64_t>(size) * 8;
    msg.push_back(0x80);
    while (msg.size() % 64 != 56) msg.push_back(0);
    for (int i = 7; i >= 0; --i) msg.push_back(static_cast<uint8_t>(bits >> (i * 8)));
    for (size_t off = 0; off < msg.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (uint32_t(msg[off + i * 4]) << 24) | (uint32_t(msg[off + i * 4 + 1]) << 16) |
                   (uint32_t(msg[off + i * 4 + 2]) << 8) | uint32_t(msg[off + i * 4 + 3]);
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const uint32_t ch = (e & f) ^ (~e & g);
            const uint32_t t1 = hh + s1 + ch + k[i] + w[i];
            const uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t t2 = s0 + maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    std::array<uint8_t, 32> out{};
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 4; ++j) out[i * 4 + j] = static_cast<uint8_t>(h[i] >> (24 - j * 8));
    return out;
}

struct Payload {
    bool present = false;
    bool valid = false;
    const uint8_t* dex = nullptr;
    size_t dexSize = 0;
    const uint8_t* so = nullptr;
    size_t soSize = 0;
    std::array<uint8_t, 32> dexHash{};
    std::array<uint8_t, 32> soHash{};
};

// scripts/pack_discord_payload.py format; empty payload = public build.
inline Payload parsePayload() {
    Payload out;
    const auto* begin = lm_discord_payload_start;
    const size_t total = static_cast<size_t>(lm_discord_payload_end - begin);
    constexpr size_t kHeader = 8 + 8 + 8 + 32 + 32;
    if (total < kHeader || std::memcmp(begin, "LMDISC1\0", 8) != 0) return out;
    auto u64le = [&](size_t at) {
        uint64_t v = 0;
        for (int i = 7; i >= 0; --i) v = (v << 8) | begin[at + i];
        return v;
    };
    const uint64_t dexSize = u64le(8), soSize = u64le(16);
    if (dexSize == 0 && soSize == 0) { out.valid = true; return out; }
    out.present = true;
    if (dexSize == 0 || soSize == 0 || dexSize > total || soSize > total ||
        kHeader + dexSize + soSize != total) return out;
    out.dex = begin + kHeader;
    out.dexSize = static_cast<size_t>(dexSize);
    out.so = out.dex + out.dexSize;
    out.soSize = static_cast<size_t>(soSize);
    std::memcpy(out.dexHash.data(), begin + 24, 32);
    std::memcpy(out.soHash.data(), begin + 56, 32);
    out.valid = sha256(out.dex, out.dexSize) == out.dexHash &&
                sha256(out.so, out.soSize) == out.soHash;
    return out;
}

inline bool writePrivate(const std::filesystem::path& path, const uint8_t* data,
                         size_t size, const std::array<uint8_t, 32>& hash,
                         std::filesystem::perms perms) {
    std::error_code ec;
    if (std::filesystem::is_regular_file(path, ec) &&
        std::filesystem::file_size(path, ec) == size && !ec) {
        std::ifstream in(path, std::ios::binary);
        std::vector<uint8_t> existing(size);
        if (in && in.read(reinterpret_cast<char*>(existing.data()),
                          static_cast<std::streamsize>(size)) &&
            sha256(existing.data(), size) == hash) {
            std::filesystem::permissions(path, perms,
                                         std::filesystem::perm_options::replace, ec);
            return !ec;
        }
    }
    std::filesystem::create_directories(path.parent_path(), ec);
    if (ec) return false;
    auto tmp = path;
    tmp += ".tmp";
    std::filesystem::permissions(tmp, std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::add, ec);
    ec.clear();
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out.write(reinterpret_cast<const char*>(data),
                  static_cast<std::streamsize>(size));
        out.flush();
        if (!out) return false;
    }
    std::filesystem::permissions(tmp, perms,
                                 std::filesystem::perm_options::replace, ec);
    if (ec) return false;
    std::filesystem::rename(tmp, path, ec);
    if (ec) {
        std::filesystem::permissions(path, std::filesystem::perms::owner_write,
                                     std::filesystem::perm_options::add, ec);
        ec.clear();
        std::filesystem::remove(path, ec);
        ec.clear();
        std::filesystem::rename(tmp, path, ec);
        if (ec) return false;
    }
    return true;
}

struct Api {
    void (*runCallbacks)() = nullptr;
    void (*clientInit)(Opaque*) = nullptr;
    void (*clientDrop)(Opaque*) = nullptr;
    void (*setApplicationId)(Opaque*, uint64_t) = nullptr;
    void (*setStatusCb)(Opaque*, StatusCb, FreeFn, void*) = nullptr;
    void (*updatePresence)(Opaque*, Opaque*, ResultCb, FreeFn, void*) = nullptr;
    void (*clearPresence)(Opaque*) = nullptr;
    void (*activityInit)(Opaque*) = nullptr;
    void (*activityDrop)(Opaque*) = nullptr;
    void (*activitySetName)(Opaque*, DString) = nullptr;
    void (*activitySetType)(Opaque*, int) = nullptr;
    void (*activitySetState)(Opaque*, DString*) = nullptr;
    void (*activitySetDetails)(Opaque*, DString*) = nullptr;
    void (*activitySetAssets)(Opaque*, Opaque*) = nullptr;
    void (*activitySetTimestamps)(Opaque*, Opaque*) = nullptr;
    void (*activitySetPlatforms)(Opaque*, int) = nullptr;
    void (*activitySetStatusDisplay)(Opaque*, int) = nullptr;  // optional
    void (*assetsInit)(Opaque*) = nullptr;
    void (*assetsDrop)(Opaque*) = nullptr;
    void (*assetsSetLargeImage)(Opaque*, DString*) = nullptr;
    void (*assetsSetLargeText)(Opaque*, DString*) = nullptr;
    void (*timestampsInit)(Opaque*) = nullptr;
    void (*timestampsDrop)(Opaque*) = nullptr;
    void (*timestampsSetStart)(Opaque*, uint64_t) = nullptr;
    void (*timestampsSetEnd)(Opaque*, uint64_t) = nullptr;
    bool (*resultSuccessful)(Opaque*) = nullptr;
    int32_t (*resultErrorCode)(Opaque*) = nullptr;
    bool complete() const {
        return runCallbacks && clientInit && clientDrop && setApplicationId &&
               setStatusCb && updatePresence && clearPresence && activityInit &&
               activityDrop && activitySetName && activitySetType &&
               activitySetState && activitySetDetails && activitySetAssets &&
               activitySetTimestamps && activitySetPlatforms && assetsInit &&
               assetsDrop && assetsSetLargeImage && assetsSetLargeText &&
               timestampsInit && timestampsDrop && timestampsSetStart &&
               timestampsSetEnd && resultSuccessful && resultErrorCode;
    }
};

inline DString dstr(const std::string& s) {
    return {reinterpret_cast<uint8_t*>(const_cast<char*>(s.data())), s.size()};
}
}  // namespace detail

class Bridge {
public:
    Status status() const { return status_.load(); }
    std::string detail() const {
        std::lock_guard lock(mu_);
        return detail_;
    }

    // Called from the music worker thread.  Beta7: this NEVER loads
    // anything and never blocks.  It only records the latest input in
    // a mailbox; a dedicated Discord thread does every risky stage
    // (extract, dex load, System.load/JNI_OnLoad, SDK init, pump,
    // update, clear), so a hang or crash there cannot stall the
    // music worker, render thread or main thread, and launch is
    // never gated on Discord.
    void tick(JNIEnv* env, const Input& in) {
        if (!env) return;
        activeInstance_ = this;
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
                // clears a crash-disable.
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
            lastNowMs_ = in.nowMs;
        }
        ensureThread();
        mailCv_.notify_all();
    }

    // Never joins a possibly-hung Discord thread: signal and detach.
    // The Bridge lives in the mod singleton for the process lifetime,
    // so a detached thread cannot outlive its object in practice; if
    // it is hung inside the SDK, the process is exiting anyway and
    // the crash marker protects the next launch.
    void shutdown(JNIEnv* env) {
        (void)env;
        activeInstance_ = this;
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
    static Bridge* activeInstance_;
    Planner planner_;
    std::atomic<Status> status_{Status::Off};
    mutable std::mutex mu_;
    std::string detail_ = "Off";
    jclass bridgeClass_ = nullptr;  // global ref, kept for process life
    jobject loaderRef_ = nullptr;   // global ref: dex loader stays alive
    bool loadOk_ = false;
    bool nativeLoaded_ = false;
    int64_t loadRetryAfterMs_ = 0;
    std::optional<detail::Payload> payloadCache_;
    std::string startErrorCategory_ = "dlopen error";
    bool started_ = false;
    void* handle_ = nullptr;
    detail::Api api_;
    detail::Opaque client_;
    bool clientReady_ = false;
    int64_t lastNowMs_ = 0;
    int64_t startRetryAfterMs_ = 0;
    std::filesystem::path privateDir_;
    // Beta7 launch safety: mailbox + dedicated thread + crash marker.
    JavaVM* vm_ = nullptr;
    std::thread thread_;
    std::mutex mailMu_;
    std::condition_variable mailCv_;
    Input latest_;
    bool hasLatest_ = false;
    bool stopping_ = false;
    bool seenTick_ = false;
    bool prevEnabled_ = false;
    bool manualArm_ = false;       // explicit in-session toggle seen
    int64_t firstTickMs_ = 0;
    bool markerChecked_ = false;
    bool crashDisabled_ = false;
    std::string crashStage_;
    std::mutex plannerMu_;         // planner vs SDK result callback

    void setDetail(const char* text) {
        std::lock_guard lock(mu_);
        detail_ = text;
    }

    void ensureThread() {
        if (thread_.joinable() || !vm_) return;
        try {
            thread_ = std::thread([this] { threadMain(); });
        } catch (...) {
            status_ = Status::Error;
            setDetail("Discord bridge failed to load (thread: unavailable)");
        }
    }

    // --- Crash marker (plain files in the mod config directory) ---
    // Written before each risky native stage, cleared after a
    // graceful success/failure.  If it survives to the next launch,
    // the previous process died or was killed inside that stage:
    // Discord then stays off until the user toggles it off/on.
    static std::filesystem::path markerPath(const std::string& dir,
                                            const char* name) {
        return dir.empty() ? std::filesystem::path{}
                           : std::filesystem::path(dir) / name;
    }
    static bool writeMarkerFile(const std::filesystem::path& path,
                                const std::string& stage) {
        if (path.empty()) return false;
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
        const std::string body = "stage=" + stage + "\nversion=1.9.10007\n";
        const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (fd < 0) return false;
        const ssize_t written = ::write(fd, body.data(), body.size());
        ::fsync(fd);
        ::close(fd);
        return written == static_cast<ssize_t>(body.size());
    }
    static std::string readMarkerStage(const std::filesystem::path& path) {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line))
            if (line.rfind("stage=", 0) == 0) return line.substr(6);
        return "unknown";
    }
    static void clearCrashFiles(const std::string& dir) {
        std::error_code ec;
        std::filesystem::remove(
            markerPath(dir, "discord-load-in-progress.txt"), ec);
        ec.clear();
        std::filesystem::remove(
            markerPath(dir, "discord-load-crashed.txt"), ec);
    }
    void markStage(const Input& in, const char* stage) {
        writeMarkerFile(markerPath(in.markerDir,
                                   "discord-load-in-progress.txt"), stage);
        status_ = Status::Connecting;
        setDetail((std::string("Discord loading (") + stage + ")").c_str());
        __android_log_print(ANDROID_LOG_INFO, "AurelisDiscord",
                            "load stage: %s", stage);
    }
    void clearMarker(const Input& in) {
        std::error_code ec;
        std::filesystem::remove(
            markerPath(in.markerDir, "discord-load-in-progress.txt"), ec);
    }
    // Once per launch, before any load attempt.
    void checkCrashMarker(const Input& in) {
        if (markerChecked_ || in.markerDir.empty()) return;
        markerChecked_ = true;
        const auto crashed =
            markerPath(in.markerDir, "discord-load-crashed.txt");
        const auto progress =
            markerPath(in.markerDir, "discord-load-in-progress.txt");
        std::error_code ec;
        if (std::filesystem::exists(crashed, ec)) {
            crashStage_ = readMarkerStage(crashed);
            crashDisabled_ = true;
        } else if (std::filesystem::exists(progress, ec)) {
            crashStage_ = readMarkerStage(progress);
            crashDisabled_ = true;
            // Convert to the persistent crashed marker so a later
            // launch does not auto-retry into the same crash.
            writeMarkerFile(crashed, crashStage_);
            std::filesystem::remove(progress, ec);
        }
        if (crashDisabled_) {
            status_ = Status::Error;
            setDetail(("Discord disabled after load crash (stage: " +
                       crashStage_ + ") - toggle off/on to retry").c_str());
            __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                                "previous load died at stage %s; disabled "
                                "until manual toggle", crashStage_.c_str());
        }
    }

    void threadMain() {
        JNIEnv* env = nullptr;
        if (!vm_ || vm_->AttachCurrentThread(&env, nullptr) != JNI_OK || !env)
            return;
        activeInstance_ = this;
        for (;;) {
            Input in;
            bool stopping = false;
            {
                std::unique_lock lock(mailMu_);
                // While started, wake periodically to pump SDK
                // callbacks; otherwise sleep until new input.
                mailCv_.wait_for(lock, std::chrono::milliseconds(250),
                                 [this] { return hasLatest_ || stopping_; });
                stopping = stopping_;
                if (!hasLatest_ && !stopping) {
                    in = latest_;
                    in.nowMs = std::chrono::duration_cast<
                        std::chrono::milliseconds>(
                        std::chrono::steady_clock::now()
                            .time_since_epoch()).count();
                } else {
                    in = latest_;
                    hasLatest_ = false;
                }
            }
            if (stopping) {
                if (started_) {
                    callClear(env);
                    callVoid(env, "nativeStop", "()V");
                    started_ = false;
                }
                break;
            }
            process(env, in);
        }
        vm_->DetachCurrentThread();
    }

    // All Discord work, on the dedicated thread only.  No lock is
    // held across System.load/dlopen/SDK calls: mailMu_ is released
    // before this runs, mu_ only guards the detail string copy, and
    // plannerMu_ only guards planner state transitions.
    void process(JNIEnv* env, const Input& in) {
        lastNowMs_ = in.nowMs;
        checkCrashMarker(in);
        if (!in.enabled) {
            // Toggling off/on is an explicit retry request: a failed
            // load must not stick for the process lifetime.
            loadRetryAfterMs_ = 0;
            startRetryAfterMs_ = 0;
            if (started_) {
                std::optional<Command> cmd;
                { std::lock_guard lock(plannerMu_); cmd = planner_.update(in); }
                if (cmd && cmd->clear) callClear(env);
                status_ = Status::Off;
                setDetail("Off");
            } else if (!crashDisabled_) {
                status_ = Status::Off;
            }
            return;
        }
        if (crashDisabled_) {
            status_ = Status::Error;
            setDetail(("Discord disabled after load crash (stage: " +
                       crashStage_ + ") - toggle off/on to retry").c_str());
            return;
        }
        // Launch deferral for a carried-over ON: never auto-load
        // during Minecraft launch (Beta6 black screen).  An explicit
        // in-session toggle (manualArm_) may start immediately,
        // still on this thread and still marker-protected.
        bool manual = false;
        int64_t firstTick = 0;
        { std::lock_guard lock(mailMu_); manual = manualArm_; firstTick = firstTickMs_; }
        if (!started_ && !loadOk_ && !manual &&
            (!in.launchStable || in.nowMs - firstTick < kLaunchDeferMs)) {
            status_ = Status::Connecting;
            setDetail("Discord waiting for stable launch");
            return;
        }
        if (!loadOk_) markStage(in, "dex-load");
        if (!ensureLoaded(env, in.nowMs)) { clearMarker(in); return; }
        if (!nativeLoaded_) {
            if (in.nowMs < startRetryAfterMs_) { clearMarker(in); return; }
            markStage(in, "native-load");
            // System.load (not bare dlopen) so the SDK's JNI_OnLoad
            // runs with the Discord dex classloader.
            const std::string soPath =
                (privateDir_ / "libdiscord_partner_sdk.so").string();
            jstring path = env->NewStringUTF(soPath.c_str());
            const int rc = callInt(env, "loadNative",
                                   "(Ljava/lang/String;)I", path);
            if (path) env->DeleteLocalRef(path);
            if (rc != 0) {
                status_ = Status::Error;
                setDetail(("Discord bridge failed to load (native-load: " +
                           lastJavaError(env) + ")").c_str());
                startRetryAfterMs_ = in.nowMs + kRetryMs;
                clearMarker(in);
                return;
            }
            nativeLoaded_ = true;
        }
        // Pump SDK callbacks (result/status) through the Java bridge so
        // JNI class resolution uses the Discord dex classloader.
        callVoid(env, "nativePump", "()V");
        if (!started_) {
            markStage(in, "init");
            const int init = callInt(env, "initialize", "()I");
            if (init == 0) {
                status_ = Status::Connecting;
                setDetail("Connecting to Discord");
                clearMarker(in);
                return;
            }
            if (init < 0) {
                status_ = Status::Unavailable;
                const std::string why = lastJavaError(env);
                setDetail(why.empty()
                              ? "Discord app unavailable or not logged in"
                              : ("Discord app unavailable or not logged in (init: " +
                                 why + ")").c_str());
                clearMarker(in);
                return;
            }
            if (in.nowMs < startRetryAfterMs_) {
                status_ = Status::Unavailable;
                clearMarker(in);
                return;
            }
            markStage(in, "native-start");
            jstring dir = env->NewStringUTF(privateDir_.string().c_str());
            const int rc = callInt(env, "nativeStart",
                                   "(JLjava/lang/String;)I",
                                   static_cast<jlong>(kApplicationId), dir);
            if (dir) env->DeleteLocalRef(dir);
            if (rc != 0) {
                status_ = Status::Error;
                setDetail(rc == -2
                              ? ("Discord bridge failed to load (native-dlopen: " +
                                 startErrorCategory_ + ")").c_str()
                              : "Discord bridge failed to load (native-symbols)");
                startRetryAfterMs_ = in.nowMs + kRetryMs;
                clearMarker(in);
                return;
            }
            started_ = true;
            clearMarker(in);  // load+start survived: launch is safe
            status_ = Status::Connecting;
            setDetail("Connecting to Discord");
        }
        std::optional<Command> cmd;
        bool plannerActive = false;
        {
            std::lock_guard lock(plannerMu_);
            cmd = planner_.update(in);
            plannerActive = planner_.active();
        }
        if (!cmd) {
            if (plannerActive && status_.load() == Status::Connecting)
                status_ = Status::Active;
            return;
        }
        if (cmd->clear) {
            callClear(env);
            if (status_.load() == Status::Active)
                setDetail("Connected; nothing playing");
            return;
        }
        sendActivity(env, cmd->activity);
    }

    static std::string javaToStd(JNIEnv* env, jstring value) {
        if (!value) return {};
        const char* chars = env->GetStringUTFChars(value, nullptr);
        if (!chars) { env->ExceptionClear(); return {}; }
        std::string out(chars);
        env->ReleaseStringUTFChars(value, chars);
        return out;
    }

    // Status details are screenshot-visible: keep the step and the
    // exception type, never a filesystem path or token.
    static std::string sanitizeDetail(std::string value) {
        std::string out;
        size_t i = 0;
        while (i < value.size() && out.size() < 90) {
            size_t j = value.find(' ', i);
            if (j == std::string::npos) j = value.size();
            const std::string word = value.substr(i, j - i);
            out += (word.find('/') != std::string::npos) ? "<path>" : word;
            if (j < value.size()) out += ' ';
            i = j + 1;
        }
        for (char& c : out) if (static_cast<unsigned char>(c) < 0x20) c = ' ';
        return out;
    }

    // Like the old clearExc, but the exception class + message are
    // logged (tag AurelisDiscord) and the simple class name is handed
    // back for the status line instead of being thrown away.
    static bool captureExc(JNIEnv* env, const char* step,
                           std::string* simpleName = nullptr) {
        if (!env->ExceptionCheck()) return false;
        jthrowable thrown = env->ExceptionOccurred();
        env->ExceptionClear();
        std::string name = "exception", message, cause;
        if (thrown) {
            if (env->PushLocalFrame(16) >= 0) {
                auto cls = env->GetObjectClass(thrown);
                auto classCls = env->FindClass("java/lang/Class");
                auto throwableCls = env->FindClass("java/lang/Throwable");
                if (cls && classCls) {
                    auto getName = env->GetMethodID(
                        classCls, "getName", "()Ljava/lang/String;");
                    if (getName)
                        name = javaToStd(env, static_cast<jstring>(
                            env->CallObjectMethod(cls, getName)));
                }
                if (throwableCls) {
                    auto getMessage = env->GetMethodID(
                        throwableCls, "getMessage", "()Ljava/lang/String;");
                    auto getCause = env->GetMethodID(
                        throwableCls, "getCause", "()Ljava/lang/Throwable;");
                    if (getMessage)
                        message = javaToStd(env, static_cast<jstring>(
                            env->CallObjectMethod(thrown, getMessage)));
                    if (getCause) {
                        auto causeObj = env->CallObjectMethod(thrown, getCause);
                        if (causeObj) {
                            auto causeCls = env->GetObjectClass(causeObj);
                            auto getName = classCls ? env->GetMethodID(
                                classCls, "getName", "()Ljava/lang/String;")
                                                    : nullptr;
                            if (causeCls && getName)
                                cause = javaToStd(env, static_cast<jstring>(
                                    env->CallObjectMethod(causeCls, getName)));
                        }
                    }
                }
                env->ExceptionClear();
                env->PopLocalFrame(nullptr);
            }
            env->DeleteLocalRef(thrown);
        }
        __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                            "%s failed: %s: %s%s%s", step, name.c_str(),
                            message.c_str(), cause.empty() ? "" : " caused by ",
                            cause.c_str());
        if (simpleName) {
            const size_t dot = name.rfind('.');
            *simpleName = dot == std::string::npos ? name : name.substr(dot + 1);
        }
        return true;
    }

    static bool clearExc(JNIEnv* env, const char* step) {
        return captureExc(env, step);
    }

    std::string lastJavaError(JNIEnv* env) {
        if (!bridgeClass_) return "unknown";
        auto fn = env->GetStaticMethodID(bridgeClass_, "lastError",
                                         "()Ljava/lang/String;");
        if (!fn || captureExc(env, "lastError method")) return "unknown";
        auto value = static_cast<jstring>(
            env->CallStaticObjectMethod(bridgeClass_, fn));
        if (captureExc(env, "lastError") || !value) return "unknown";
        std::string out = sanitizeDetail(javaToStd(env, value));
        env->DeleteLocalRef(value);
        return out.empty() ? "unknown" : out;
    }

    void failLoad(const char* step, const std::string& why) {
        status_ = Status::Error;
        setDetail(("Discord bridge failed to load (" + std::string(step) +
                   (why.empty() ? "" : ": " + sanitizeDetail(why)) + ")")
                      .c_str());
        loadRetryAfterMs_ = lastNowMs_ + kRetryMs;
    }

    // Same validated app-private cache as EmbeddedEngine::privateCache:
    // java.io.tmpdir under /data/..., owned by this uid, not
    // world-writable.  The mod config directory is shared storage and
    // must never hold loadable code.
    static std::filesystem::path privateCacheDir(JNIEnv* env) {
        auto sys = env->FindClass("java/lang/System");
        if (!sys || captureExc(env, "private-storage System")) return {};
        auto get = env->GetStaticMethodID(
            sys, "getProperty", "(Ljava/lang/String;)Ljava/lang/String;");
        if (!get || captureExc(env, "private-storage getProperty")) return {};
        auto key = env->NewStringUTF("java.io.tmpdir");
        auto dir = static_cast<jstring>(
            env->CallStaticObjectMethod(sys, get, key));
        if (key) env->DeleteLocalRef(key);
        env->DeleteLocalRef(sys);
        if (!dir || captureExc(env, "private-storage tmpdir")) return {};
        const std::string out = javaToStd(env, dir);
        env->DeleteLocalRef(dir);
        if (out.rfind("/data/user/", 0) != 0 &&
            out.rfind("/data/data/", 0) != 0 &&
            out.rfind("/data/user_de/", 0) != 0) return {};
        struct stat st {};
        if (stat(out.c_str(), &st) != 0 || !S_ISDIR(st.st_mode) ||
            st.st_uid != getuid() || (st.st_mode & 0002)) return {};
        return out;
    }

    bool ensureLoaded(JNIEnv* env, int64_t nowMs) {
        if (loadOk_) return true;
        if (nowMs < loadRetryAfterMs_) return false;  // detail already set
        if (!payloadCache_) payloadCache_ = detail::parsePayload();
        const auto& payload = *payloadCache_;
        if (!payload.present) {
            status_ = Status::Unavailable;
            setDetail("Discord component not in this package (public build)");
            loadRetryAfterMs_ = nowMs + kRetryMs;
            return false;
        }
        if (!payload.valid) {
            status_ = Status::Error;
            setDetail("Discord component integrity check failed");
            loadRetryAfterMs_ = nowMs + kRetryMs;
            return false;
        }
        // Only the SDK library touches disk, and only inside validated
        // app-private cache: Android refuses dlopen/System.load of
        // code on shared storage (W^X/SELinux), which is exactly where
        // Beta5 put it (mod config dir).  The dex never touches disk.
        const auto cache = privateCacheDir(env);
        if (cache.empty()) {
            __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                                "no validated app-private cache available");
            failLoad("private-storage", "unavailable");
            return false;
        }
        static constexpr char kHex[] = "0123456789abcdef";
        std::string tag;
        for (int i = 0; i < 6; ++i) {
            tag += kHex[payload.soHash[i] >> 4];
            tag += kHex[payload.soHash[i] & 15];
        }
        privateDir_ = cache / ("aurelis-discord-" + tag);
        std::error_code ec;
        std::filesystem::create_directories(privateDir_, ec);
        std::filesystem::permissions(privateDir_,
                                     std::filesystem::perms::owner_all,
                                     std::filesystem::perm_options::replace, ec);
        struct stat dirStat {};
        if (ec || stat(privateDir_.c_str(), &dirStat) != 0 ||
            !S_ISDIR(dirStat.st_mode) || dirStat.st_uid != getuid() ||
            (dirStat.st_mode & 0077) != 0) {
            failLoad("private-storage", "directory rejected");
            return false;
        }
        const auto so = privateDir_ / "libdiscord_partner_sdk.so";
        if (!detail::writePrivate(so, payload.so, payload.soSize,
                                  payload.soHash,
                                  std::filesystem::perms::owner_read |
                                      std::filesystem::perms::owner_exec)) {
            failLoad("native-extract", "write failed");
            return false;
        }
        struct stat soStat {};
        if (stat(so.c_str(), &soStat) != 0 || !S_ISREG(soStat.st_mode) ||
            soStat.st_uid != getuid() || (soStat.st_mode & 0222) != 0 ||
            !(soStat.st_mode & 0100)) {
            failLoad("native-extract", "mode rejected");
            return false;
        }
        if (env->PushLocalFrame(32) < 0) { captureExc(env, "frame"); return false; }
        bool ok = false;
        const char* step = "classloader";
        std::string why;
        do {
            auto cl = env->FindClass("java/lang/ClassLoader");
            if (!cl || captureExc(env, step, &why)) break;
            auto getParent = env->GetStaticMethodID(
                cl, "getSystemClassLoader", "()Ljava/lang/ClassLoader;");
            auto load = env->GetMethodID(
                cl, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
            if (!getParent || !load || captureExc(env, step, &why)) break;
            step = "parent-loader";
            auto parent = env->CallStaticObjectMethod(cl, getParent);
            if (!parent || captureExc(env, step, &why)) break;
            // Dex from memory over the resident payload (Modern UI
            // pattern); librarySearchPath points at the private dir
            // so the SDK init class can loadLibrary the extracted .so.
            step = "dex-loader";
            jobject loader = nullptr;
            auto memCls = env->FindClass("dalvik/system/InMemoryDexClassLoader");
            auto memCtor = memCls ? env->GetMethodID(
                memCls, "<init>",
                "([Ljava/nio/ByteBuffer;Ljava/lang/String;Ljava/lang/ClassLoader;)V")
                                  : nullptr;
            if (memCtor) {
                captureExc(env, "dex-loader class");
                auto buffer = env->NewDirectByteBuffer(
                    const_cast<uint8_t*>(payload.dex),
                    static_cast<jlong>(payload.dexSize));
                auto bufferCls = env->FindClass("java/nio/ByteBuffer");
                auto buffers = (buffer && bufferCls)
                    ? env->NewObjectArray(1, bufferCls, buffer) : nullptr;
                auto libPath = env->NewStringUTF(privateDir_.string().c_str());
                if (buffers && libPath)
                    loader = env->NewObject(memCls, memCtor, buffers,
                                            libPath, parent);
                if (!loader) { captureExc(env, step, &why); break; }
            } else {
                // Pre-API-27 fallback: read-only dex file, still only
                // inside the validated private dir (EmbeddedEngine
                // pattern), never shared storage.
                captureExc(env, "dex-loader unavailable, using file fallback");
                step = "dex-loader-fallback";
                const auto dex = privateDir_ / "discord.dex";
                if (!detail::writePrivate(dex, payload.dex, payload.dexSize,
                                          payload.dexHash,
                                          std::filesystem::perms::owner_read)) {
                    why = "dex extract failed";
                    break;
                }
                auto dexCls = env->FindClass("dalvik/system/DexClassLoader");
                auto ctor = dexCls ? env->GetMethodID(
                    dexCls, "<init>",
                    "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/ClassLoader;)V")
                                   : nullptr;
                if (!ctor) { captureExc(env, step, &why); break; }
                auto dexPath = env->NewStringUTF(dex.string().c_str());
                auto optPath = env->NewStringUTF(privateDir_.string().c_str());
                auto libPath = env->NewStringUTF(privateDir_.string().c_str());
                loader = env->NewObject(dexCls, ctor, dexPath, optPath,
                                        libPath, parent);
                if (!loader) { captureExc(env, step, &why); break; }
            }
            step = "bridge-class";
            auto name = env->NewStringUTF(
                "com.reaaurelis.levimusic.discord.DiscordBridge");
            auto cls = static_cast<jclass>(env->CallObjectMethod(loader, load, name));
            if (!cls || captureExc(env, step, &why)) break;
            step = "bridge-natives";
            JNINativeMethod methods[] = {
                {const_cast<char*>("nativeStart"),
                 const_cast<char*>("(JLjava/lang/String;)I"),
                 reinterpret_cast<void*>(&Bridge::jniStart)},
                {const_cast<char*>("nativeUpdate"),
                 const_cast<char*>("(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;JJ)I"),
                 reinterpret_cast<void*>(&Bridge::jniUpdate)},
                {const_cast<char*>("nativeClear"), const_cast<char*>("()V"),
                 reinterpret_cast<void*>(&Bridge::jniClear)},
                {const_cast<char*>("nativePump"), const_cast<char*>("()V"),
                 reinterpret_cast<void*>(&Bridge::jniPump)},
                {const_cast<char*>("nativeStop"), const_cast<char*>("()V"),
                 reinterpret_cast<void*>(&Bridge::jniStop)},
            };
            if (env->RegisterNatives(cls, methods, 5) != JNI_OK ||
                captureExc(env, step, &why)) break;
            step = "bridge-ref";
            bridgeClass_ = static_cast<jclass>(env->NewGlobalRef(cls));
            loaderRef_ = env->NewGlobalRef(loader);
            ok = bridgeClass_ != nullptr && loaderRef_ != nullptr;
            if (!ok) {
                captureExc(env, step, &why);
                env->UnregisterNatives(cls);
                if (bridgeClass_) env->DeleteGlobalRef(bridgeClass_);
                if (loaderRef_) env->DeleteGlobalRef(loaderRef_);
                bridgeClass_ = nullptr;
                loaderRef_ = nullptr;
            }
        } while (false);
        captureExc(env, "discord setup");
        env->PopLocalFrame(nullptr);
        loadOk_ = ok;
        if (!ok) failLoad(step, why);
        return ok;
    }

    int callInt(JNIEnv* env, const char* name, const char* sig, ...) {
        if (!bridgeClass_) return -1;
        auto fn = env->GetStaticMethodID(bridgeClass_, name, sig);
        if (!fn || clearExc(env, name)) return -1;
        va_list args;
        va_start(args, sig);
        const int rc = env->CallStaticIntMethodV(bridgeClass_, fn, args);
        va_end(args);
        if (clearExc(env, name)) return -1;
        return rc;
    }
    void callVoid(JNIEnv* env, const char* name, const char* sig) {
        if (!bridgeClass_) return;
        auto fn = env->GetStaticMethodID(bridgeClass_, name, sig);
        if (!fn || clearExc(env, name)) return;
        env->CallStaticVoidMethod(bridgeClass_, fn);
        clearExc(env, name);
    }
    void callClear(JNIEnv* env) { callVoid(env, "nativeClear", "()V"); }

    // Standard UTF-8 -> Java String. NewStringUTF expects modified
    // UTF-8 and would corrupt supplementary characters in titles.
    static jstring javaString(JNIEnv* env, const std::string& value) {
        auto cls = env->FindClass("java/lang/String");
        if (!cls || clearExc(env, "String")) return nullptr;
        auto ctor = env->GetMethodID(cls, "<init>", "([BLjava/lang/String;)V");
        if (!ctor || clearExc(env, "String ctor")) return nullptr;
        auto bytes = env->NewByteArray(static_cast<jsize>(value.size()));
        if (!bytes || clearExc(env, "String bytes")) return nullptr;
        if (!value.empty())
            env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(value.size()),
                                    reinterpret_cast<const jbyte*>(value.data()));
        auto charset = env->NewStringUTF("UTF-8");
        auto out = static_cast<jstring>(env->NewObject(cls, ctor, bytes, charset));
        env->DeleteLocalRef(bytes);
        if (charset) env->DeleteLocalRef(charset);
        env->DeleteLocalRef(cls);
        if (clearExc(env, "String decode")) return nullptr;
        return out;
    }

    void sendActivity(JNIEnv* env, const Activity& a) {
        auto details = javaString(env, a.details);
        auto state = javaString(env, a.state);
        auto cover = javaString(env, a.largeImage);
        auto largeText = javaString(env, a.largeText);
        const int rc = callInt(
            env, "nativeUpdate",
            "(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;JJ)I",
            static_cast<jint>(a.type), details, state, cover, largeText,
            static_cast<jlong>(a.startSec), static_cast<jlong>(a.endSec));
        for (jstring s : {details, state, cover, largeText})
            if (s) env->DeleteLocalRef(s);
        if (rc != 0) {
            status_ = Status::Error;
            setDetail("Discord update failed");
            std::lock_guard lock(plannerMu_);
            planner_.rejected(lastNowMs_);
        } else if (status_.load() != Status::Active) {
            status_ = Status::Connecting;
            setDetail("Connecting to Discord");
        }
    }

    // --- JNI entry points (called through DiscordBridge so the SDK's
    // own JNI lookups resolve against the Discord dex classloader) ---
    static jint JNICALL jniStart(JNIEnv* env, jclass, jlong appId,
                                 jstring modDir) {
        auto* self = activeInstance_;
        if (!self) return -1;
        if (self->clientReady_) return 0;
        const char* dir = modDir ? env->GetStringUTFChars(modDir, nullptr) : nullptr;
        const std::string path = std::string(dir ? dir : "") +
                                 "/libdiscord_partner_sdk.so";
        if (dir) env->ReleaseStringUTFChars(modDir, dir);
        if (!self->handle_)
            self->handle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!self->handle_) {
            const char* error = dlerror();
            const std::string text = error ? error : "";
            __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                                "dlopen failed: %s", text.c_str());
            self->startErrorCategory_ =
                text.find("Permission denied") != std::string::npos
                    ? "permission denied"
                : text.find("not found") != std::string::npos ||
                          text.find("No such file") != std::string::npos
                    ? "library not found"
                : text.find("cannot locate symbol") != std::string::npos
                    ? "missing symbol"
                : text.find("wrong ELF") != std::string::npos
                    ? "wrong architecture"
                    : "dlopen error";
            return -2;
        }
        auto sym = [&](const char* n) { return dlsym(self->handle_, n); };
        auto& api = self->api_;
        api.runCallbacks = reinterpret_cast<decltype(api.runCallbacks)>(sym("Discord_RunCallbacks"));
        api.clientInit = reinterpret_cast<decltype(api.clientInit)>(sym("Discord_Client_Init"));
        api.clientDrop = reinterpret_cast<decltype(api.clientDrop)>(sym("Discord_Client_Drop"));
        api.setApplicationId = reinterpret_cast<decltype(api.setApplicationId)>(sym("Discord_Client_SetApplicationId"));
        api.setStatusCb = reinterpret_cast<decltype(api.setStatusCb)>(sym("Discord_Client_SetStatusChangedCallback"));
        api.updatePresence = reinterpret_cast<decltype(api.updatePresence)>(sym("Discord_Client_UpdateRichPresence"));
        api.clearPresence = reinterpret_cast<decltype(api.clearPresence)>(sym("Discord_Client_ClearRichPresence"));
        api.activityInit = reinterpret_cast<decltype(api.activityInit)>(sym("Discord_Activity_Init"));
        api.activityDrop = reinterpret_cast<decltype(api.activityDrop)>(sym("Discord_Activity_Drop"));
        api.activitySetName = reinterpret_cast<decltype(api.activitySetName)>(sym("Discord_Activity_SetName"));
        api.activitySetType = reinterpret_cast<decltype(api.activitySetType)>(sym("Discord_Activity_SetType"));
        api.activitySetState = reinterpret_cast<decltype(api.activitySetState)>(sym("Discord_Activity_SetState"));
        api.activitySetDetails = reinterpret_cast<decltype(api.activitySetDetails)>(sym("Discord_Activity_SetDetails"));
        api.activitySetAssets = reinterpret_cast<decltype(api.activitySetAssets)>(sym("Discord_Activity_SetAssets"));
        api.activitySetTimestamps = reinterpret_cast<decltype(api.activitySetTimestamps)>(sym("Discord_Activity_SetTimestamps"));
        api.activitySetPlatforms = reinterpret_cast<decltype(api.activitySetPlatforms)>(sym("Discord_Activity_SetSupportedPlatforms"));
        api.activitySetStatusDisplay = reinterpret_cast<decltype(api.activitySetStatusDisplay)>(sym("Discord_Activity_SetStatusDisplayType"));
        api.assetsInit = reinterpret_cast<decltype(api.assetsInit)>(sym("Discord_ActivityAssets_Init"));
        api.assetsDrop = reinterpret_cast<decltype(api.assetsDrop)>(sym("Discord_ActivityAssets_Drop"));
        api.assetsSetLargeImage = reinterpret_cast<decltype(api.assetsSetLargeImage)>(sym("Discord_ActivityAssets_SetLargeImage"));
        api.assetsSetLargeText = reinterpret_cast<decltype(api.assetsSetLargeText)>(sym("Discord_ActivityAssets_SetLargeText"));
        api.timestampsInit = reinterpret_cast<decltype(api.timestampsInit)>(sym("Discord_ActivityTimestamps_Init"));
        api.timestampsDrop = reinterpret_cast<decltype(api.timestampsDrop)>(sym("Discord_ActivityTimestamps_Drop"));
        api.timestampsSetStart = reinterpret_cast<decltype(api.timestampsSetStart)>(sym("Discord_ActivityTimestamps_SetStart"));
        api.timestampsSetEnd = reinterpret_cast<decltype(api.timestampsSetEnd)>(sym("Discord_ActivityTimestamps_SetEnd"));
        api.resultSuccessful = reinterpret_cast<decltype(api.resultSuccessful)>(sym("Discord_ClientResult_Successful"));
        api.resultErrorCode = reinterpret_cast<decltype(api.resultErrorCode)>(sym("Discord_ClientResult_ErrorCode"));
        if (!api.complete()) return -3;
        api.clientInit(&self->client_);
        api.setApplicationId(&self->client_, static_cast<uint64_t>(appId));
        api.setStatusCb(&self->client_, &Bridge::onStatus, nullptr, self);
        self->clientReady_ = true;
        return 0;
    }

    static std::string fromJava(JNIEnv* env, jstring s) {
        if (!s) return {};
        // getBytes("UTF-8") gives standard UTF-8; GetStringUTFChars
        // would give modified UTF-8 for supplementary characters.
        auto cls = env->GetObjectClass(s);
        if (!cls || clearExc(env, "String class")) return {};
        auto getBytes = env->GetMethodID(cls, "getBytes", "(Ljava/lang/String;)[B");
        env->DeleteLocalRef(cls);
        if (!getBytes || clearExc(env, "getBytes")) return {};
        auto charset = env->NewStringUTF("UTF-8");
        auto bytes = static_cast<jbyteArray>(
            env->CallObjectMethod(s, getBytes, charset));
        if (charset) env->DeleteLocalRef(charset);
        if (!bytes || clearExc(env, "getBytes call")) return {};
        const jsize n = env->GetArrayLength(bytes);
        std::string out(static_cast<size_t>(std::max<jsize>(0, n)), '\0');
        if (n > 0)
            env->GetByteArrayRegion(bytes, 0, n,
                                    reinterpret_cast<jbyte*>(out.data()));
        env->DeleteLocalRef(bytes);
        clearExc(env, "getBytes region");
        return out;
    }

    static jint JNICALL jniUpdate(JNIEnv* env, jclass, jint type,
                                  jstring details, jstring state,
                                  jstring cover, jstring largeText,
                                  jlong startSec, jlong endSec) {
        auto* self = activeInstance_;
        if (!self || !self->clientReady_) return -1;
        auto& api = self->api_;
        Activity a;
        a.type = type;
        a.details = fromJava(env, details);
        a.state = fromJava(env, state);
        a.largeImage = fromJava(env, cover);
        a.largeText = fromJava(env, largeText);
        a.startSec = static_cast<uint64_t>(std::max<jlong>(0, startSec));
        a.endSec = static_cast<uint64_t>(std::max<jlong>(0, endSec));

        detail::Opaque activity, assets, stamps;
        api.activityInit(&activity);
        auto name = detail::dstr(a.name);
        api.activitySetName(&activity, name);
        api.activitySetType(&activity, a.type);
        api.activitySetPlatforms(&activity, 16);  // Android
        if (api.activitySetStatusDisplay)
            api.activitySetStatusDisplay(&activity, 2);  // show Details (title)
        auto d = detail::dstr(a.details);
        api.activitySetDetails(&activity, &d);
        auto s = detail::dstr(a.state);
        api.activitySetState(&activity, &s);
        if (!a.largeImage.empty()) {
            api.assetsInit(&assets);
            auto img = detail::dstr(a.largeImage);
            api.assetsSetLargeImage(&assets, &img);
            if (!a.largeText.empty()) {
                auto txt = detail::dstr(a.largeText);
                api.assetsSetLargeText(&assets, &txt);
            }
            api.activitySetAssets(&activity, &assets);
        }
        if (a.startSec || a.endSec) {
            api.timestampsInit(&stamps);
            if (a.startSec) api.timestampsSetStart(&stamps, a.startSec);
            if (a.endSec) api.timestampsSetEnd(&stamps, a.endSec);
            api.activitySetTimestamps(&activity, &stamps);
        }
        api.updatePresence(&self->client_, &activity, &Bridge::onResult,
                           nullptr, self);
        api.activityDrop(&activity);
        if (assets.p) api.assetsDrop(&assets);
        if (stamps.p) api.timestampsDrop(&stamps);
        return 0;
    }

    static void JNICALL jniClear(JNIEnv*, jclass) {
        auto* self = activeInstance_;
        if (self && self->clientReady_) self->api_.clearPresence(&self->client_);
    }
    static void JNICALL jniPump(JNIEnv*, jclass) {
        auto* self = activeInstance_;
        if (self && self->api_.runCallbacks) self->api_.runCallbacks();
    }
    static void JNICALL jniStop(JNIEnv*, jclass) {
        auto* self = activeInstance_;
        if (!self || !self->clientReady_) return;
        self->api_.clearPresence(&self->client_);
        self->api_.clientDrop(&self->client_);
        self->client_ = {};
        self->clientReady_ = false;
        // The SDK library stays mapped for the process lifetime: Java
        // classes from discord.dex may still reference it.
    }

    static void onStatus(int status, int error, int32_t, void* user) {
        auto* self = static_cast<Bridge*>(user);
        if (!self) return;
        __android_log_print(ANDROID_LOG_INFO, "AurelisDiscord",
                            "client status=%d error=%d", status, error);
    }
    static void onResult(detail::Opaque* result, void* user) {
        auto* self = static_cast<Bridge*>(user);
        if (!self || !result) return;
        const bool ok = self->api_.resultSuccessful &&
                        self->api_.resultSuccessful(result);
        if (ok) {
            int type;
            {
                std::lock_guard lock(self->plannerMu_);
                self->planner_.accepted();
                type = self->planner_.type();
            }
            self->status_ = Status::Active;
            self->setDetail(type == 2
                                ? "Active (Listening)"
                                : "Active (Playing fallback)");
        } else {
            const int32_t code = self->api_.resultErrorCode
                                     ? self->api_.resultErrorCode(result) : 0;
            __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                                "presence update rejected, code=%d", code);
            self->status_ = Status::Unavailable;
            self->setDetail("Discord unavailable, not logged in, or activity sharing off");
            std::lock_guard lock(self->plannerMu_);
            self->planner_.rejected(self->lastNowMs_);
        }
    }
};

inline Bridge* Bridge::activeInstance_ = nullptr;
#endif  // __ANDROID__

}  // namespace lm_discord
