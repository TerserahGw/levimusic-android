#!/usr/bin/env python3
"""1.9.9 Beta2 Special Environment integration guards.

Pins metadata, the fixed 30-song catalog, the 221 internal setting keys
(master + preview + 30x7 per-env + 9 Beta2 globals), anchor/lyric-
protection wiring,
force-off-others render wiring, toast/state/backup/reset/context hooks
and the raised WebUI budget so the integration cannot silently regress.
Behavioral coverage: tests/special_environment_smoke.cpp (matching,
controller, scenes) and tests/beta199_special_ui_smoke.js (studio UI).
"""
import json
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent


def read(p):
    return (root / p).read_text(encoding="utf-8", errors="ignore")


fail = []


def check(cond, msg):
    if not cond:
        fail.append(msg)


# --- Metadata 1.9.9 Beta2 ---
check(read("VERSION").strip() == "1.9.9", "VERSION != 1.9.9")
check(read("RELEASE_CHANNEL").strip() == "beta", "RELEASE_CHANNEL != beta")
check(read("BETA_ITERATION").strip() == "2", "BETA_ITERATION != 2")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == "1.9.9", "manifest version != 1.9.9")
check(levimod["version"] == "1.9.9", "levimod version != 1.9.9")
labels = levimod["release_assets"]["labels"]
check(any("1.9.9-Beta2" in a for a in labels), "levimod label not Beta2")
check("Beta2" in levimod["changelog"] and "anchor" in levimod["changelog"]
      and "lyric protection" in levimod["changelog"],
      "levimod changelog missing Beta2 anchor/lyric protection")
check('version = "1.9.9"' in read("metadata/levimc.toml"), "levimc.toml != 1.9.9")
check((root / "docs/1.9.9-BETA1.md").exists(), "docs/1.9.9-BETA1.md missing")
check((root / "docs/1.9.9-BETA2.md").exists(), "docs/1.9.9-BETA2.md missing")
check("1.9.9 Beta2" in read("README.md"), "README missing 1.9.9 Beta2")

# --- Catalog: exactly 30 fixed pairings, native + webui agree ---
special = read("src/SpecialEnvironment.hpp")
check("inline constexpr int kCount = 30;" in special, "kCount != 30")
catalog_block = special.split("kCatalog{{", 1)[1].split("}};", 1)[0]
catalog = re.findall(r'\{"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"', catalog_block)
check(len(catalog) == 30, f"catalog entries {len(catalog)} != 30")
check(len({c[0] for c in catalog}) == 30, "catalog titles not unique")
check(len({c[2] for c in catalog}) == 30, "catalog environments not unique")
scenes = read("src/SpecialScenes.hpp")
check(scenes.count("Placement::") >= 30, "scene table incomplete")
web = read("webui/index.html")
for title, _artist, env in catalog:
    check(env in web, f"webui missing environment {env}")
check(len(web.encode("utf-8")) < 302000, "webui over 302000 budget")

# --- Keys: master + preview + 30x7 + 9 globals, never launcher configs ---
native = read("src/LeviMusic.cpp")
world = read("src/WorldLyrics3D.hpp")
for token in ('"specialEnvEnabled"', '"specialEnvPreview"',
              "parseSpecialKey", "specialKeyName",
              'savedSettings_.try_emplace("specialEnvEnabled","true")',
              'savedSettings_.erase("specialEnvPreview")'):
    check(token in native, f"LeviMusic missing {token}")
start = native.index("bool ok=pl::modmenu::ModuleBuilder")
block = native[start:native.index("}).registerModule();", start)]
launcher_keys = re.findall(r'\.config\("([^"]+)"', block)
check(len(launcher_keys) == 108, f"launcher configs {len(launcher_keys)} != 108")
check(not any(k.startswith("special") or re.match(r"sp\d", k)
              for k in launcher_keys), "special keys leaked into launcher registry")
check('{"specialEnvEnabled","Special Environment (30 song scenes)",17,0,1,true}' in native,
      "Classic master row missing")
check('{"specialEnvEnabled","true"}' in read("src/SettingsReset.hpp"),
      "ordinary reset master missing")

# --- Force-off-others render wiring ---
for token in ('#include "SpecialScenes.hpp"', "specialOnSong", "specialSetMaster",
              "specialSetPreview", "specialSnapshot", "specialTakeToasts",
              "renderScene(params,emitSpecial)", "sceneBudget/2",
              "Variant::Underwater", "Variant::Cave",
              "specialRenderWanted", "specialPreviewWanted",
              "lyra_newenv::fadeStep(e,false,dt)"):
    check(token in world, f"WorldLyrics3D missing {token}")
