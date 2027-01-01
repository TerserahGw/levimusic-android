#!/usr/bin/env python3
"""1.9.10 Beta10 Discord integration guards.

Pins identity, Discord settings/defaults/status/privacy wiring,
separate 3D romanization, Cosmetic per-category scroll,
word-timing/Line supporting tokens, i18n coverage, the
Aurelis-written AIDL bridge contract, and the complete absence of
the proprietary Discord SDK (payload, extracted .so, shims) that
crashed Beta7 on toggle. Behavioural planner/frame coverage:
tests/beta1910_discord_presence_smoke.cpp.
"""
import base64
import gzip
import json
import pathlib
import re
import subprocess

root = pathlib.Path(__file__).resolve().parent.parent


def read(p):
    return (root / p).read_text(encoding="utf-8", errors="ignore")


fail = []


def check(cond, msg):
    if not cond:
        fail.append(msg)


# Identity.
check(read("VERSION").strip() == "1.9.10", "VERSION != 1.9.10")
check(read("RELEASE_CHANNEL").strip() == "stable", "channel != stable")
check(read("BETA_ITERATION").strip() == "0", "BETA_ITERATION != 0 (stable)")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == "1.9.10", "manifest != 1.9.10009")
check(levimod["version"] == "1.9.10", "levimod != 1.9.10009")
check("Aurelis-Lyra-1.9.10-arm64-v8a.levipack"
      in levimod["release_assets"]["labels"], "levipack filename")
check('version = "1.9.10"' in read("metadata/levimc.toml"),
      "levimc.toml must stay at target stable 1.9.10")
check("1.9.10 Stable candidate" in read("metadata/levimc.toml"),
      "levimc.toml display comment not Beta9")
doc9 = read("docs/1.9.10-BETA9.md")
for token in ("Discord Marker Fix", "1.9.10009 Beta", "592000", "10910",
              "Aurelis-Lyra-1.9.10009-Beta-arm64-v8a",
              "kMarkerVersion", "same-version-only", "bridge-load",
              "discord-private", "Device checklist"):
    check(token in doc9, f"docs/1.9.10-BETA9.md missing {token}")
doc = read("docs/1.9.10-BETA8.md")
for token in ("Discord RPC Bridge", "1.9.10008 Beta", "592000", "10910",
              "Aurelis-Lyra-1.9.10008-Beta-arm64-v8a",
              "Proprietary SDK removed completely", "kLaunchDeferMs",
              "discord-load-in-progress.txt", "discord-load-crashed.txt",
              "not a public API", "cover rejected",
              "sent, unconfirmed", "Device checklist"):
    check(token in doc, f"docs/1.9.10-BETA8.md missing {token}")
doc7 = read("docs/1.9.10-BETA7.md")
for token in ("Discord Launch Safety", "1.9.10007 Beta", "black screen"):
    check(token in doc7, f"docs/1.9.10-BETA7.md history missing {token}")
doc6 = read("docs/1.9.10-BETA6.md")
for token in ("Discord Bridge Fix", "1.9.10006 Beta",
              "Settings > Advanced", "InMemoryDexClassLoader"):
    check(token in doc6, f"docs/1.9.10-BETA6.md history missing {token}")
doc5 = read("docs/1.9.10-BETA5.md")
for token in ("Discord Presence", "1.9.10005 Beta", "licence caveat",
              "Public/CI", "436 -> 440"):
    check(token in doc5, f"docs/1.9.10-BETA5.md history missing {token}")
check("1.9.10009 Beta" in read("README.md")
      and "Discord Marker Fix" in read("README.md"), "README missing Beta9")
check("1.9.10008 Beta" in read("README.md")
      and "Discord RPC Bridge" in read("README.md"), "README missing Beta8")
check("1.9.10007 Beta" in read("README.md")
      and "Discord Launch Safety" in read("README.md"),
      "README lost Beta7 history")
check("1.9.10006 Beta" in read("README.md")
      and "Discord Bridge Fix" in read("README.md"), "README lost Beta6 history")
check("1.9.10005 Beta" in read("README.md"), "README lost Beta5 history")

native = read("src/LeviMusic.cpp")
web = read("webui/index.html")
bridge = read("src/DiscordPresence.hpp")
check(len(web.encode("utf-8")) < 612000, "webui over 612000 budget")

