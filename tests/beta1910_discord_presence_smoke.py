#!/usr/bin/env python3
"""1.9.10 Beta7 Discord Launch Safety integration guards (Beta5/Beta6 retained).

Pins identity, Discord settings/defaults/status/privacy/lazy-failure
wiring, separate 3D romanization, Cosmetic per-category scroll,
word-timing/Line supporting tokens, i18n coverage, optional package
injection and the no-proprietary-SDK-in-repo contract. Behavioural
planner coverage: tests/beta1910_discord_presence_smoke.cpp.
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
check(read("RELEASE_CHANNEL").strip() == "beta", "channel != beta")
check(read("BETA_ITERATION").strip() == "7", "BETA_ITERATION != 7")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == "1.9.10007", "manifest != 1.9.10007")
check(levimod["version"] == "1.9.10007", "levimod != 1.9.10007")
check("Aurelis-Lyra-1.9.10007-Beta-arm64-v8a.levipack"
      in levimod["release_assets"]["labels"], "levipack filename")
check('version = "1.9.10"' in read("metadata/levimc.toml"),
      "levimc.toml must stay at target stable 1.9.10")
check("1.9.10007 Beta" in read("metadata/levimc.toml"),
      "levimc.toml display comment not Beta7")
doc = read("docs/1.9.10-BETA7.md")
for token in ("Discord Launch Safety", "1.9.10007 Beta", "592000", "10910",
              "Aurelis-Lyra-1.9.10007-Beta-arm64-v8a", "black screen",
              "kLaunchDeferMs", "Dedicated Discord thread",
              "discord-load-in-progress.txt", "discord-load-crashed.txt",
              "toggle off/on to retry", "Device checklist"):
    check(token in doc, f"docs/1.9.10-BETA7.md missing {token}")
doc6 = read("docs/1.9.10-BETA6.md")
for token in ("Discord Bridge Fix", "1.9.10006 Beta",
              "Settings > Advanced", "InMemoryDexClassLoader"):
    check(token in doc6, f"docs/1.9.10-BETA6.md history missing {token}")
doc5 = read("docs/1.9.10-BETA5.md")
for token in ("Discord Presence", "1.9.10005 Beta", "licence caveat",
              "Public/CI", "436 -> 440"):
    check(token in doc5, f"docs/1.9.10-BETA5.md history missing {token}")
check("1.9.10007 Beta" in read("README.md")
      and "Discord Launch Safety" in read("README.md"), "README missing Beta7")
check("1.9.10006 Beta" in read("README.md")
      and "Discord Bridge Fix" in read("README.md"), "README lost Beta6 history")
check("1.9.10005 Beta" in read("README.md"), "README lost Beta5 history")

native = read("src/LeviMusic.cpp")
web = read("webui/index.html")
bridge = read("src/DiscordPresence.hpp")
check(len(web.encode("utf-8")) < 592000, "webui over 592000 budget")

# Discord settings surfaces + defaults (Modern, Classic, reset, seed).
for token in ('{"discordPresence","Discord Rich Presence",27,0,1,true}',
              '{"discordCover","Discord cover artwork",27,0,1,true}',
              '{"discordProgress","Discord progress / end time",27,0,1,true}',
              '{6,5,27,-1,-1,-1,-1,-1,-1}',
              '"STABILIZATION","DISCORD"}',
              'sizeof(settingsPageNames)/sizeof(settingsPageNames[0])',
              'savedSettings_.try_emplace("discordPresence","false")',
              'savedSettings_.try_emplace("discordCover","true")',
              'savedSettings_.try_emplace("discordProgress","true")',
              'std::atomic<bool> discordPresence_{false}',
              'discordStatus', 'discordDetail',
              'discord_.tick(env,din)', 'din.launchStable=sawWorld||inWorld||webVisible_.load()',
              'din.markerDir=self_.getConfigDir().string()',
              'discord_.shutdown(discordScope.env)',
              'extensionKey=="discordPresence"', 'discord_.detail()'):
    check(token in native, f"native Discord token missing: {token}")
for token in ('allSettings.set("discordPresence",["discordPresence","Discord Rich Presence",false])',
              'allSettings.set("discordCover",["discordCover","Discord cover artwork",true])',
              'allSettings.set("discordProgress",["discordProgress","Discord progress / end time",true])',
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
              "Discord component not in this package (public build)",
              "InMemoryDexClassLoader", "NewDirectByteBuffer",
              "privateCacheDir", "java.io.tmpdir", "/data/user_de/",
              "loadNative", "lastJavaError", "captureExc",
              "AurelisDiscord", "loadRetryAfterMs_",
              "native-dlopen", "bridge-natives", "dex-loader",
              "kLaunchDeferMs = 45000", "launchStable", "markerDir",
              "Discord waiting for stable launch",
              "Discord disabled after load crash (stage: ",
              "discord-load-in-progress.txt", "discord-load-crashed.txt",
              "checkCrashMarker", "markStage", "clearMarker",
              "threadMain", "AttachCurrentThread", "manualArm_",
              "crashDisabled_", "mailCv_", "ensureThread",
              "libdiscord_partner_sdk.so", "discord.dex",
              "UpdateRichPresence", "SetApplicationId"):
    check(token in bridge, f"bridge token missing: {token}")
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
    check(all(parts), f"i18n {code} has empty entry")

# Embedded payload packaging: importer requires exactly one .so entry,
# so Discord must live inside liblevimusic.so, never as archive entries.
cmake = read("CMakeLists.txt")
for token in ("LEVI_DISCORD_SDK_SO", "LEVI_DISCORD_BRIDGE_DEX",
              "pack_discord_payload.py", "DiscordPayload.S.in",
              "Discord injection needs both", "exactly one .so"):
    check(token in cmake, f"CMake Discord token missing: {token}")
check("LEVI_DISCORD_PACK_COMMANDS" not in cmake,
      "Discord files must not be copied into the package directory")
for token in ("lm_discord_payload_start", "parsePayload", "writePrivate",
              "integrity check failed", "aurelis-discord-"):
    check(token in bridge, f"bridge payload token missing: {token}")
check("modDir / \"discord.dex\"" not in bridge
      and "modDir / \"libdiscord_partner_sdk.so\"" not in bridge,
      "bridge must not load Discord files beside the mod")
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
for banned in ("discord-private", "configDir", "loadAttempted_",
               "ensureLoaded(env, configDir)"):
    check(banned not in bridge,
          f"old shared-storage loader shape returned: {banned}")
check("getConfigDir" not in bridge, "bridge must not use mod config dir")
# Regression guard: Beta6's launch-blocking shape must stay dead.
# Beta6 auto-loaded on the music worker during launch with the
# toggle carried over ON and posted setEngineActivity to the main
# looper; Ana stuck on a black screen. Beta7 tick() is mailbox-only,
# load stages run on the dedicated thread after deferral/manual
# toggle, and a crash marker disables Discord after a load death.
tick_body = bridge[bridge.index("void tick(JNIEnv* env, const Input& in)"):
                   bridge.index("void shutdown(JNIEnv* env)")]
for banned in ("ensureLoaded", "loadNative", "initialize", "nativeStart",
               "System.load", "dlopen"):
    check(banned not in tick_body,
          f"tick() must stay mailbox-only, found {banned}")
check("std::thread" in bridge and "thread_.detach()" in bridge,
      "dedicated Discord thread / non-joining shutdown missing")
check("fsync" in bridge, "crash marker must be fsynced before risky stage")
for stage in ('markStage(in, "dex-load")', 'markStage(in, "native-load")',
              'markStage(in, "init")', 'markStage(in, "native-start")'):
    check(stage in bridge, f"crash marker stage missing: {stage}")
# Nothing Discord under Audio in either UI; Advanced carries it.
audio_section = web[web.index("['Audio'"):web.index("['Lyrics HUD'")]
check("Discord" not in audio_section, "Discord still under Modern Audio")
check('{"discordPresence","Discord Rich Presence",4,' not in native,
      "Discord still on Classic PLAYBACK page")
check("background:linear-gradient(180deg,rgba(16,25,28,.88),rgba(16,25,28,.84))"
      in web, "settings sticky head must not let rows show through")

# Bridge sources: Aurelis-owned, inert voice/auth/foreground stubs.
bridge_java = read("discord_bridge/src/com/reaaurelis/levimusic/discord/DiscordBridge.java")
check("setEngineActivity" in bridge_java, "DiscordBridge setEngineActivity missing")
for token in ("loadNative", "System.load(path)", "lastError", "describe"):
    check(token in bridge_java, f"DiscordBridge missing {token}")
for banned in ("getMainLooper", "new Handler", "Looper"):
    check(banned not in bridge_java,
          f"DiscordBridge must not post to main thread: {banned}")
check("authorize" not in bridge_java.lower(), "DiscordBridge must not authorize")
for path in ("discord_bridge/src/com/discord/socialsdk/AuthenticationActivity.java",
             "discord_bridge/src/com/discord/socialsdk/ForegroundService.java",
             "discord_bridge/src/com/discord/socialsdk/DiscordAudioManager.java",
             "discord_bridge/src/com/discord/socialsdk/DiscordAudioManagerLegacy.java",
             "discord_bridge/src/com/discord/org/webrtc/ContextUtils.java",
             "discord_bridge/src/com/discord/org/webrtc/ApplicationContextProvider.java",
             "discord_bridge/src/com/discord/org/webrtc/WebRtcClassLoader.java"):
    body = read(path)
    check("Aurelis" in body, f"{path} must be marked Aurelis-written")
    check("RECORD_AUDIO" not in body, f"{path} must not request mic")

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
print(f"beta1910_discord_presence_smoke OK Beta7 (webui {len(web.encode())}/592000, i18n {len(en)})")
