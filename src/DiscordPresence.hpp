#pragma once

// Discord Rich Presence (1.9.10 Beta5).
//
// Public source contains only Aurelis' own bridge/policy code.  The
// proprietary Discord Social SDK is never committed: a public/CI build
// has no discord.dex / libdiscord_partner_sdk.so beside the mod, so the
// bridge reports "unavailable" and music is untouched.  A local beta
// package may inject those two files; loading is lazy (only after the
// user turns the setting on) and every failure is contained here.
//
// Privacy contract: only song title, artist, optional cover URL and
// optional start/end timestamps are sent.  Profile name, playlist,
// world/server, lyrics and tokens are never read by this code.  There
// is no OAuth/account login, no user token and no PC bridge: the SDK's
// unauthenticated Android RPC talks to the installed Discord app.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <optional>
#include <string>

#if defined(__ANDROID__)
#include <android/log.h>
#include <dlfcn.h>
#include <cstdarg>
#include <filesystem>
#include <jni.h>
#endif

namespace lm_discord {

// Non-secret Discord Application ID supplied by Ana (2026-12-30).
inline constexpr uint64_t kApplicationId = 1587795284900188325ULL;
inline constexpr int64_t kPauseClearMs = 60000;
inline constexpr int64_t kMinUpdateMs = 1500;
inline constexpr int64_t kRetryMs = 30000;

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

    // Called from the music worker thread.  Never throws, never blocks
    // playback: all SDK work is best-effort and failures only change
    // the reported status.
    void tick(JNIEnv* env, const Input& in,
              const std::filesystem::path& modDir,
              const std::filesystem::path& configDir) {
        if (!env) return;
        activeInstance_ = this;
        lastNowMs_ = in.nowMs;
        if (!in.enabled) {
            if (started_) {
                if (auto cmd = planner_.update(in); cmd && cmd->clear)
                    callClear(env);
                status_ = Status::Off;
                setDetail("Off");
            } else {
                status_ = Status::Off;
            }
            return;
        }
        if (!ensureLoaded(env, modDir, configDir)) return;
        // Pump SDK callbacks (result/status) through the Java bridge so
        // JNI class resolution uses the Discord dex classloader.
        callVoid(env, "nativePump", "()V");
        if (!started_) {
            const int init = callInt(env, "initialize", "()I");
            if (init == 0) { status_ = Status::Connecting; setDetail("Connecting to Discord"); return; }
            if (init < 0) {
                status_ = Status::Unavailable;
                setDetail("Discord app unavailable or not logged in");
                return;
            }
            if (in.nowMs < startRetryAfterMs_) {
                status_ = Status::Unavailable;
                return;
            }
            jstring dir = env->NewStringUTF(modDir.string().c_str());
            const int rc = callInt(env, "nativeStart",
                                   "(JLjava/lang/String;)I",
                                   static_cast<jlong>(kApplicationId), dir);
            if (dir) env->DeleteLocalRef(dir);
            if (rc != 0) {
                status_ = Status::Unavailable;
                setDetail("Discord component unavailable in this package");
                startRetryAfterMs_ = in.nowMs + kRetryMs;
                return;
            }
            started_ = true;
            status_ = Status::Connecting;
            setDetail("Connecting to Discord");
        }
        auto cmd = planner_.update(in);
        if (!cmd) {
            if (planner_.active() && status_.load() == Status::Connecting)
                status_ = Status::Active;
            return;
        }
        if (cmd->clear) {
            callClear(env);
            if (status_.load() == Status::Active) setDetail("Connected; nothing playing");
            return;
        }
        sendActivity(env, cmd->activity);
    }

    void shutdown(JNIEnv* env) {
        activeInstance_ = this;
        if (env && started_) {
            callClear(env);
            callVoid(env, "nativeStop", "()V");
        }
        started_ = false;
        status_ = Status::Off;
    }

private:
    static Bridge* activeInstance_;
    Planner planner_;
    std::atomic<Status> status_{Status::Off};
    mutable std::mutex mu_;
    std::string detail_ = "Off";
    jclass bridgeClass_ = nullptr;  // global ref, kept for process life
    bool loadAttempted_ = false;
    bool loadOk_ = false;
    bool started_ = false;
    void* handle_ = nullptr;
    detail::Api api_;
    detail::Opaque client_;
    bool clientReady_ = false;
    int64_t lastNowMs_ = 0;
    int64_t startRetryAfterMs_ = 0;

    void setDetail(const char* text) {
        std::lock_guard lock(mu_);
        detail_ = text;
    }