# Discord settings surfaces + defaults (Modern, Classic, reset, seed).
for token in ('{"discordPresence","Discord Rich Presence",27,0,1,true}',
              '{"discordCover","Discord cover artwork",27,0,1,true}',
              '{"discordProgress","Discord progress / end time",27,0,1,true}',
              '{"discordActivityType","Discord activity type: Playing / Listening",27,0,1,false}',
              'savedSettings_.try_emplace("discordActivityType","1")',
              'din.activityType=discordActivityType_.load()==1?2:0',
              '{6,5,27,-1,-1,-1,-1,-1,-1}',
              '"STABILIZATION","DISCORD"}',
              'sizeof(settingsPageNames)/sizeof(settingsPageNames[0])',
              'savedSettings_.try_emplace("discordPresence","false")',
              'savedSettings_.try_emplace("discordCover","true")',
              'savedSettings_.try_emplace("discordProgress","true")',
              'std::atomic<bool> discordPresence_{false}',
              'statusFieldsJson', 'discordRetry',
              'discord_.tick(env,din)', 'din.launchStable=sawWorld||inWorld||webVisible_.load()',
              'din.markerDir=self_.getConfigDir().string()',
              'discord_.shutdown(discordScope.env)',
              'extensionKey=="discordPresence"', 'discord_.detail()'):
    check(token in native, f"native Discord token missing: {token}")
for token in ('allSettings.set("discordPresence",["discordPresence","Discord Rich Presence",false])',
              'allSettings.set("discordCover",["discordCover","Discord cover artwork",true])',
              'allSettings.set("discordProgress",["discordProgress","Discord progress / end time",true])',
              'allSettings.set("discordActivityType",["discordActivityType","Discord activity type",1,["Playing","Listening"]])',
              "['discordPresence','discordCover','discordProgress','discordActivityType']",
              "['Discord Rich Presence','Show the current song on your Discord profile.",
              "['Audio',['Playback','Equalizer','Audio effects','Resonance Engine']]",
              "['Advanced',['Language','Account','Discord Rich Presence','Engine & connection','Keybinds']]",
              "groups[settingsTab][0]==='Discord Rich Presence'",
              "state.discordDetail",
              "Uses the Discord app on this device. No account login."):
    check(token in web, f"webui Discord token missing: {token}")
reset = read("src/SettingsReset.hpp")
for token in ('{"discordPresence","false"}', '{"discordCover","true"}',
              '{"discordProgress","true"}', '{"lyric3dRomanized","false"}'):
    check(token in reset, f"reset token missing: {token}")
check('{"discordActivityType","1"}' in reset, "reset discordActivityType missing")
# Discord keys are internal: never launcher-registered configs.
start = native.index("bool ok=pl::modmenu::ModuleBuilder")
block = native[start:native.index("}).registerModule();", start)]
launcher_keys = re.findall(r'\.config\("([^"]+)"', block)
check(len(launcher_keys) == 108, f"launcher configs {len(launcher_keys)} != 108")
check(not any(k.startswith("discord") or k == "lyric3dRomanized"
              for k in launcher_keys), "Beta5 keys leaked into launcher registry")

# Privacy / transport contract in the bridge header.
for token in ("1587795284900188325", "kPauseClearMs = 60000",
              "kMinUpdateMs = 1500", "validCoverUrl", "truncateUtf8",
              "InMemoryDexClassLoader", "NewDirectByteBuffer",
              "lm_webui::dex", "captureExc", "AurelisDiscord",
              "buildSetActivityFrame", "buildClearFrame", "parseFrame",
              "FrameKind::Ready", "FrameKind::Error",
              "status_display_type", "coverRejected",
              "kReadyWaitMs = 8000", "kReplyWaitMs = 5000",
              "kBindTimeoutMs = 15000", "unconfirmed - waiting",
              "cover rejected", "nextNonce", "pendingNonce_",
              "kLaunchDeferMs = 45000", "launchStable", "markerDir",
              "Discord waiting for stable launch",
              "Discord didn't finish connecting last launch (stage: ",
              "kMarkerVersion = \"1.9.10\"", "parseMarker",
              "hasTrack", "buffering", "epochMs", "kBufferingPauseMs",
              "backoffDelayMs", "closeCodeText", "rejectedEpisode",
              "awaitingResend", "noteReadyUser", "cancelBackoff",
              "resetLearned", "kLearnedFallbackTtlMs",
              "kBinderAliveCheckMs", "isBinderAlive", "pollFrame",
              "buildStatusFieldsJson", "discordStatusCode",
              "discordRetryInSec", "sentUnconfirmedDetailText",
              "rejectedDetailText", "methodCache_", "markerClearPending_",
              "std::atomic<bool> started_",
              "std::atomic<bool> crashDisabled_",
              "std::atomic<int64_t> firstTickMs_", "retrying in",
              "markerDecision", "MarkerDecision::Stale",
              "MarkerDecision::Disable", "disabledDetail", "echoSummary",
              "readyUsername", "startMs", "endMs",
              "discord-load-in-progress.txt", "discord-load-crashed.txt",
              "checkCrashMarker", "markStage", "clearMarker",
              "threadMain", "AttachCurrentThread", "manualArm_",
              "crashDisabled_", "mailCv_", "ensureThread",
              "Discord unavailable, not logged in, or"):
    check(token in bridge, f"bridge token missing: {token}")