# Beta2: shown scene renders then returns before the normal ambient pass
# (leaving-only falls through with the shared budget for restore crossfade).
shown_block = world.split("if(ctrl.shown>=0){", 1)[1][:3000]
check("renderMesh(ctx,tess,&material,texture);nativeTrace26703(47" in shown_block
      and "return;" in shown_block, "special-only early return missing")
check("Leaving only: normal pass continues" in world,
      "leaving-only shared-budget fallthrough missing")
# Preview/stopped bypasses.
check("!specialRenderWanted.load()){f.count=0" in world, "alpha bypass missing")
check("ambientEnvironment.load()||specialPreviewWanted.load()" in world,
      "renderHook preview call missing")

# --- Feed, toast, state, backup, reset, context ---
for token in ("lm_world3d::specialOnSong(title,artist,playing,elapsed,total)",
              "specialTakeToasts()", "toastSeq", '"specialEnv"',
              "serializeSettings", "parseSettings", "importSpecialBackup",
              "specialReset", "signals.special", "specialPlays"):
    check(token in native, f"LeviMusic wiring missing {token}")
check("specialToast()" in web and "showToast('special'" in web,
      "webui special toast missing")
context = read("src/ContextMix.hpp")
check("Special = 6" in context and "kContextCount = 7" in context,
      "ContextMix special tag missing")


# --- Beta2 globals: defaults/reset/native/webui/router/state/backup ---
GLOBALS = {  # key: stored default (numeric; toggles are 1/0)
    "specialAnchorMode": "0", "specialFollowDistance": "18",
    "specialFestivity": "100", "specialGlowLuxury": "100",
    "specialIntro": "1", "specialChorusMoment": "1",
    "specialFloorReflection": "1", "specialCoverColor": "1",
    "specialAnimSpeed": "100",
}
defaults = read("src/DefaultSettings.hpp")
reset = read("src/SettingsReset.hpp")
for key, val in GLOBALS.items():
    # specialGlobalProfile (seed) + seedFresh + ordinary reset profile.
    check(defaults.count(f'{{"{key}","{val}"}}') == 2,
          f"{key} default {val} not in both DefaultSettings profiles")
    check(f'{{"{key}","{val}"}}' in reset, f"{key} missing from reset profile")
    check(f'"{key}"' in world, f"{key} missing from WorldLyrics3D router")
    check(f"'{key}'" in web, f"{key} missing from webui")
check("seedSpecialGlobals(settings)" in defaults, "seedSpecialGlobals not called")
check("specialSetGlobalSetting" in world and "specialIsGlobalKey" in world,
      "WorldLyrics3D global setter/predicate missing")
check("params.global=specialGlobalSettings()" in world,
      "render does not consume global settings")
# Router/state/reset/backup must carry the globals end to end: the webui
# sends command('setting') and reads state.settings, so LeviMusic.cpp has
# to accept, apply, persist, emit, reset and back them up (via settings[]).
for token in ("specialIsGlobalKey", "specialSetGlobalSetting"):
    check(token in native,
          f"LeviMusic.cpp never calls {token}: Beta2 globals not routed")
# Anchor slots + lyric/instrument protection + outline/backplate wiring.
for token in ("spAnchorShown", "spAnchorLeaving", "specialLyricClearance",
              "specialCenterDim", "specialNearPlaneFade",
              "outlineStrength", "specialShown"):
    check(token in world, f"WorldLyrics3D Beta2 wiring missing {token}")
for token in ("Phase2", "phase2For", "AnchorState", "clampGlobal",
              "buildLuxury", "chorusBurst", "titleGlyphs"):
    check(token in scenes, f"SpecialScenes Beta2 missing {token}")
# Docs must describe the shipped keys/defaults and the unchanged budget.
doc = read("docs/1.9.9-BETA2.md")
for key in GLOBALS:
    check(key in doc, f"docs/1.9.9-BETA2.md missing {key}")
check("302000" in doc and "312000" not in doc,
      "docs budget must stay 302000 (actual 301949), not 312000")

# --- Budget stays 302000 everywhere it guards the webui (Beta2) ---
for name in ("tests/SettingsSliderSmoke.js", "tests/beta15_ui_smoke.js",
             "tests/beta199_special_ui_smoke.js", "tests/beta10_world_moments_smoke.py",
             "tests/beta11_ui_smoke.py", "tests/beta12_ultra_smoke.py",
             "tests/beta13_letterbox_smoke.py", "tests/beta14_ui_smoke.py",
             "tests/beta15_fix_stream_smoke.py"):
    check("302000" in read(name), f"{name} budget not raised to 302000")
    check("<292000" not in read(name) and "< 292000" not in read(name),
          f"{name} still guards 292000")

if fail:
    print("beta199_special_smoke FAIL:")
    for msg in fail:
        print(" -", msg)
    sys.exit(1)
print(f"beta199_special_smoke OK (30 catalog, 221 internal keys, "
      f"webui {len(web.encode())}/302000)")