    static bool clearExc(JNIEnv* env, const char* step) {
        if (!env->ExceptionCheck()) return false;
        env->ExceptionClear();
        __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                            "JNI failure: %s", step);
        return true;
    }

    bool ensureLoaded(JNIEnv* env, const std::filesystem::path& modDir,
                      const std::filesystem::path& configDir) {
        if (loadOk_) return true;
        if (loadAttempted_) {
            status_ = Status::Unavailable;
            return false;
        }
        loadAttempted_ = true;
        const auto dex = modDir / "discord.dex";
        const auto so = modDir / "libdiscord_partner_sdk.so";
        std::error_code ec;
        if (!std::filesystem::is_regular_file(dex, ec) ||
            !std::filesystem::is_regular_file(so, ec)) {
            status_ = Status::Unavailable;
            setDetail("Discord component not in this package (public build)");
            return false;
        }
        if (env->PushLocalFrame(32) < 0) { clearExc(env, "frame"); return false; }
        bool ok = false;
        do {
            auto cl = env->FindClass("java/lang/ClassLoader");
            if (!cl || clearExc(env, "ClassLoader")) break;
            auto getParent = env->GetStaticMethodID(
                cl, "getSystemClassLoader", "()Ljava/lang/ClassLoader;");
            auto load = env->GetMethodID(
                cl, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
            if (!getParent || !load || clearExc(env, "ClassLoader methods")) break;
            auto parent = env->CallStaticObjectMethod(cl, getParent);
            if (!parent || clearExc(env, "parent loader")) break;
            auto dexCls = env->FindClass("dalvik/system/DexClassLoader");
            if (!dexCls || clearExc(env, "DexClassLoader")) break;
            auto ctor = env->GetMethodID(
                dexCls, "<init>",
                "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/ClassLoader;)V");
            if (!ctor || clearExc(env, "DexClassLoader ctor")) break;
            const auto optDir = configDir / "discord-dex";
            std::filesystem::create_directories(optDir, ec);
            // Android 14+ dynamic-code-loading: load a read-only
            // private copy of the dex when possible.
            auto loadDex = dex;
            const auto privateDex = optDir / "discord.dex";
            std::filesystem::copy_file(
                dex, privateDex,
                std::filesystem::copy_options::overwrite_existing, ec);
            if (!ec) {
                std::filesystem::permissions(
                    privateDex, std::filesystem::perms::owner_read,
                    std::filesystem::perm_options::replace, ec);
                if (!ec) loadDex = privateDex;
            }
            auto dexPath = env->NewStringUTF(loadDex.string().c_str());
            auto optPath = env->NewStringUTF(optDir.string().c_str());
            auto libPath = env->NewStringUTF(modDir.string().c_str());
            auto loader = env->NewObject(dexCls, ctor, dexPath, optPath,
                                         libPath, parent);
            if (!loader || clearExc(env, "discord dex load")) break;
            auto name = env->NewStringUTF(
                "com.reaaurelis.levimusic.discord.DiscordBridge");
            auto cls = static_cast<jclass>(env->CallObjectMethod(loader, load, name));
            if (!cls || clearExc(env, "DiscordBridge class")) break;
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
                clearExc(env, "DiscordBridge natives")) break;
            bridgeClass_ = static_cast<jclass>(env->NewGlobalRef(cls));
            ok = bridgeClass_ != nullptr;
        } while (false);
        clearExc(env, "discord setup");
        env->PopLocalFrame(nullptr);
        loadOk_ = ok;
        if (!ok) {
            status_ = Status::Error;
            setDetail("Discord bridge failed to load");
        }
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
        self->handle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!self->handle_) {
            __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                                "dlopen failed: %s", dlerror());
            return -1;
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
        if (!api.complete()) return -1;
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
            self->planner_.accepted();
            self->status_ = Status::Active;
            self->setDetail(self->planner_.type() == 2
                                ? "Active (Listening)"
                                : "Active (Playing fallback)");
        } else {
            const int32_t code = self->api_.resultErrorCode
                                     ? self->api_.resultErrorCode(result) : 0;
            __android_log_print(ANDROID_LOG_WARN, "AurelisDiscord",
                                "presence update rejected, code=%d", code);
            self->status_ = Status::Unavailable;
            self->setDetail("Discord unavailable, not logged in, or activity sharing off");
            self->planner_.rejected(self->lastNowMs_);
        }
    }
};

inline Bridge* Bridge::activeInstance_ = nullptr;
#endif  // __ANDROID__

}  // namespace lm_discord