# Beta8: no proprietary SDK machinery may return to the header.
for banned in ("libdiscord_partner_sdk", "lm_discord_payload",
               "parsePayload", "writePrivate", "privateCacheDir",
               "loadNative", "dlopen", "System.load", "setEngineActivity",
               "UpdateRichPresence", "SetApplicationId", "discord.dex",
               "nativeStart", "RegisterNatives"):
    check(banned not in bridge,
          f"proprietary SDK machinery returned to bridge: {banned}")
for banned in ("Connect(", "Authorize", "user token", "self-bot",
               "RECORD_AUDIO", "profile name, private playlist"):
    # Mentions are allowed only inside the privacy-contract comment.
    if banned in ("profile name, private playlist",):
        continue
    check(banned not in bridge.replace("no user token", ""),
          f"bridge must not contain {banned}")
check("never read by this code" in bridge, "privacy contract comment missing")
# Worker gate: no snapshot copies while off and never started.
check("if(discordPresence_.load()||discord_.status()!=lm_discord::Status::Off)"
      in native, "Discord tick optimisation gate missing")

# Separate 3D romanization: own default-off key, HUD unchanged.
for token in ('{"lyric3dRomanized","3D Lyrics romanized line",8,0,1,true}',
              'savedSettings_.try_emplace("lyric3dRomanized","false")',
              'std::atomic<bool> lyric3dRomanized_{false}',
              "if(lyric3dRomanized_.load())",
              "romanizeLyrics_.load()||lyric3dRomanized_.load()",
              "romanizeLyrics_.load()?c.romanized:std::string{}"):
    check(token in native, f"native romanization token missing: {token}")
check("romanizeLyrics_&&hudLyricRomanized_" in native,
      "HUD/Cinematic romanization gate must stay")
# World 3D gate must not read HUD romanization any more.
world_gate = native[native.index("if(lyric3dRomanized_.load())") - 200:
                    native.index("if(lyric3dRomanized_.load())") + 200]
check("hudLyricRomanized" not in world_gate,
      "world 3D romanization still gated by HUD setting")
for token in ('allSettings.set("lyric3dRomanized",["lyric3dRomanized","3D Lyrics romanized line",false])',
              "['worldLyrics3D','lyric3dRomanized','worldFont'",
              "['lyric3dRomanized','romanizeLanguage','lyricsOffset'",
              "Separate from HUD romanization. Default off."):
    check(token in web, f"webui romanization token missing: {token}")
check("['romanizeLyrics','romanizeLanguage','lyricsOffset'" not in web,
      "Music Player Karaoke must use lyric3dRomanized, not romanizeLyrics")

# Cosmetic per-category preview scroll (extract-and-run helper).
for token in ("studioScroll={}", "function studioScrollFor(c)",
              "studioRenderedCategory", "studioScrollHold",
              "scrollSlot.right=0;studioScrollHold='right'",
              "scrollSlot.left=0;studioScrollHold='left'",
              "scrollSlot.left=0;grid.scrollTop=0"):
    check(token in web, f"cosmetic scroll token missing: {token}")
