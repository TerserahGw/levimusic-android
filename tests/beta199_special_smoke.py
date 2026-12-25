#!/usr/bin/env python3
"""1.9.9 Beta1 Special Environment integration guards.

Pins metadata, the fixed 30-song catalog, the 212 internal setting keys,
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


# --- Metadata 1.9.9 Beta1 ---
check(read("VERSION").strip() == "1.9.9", "VERSION != 1.9.9")
check(read("RELEASE_CHANNEL").strip() == "beta", "RELEASE_CHANNEL != beta")
check(read("BETA_ITERATION").strip() == "1", "BETA_ITERATION != 1")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == "1.9.9", "manifest version != 1.9.9")
check(levimod["version"] == "1.9.9", "levimod version != 1.9.9")
labels = levimod["release_assets"]["labels"]
check(any("1.9.9-Beta1" in a for a in labels), "levimod label not Beta1")
check("Beta1" in levimod["changelog"] and "Special Environment" in levimod["changelog"],
      "levimod changelog missing Beta1 Special Environment")
check('version = "1.9.9"' in read("metadata/levimc.toml"), "levimc.toml != 1.9.9")
check((root / "docs/1.9.9-BETA1.md").exists(), "docs/1.9.9-BETA1.md missing")
check("1.9.9 Beta1" in read("README.md"), "README missing 1.9.9 Beta1")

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

# --- Keys: master + preview + 30x7 internal, never launcher configs ---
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
check(not any(k.startswith("specialEnv") or re.match(r"sp\d", k)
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
check("ctrl.shown>=0" in world and "return;" in world.split("ctrl.shown>=0", 1)[1][:4000],
      "special-only early return missing")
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

# --- Budgets raised explicitly everywhere they guard the webui ---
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
print("beta199_special_smoke OK (30 catalog, 212 internal keys, budget 302000)")