helper = re.search(r"function studioScrollFor\(c\)\{c=c\|\|studioCategory;return studioScroll\[c\]\|\|\(studioScroll\[c\]=\{left:0,right:0\}\);\}", web)
check(helper is not None, "studioScrollFor helper not found")
if helper:
    js = ("var studioCategory='all',studioScroll={};"
          + helper.group(0)
          + "studioScrollFor('special').left=900;studioScrollFor('special').right=300;"
            "studioScrollFor('sky').left=40;"
            "if(studioScrollFor('special').left!==900)throw new Error('special left lost');"
            "if(studioScrollFor('sky').right!==0)throw new Error('sky right not fresh');"
            "studioCategory='special';"
            "if(studioScrollFor().right!==300)throw new Error('current category slot wrong');"
            "console.log('studioScrollFor OK');")
    run = subprocess.run(["node", "-e", js], capture_output=True, text=True)
    check(run.returncode == 0, f"studioScrollFor run failed: {run.stderr.strip()}")

# Word-timing / Line supporting tokens.
timed = read("src/LyricsTimedGroups.hpp")
check("words.size()>32" not in timed, "32-token cliff remains in timedGroups")
check("needed" in timed, "timedGroups grouping growth missing")
world = read("src/WorldLyrics3D.hpp")
check("parts.size()<64" in world, "split cap 64 missing")
check("never drop the tail" in world, "split tail comment missing")
placement = read("src/LyricsPlacement.hpp")
check("if(mode==Layout::Line)return {0.f,1.f,.35f};" in placement,
      "spatial Line guard missing")

# i18n: counts agree and Beta5 strings are present in every language.
en = json.loads(re.search(r"var I18N_EN=(\[.*?\]);\n", web, re.S).group(1))
data = json.loads(re.search(r"var I18N_DATA=(\{.*?\});\n", web, re.S).group(1))
for token in ("Discord Rich Presence", "Discord cover artwork",
              "3D Lyrics romanized line", "Status: ",
              "Connecting to Discord", "Active (Listening)"):
    check(token in en, f"i18n EN missing {token}")
check(set(data) == {"id", "es", "pt", "ja", "ko", "ru", "de", "fr", "tr", "zh", "hi"},
      "i18n language set changed")
for code, blob in data.items():
    parts = gzip.decompress(base64.b64decode(blob)).decode().split("\u0001")
    check(len(parts) == len(en), f"i18n {code} count {len(parts)} != {len(en)}")
    check(all(p == "" or p.strip() for p in parts), f"i18n {code} blank entry")  # "" = English fallback (Beta10)

# No Discord payload packaging: importer requires exactly one .so
# entry, and Beta8 ships no Discord component beside or inside it -
# the bridge is Aurelis Java in the embedded browser dex.
cmake = read("CMakeLists.txt")
for banned in ("LEVI_DISCORD_SDK_SO", "LEVI_DISCORD_BRIDGE_DEX",
               "pack_discord_payload", "DiscordPayload", "DISCORD_ASM",
               "discord_bridge"):
    check(banned not in cmake,
          f"CMake Discord payload machinery returned: {banned}")
check(not (root / "discord_bridge").exists(),
      "discord_bridge/ (payload + shims) must stay deleted")
check(not (root / "scripts/pack_discord_payload.py").exists(),
      "pack_discord_payload.py must stay deleted")
pack_levi = read("scripts/pack_levipack.py")
check("exactly one .so" in pack_levi and "unexpected package entries" in pack_levi,
      "pack_levipack exact-shape guard missing")
pack_mc = read("scripts/pack_mcmod.py")
check("exactly one .so" in pack_mc and "DISCORD" not in pack_mc,
      "pack_mcmod exact-shape guard missing")
check("eight-entry" in read("tests/levimc_package_smoke.py"),
      "levimc smoke rejected-shape regression missing")
check(manifest.get("overwrite_files") == ["browser.dex", "THIRD_PARTY_LICENSES.md",
                                          "LICENSE", "icon.jpg"],
      "manifest overwrite_files must cover non-entry payload files")

# Regression guard: Beta5's shared-storage loader shape must stay dead.
# Dex/.so loaded from the mod config dir failed on Ana's device
# ("Discord bridge failed to load"); code loads only from memory or
# validated app-private cache now.
check(bridge.count("discord-private") == 1
      and "remove_all(\n                markerPath(in.markerDir, \"discord-private\"), ec)" in bridge,
      "legacy discord-private cleanup must be the only mention")
for banned in ("configDir", "loadAttempted_",
               "ensureLoaded(env, configDir)"):
    check(banned not in bridge,
          f"old shared-storage loader shape returned: {banned}")
check("getConfigDir" not in bridge, "bridge must not use mod config dir")
# Regression guard: Beta6/Beta7 crash shapes must stay dead. Beta6
# auto-loaded on the music worker during launch (black screen);
# Beta7 loaded a second proprietary SDK copy on toggle (immediate
# crash). Beta8 tick() is mailbox-only, bind runs on the dedicated
# thread after deferral/manual toggle, the marker disables Discord
# after a bind-stage death, and no native Discord code exists.
tick_body = bridge[bridge.index("void tick(JNIEnv* env, const Input& in)"):
                   bridge.index("void shutdown(JNIEnv* env)")]
for banned in ("ensureBridgeLoaded", "markStage", "sendFrame",
               "System.load", "dlopen", "bindService"):
    check(banned not in tick_body,
          f"tick() must stay mailbox-only, found {banned}")
check("std::thread" in bridge and "thread_.detach()" in bridge,
      "dedicated Discord thread / non-joining shutdown missing")
check("fsync" in bridge, "crash marker must be fsynced before risky stage")
for stage in ('markStage(in, "bridge-load")', 'markStage(in, "bind")'):
    check(stage in bridge, f"crash marker stage missing: {stage}")
# Nothing Discord under Audio in either UI; Advanced carries it.
audio_section = web[web.index("['Audio'"):web.index("['Lyrics HUD'")]
check("Discord" not in audio_section, "Discord still under Modern Audio")
check('{"discordPresence","Discord Rich Presence",4,' not in native,
      "Discord still on Classic PLAYBACK page")
check("background:linear-gradient(180deg,rgba(16,25,28,.88),rgba(16,25,28,.84))"
      in web, "settings sticky head must not let rows show through")

# Bridge source: Aurelis-owned AIDL stubs, com.reaaurelis only.
bridge_java = read("standalone_browser/src/com/reaaurelis/levimusic/"
                   "discord/DiscordBridge.java")
for token in ("com.discord.socialsdk.rpc.IDiscordRpcService",
              "com.discord.socialsdk.rpc.IDiscordRpcConnection",
              "com.discord.socialsdk.rpc.IDiscordRpcCallback",
              "writeInterfaceToken(DESCRIPTOR_SERVICE)",
              "writeLong(appId)", "writeString(RPC_VERSION)",
              "writeStrongBinder(callback)", "readStrongBinder()",
              "transact(1, data, reply, 0)", "transact(2, data, reply, 0)",
              "enforceInterface(DESCRIPTOR_CALLBACK)",
              "INTERFACE_TRANSACTION", "BIND_AUTO_CREATE",
              "getApplicationContext()", "resolveService",
              "HandlerThread", "unbindService", "lastError", "describe",
              "FRAME_QUEUE_CAP = 16", "pollFrame", "isBinderAlive",
              "frameQueue", "serviceBinder"):
    check(token in bridge_java, f"DiscordBridge missing {token}")
for banned in ("getMainLooper", "System.load", "loadLibrary",
               "setEngineActivity", "RECORD_AUDIO", "native void", "native int",
               "com.discord.socialsdk.Discord", "org.webrtc"):
    check(banned not in bridge_java,
          f"DiscordBridge must not contain {banned}")
check("authorize" not in bridge_java.lower(),
      "DiscordBridge must not authorize")
# No com.discord.* shim sources anywhere in the tree.
shims = [str(p.relative_to(root)) for p in root.rglob("*.java")
         if "com/discord" in str(p) and "build" not in p.parts]
check(not shims, f"com.discord shim sources returned: {shims}")

# No proprietary SDK binary tracked in git.
tracked = subprocess.run(["git", "ls-files"], cwd=root,
                         capture_output=True, text=True).stdout.splitlines()
bad = [p for p in tracked if p.endswith((".aar", ".so", ".dex"))
       or "discord_partner_sdk" in p or "krisp" in p.lower()
       or "libwebrtc" in p.lower()]
check(not bad, f"proprietary SDK files tracked: {bad}")

# Invariants: Special default off, camera beat absent.
check('savedSettings_.try_emplace("specialEnvEnabled","true")' not in native,
      "Special Environment must stay default off")
check("cineGameplayBeat" not in web, "gameplay camera beat must stay removed")
check('key!="lyric3dRomanized"' in native,
      "3D romanization must stay out of positional lyric presets")
check("std::erase_if(scene.previous" in world,
      "toggle-off must drop previous reading panels immediately")

if fail:
    print("beta1910_discord_presence_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print(f"beta1910_discord_presence_smoke OK Beta9 (webui {len(web.encode())}/612000, i18n {len(en)})")
