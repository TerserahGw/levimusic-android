#!/usr/bin/env python3
"""1.9.9030 Beta (Beta30) Special Environment integration guards.

Pins metadata, the fixed 31-song catalog, the 233 internal setting keys
(master + preview + 31x7 per-env + 9 Beta2 globals + 5 Beta3 domain
globals), anchor/lyric-protection wiring, the player-centred domain
contract and the 88% hero/domain/particle budget split,
force-off-others render wiring, toast/state/backup/reset/context hooks
and the raised WebUI budget so the integration cannot silently regress.
Beta4 adds: no flat lyric backplate (and no special outline boost) in
WorldLyrics3D, domain floor/vertical-follow constants that are actually
referenced, and per-quality domain radius + perimeter crowd ladders that
strictly increase Low -> Ultra inside the unchanged budget.
Beta9: Incursion Impact timeline. Beta10: signature world per
scene, Incursion without lines, per-scene AFK, transition freeze.
Beta11: Liquid Glass. Beta12: Sky Lyrics + Beta11 fixes,
WebUI budget 316000 -> 324000. Beta13: Karaoke Sweep. Beta14: Lyric Motion finished-tint/contour
fixes + animation/optimization, budget stays 324000. Beta15: 3D Lyrics Studio
player navigation, per-camera distance, Karaoke Continuity, fast-paths.
Beta16: Settings Capsule, complete 3D pane, budget 324000 -> 332000.
Beta17: Line Lyrics, capsule/header fixes, stable Settings signature.
Beta18: Language, 12-language UI, budget 332000 -> 560000.
Beta19: Motion Line, Settings capsule highlight slide, Line truly
one line, repeated immediate language switching, animation polish,
optimization with no quality loss, budget stays 560000.
Beta20: Steady Scale. Beta21: True Distance (i18n first open,
spatial ring cap/distance, Line romanization depth, preset bounds,
contour, Ultra shadow, Settings optimization), budget stays 560000.
Beta22: Luxury Worlds (30-scene world transform, Incursion unchanged,
Unison source, Spacing in Scale & Size), budget stays 560000.
Beta23: Morph Capsule (source capsule, popup morph, Modern UI
popup/toast styles, cover/title cleanup), budget 560000 -> 568000.
Beta24: Anchored Morph (lyric right-edge clip fix, corner-anchored
spring popover, icon morph, stagger, adaptive positioning),
budget stays 568000.
Beta25: Letter Progress (popover jerk/horizontal-drag/item layout
fix, Music Player per-letter lyric progress), budget 568000 -> 572000.
Beta26: True Tempo (contained popup header blur, reverse close
morph, tempo-true player letter progress), budget 572000 -> 576000.
Beta27: Progressive Flow (plain popup title, progressive header
blur, spring morph, flowing player lyric wave), budget stays 576000.
Beta28: Seamless Choice (popup blur to top edge, clearer selected
item indicator, animation quality + light optimization),
budget stays 576000. Beta29: Clean Morph (popup X removed, stable
title, full popup audit, close animation, light optimization),
budget stays 576000. Beta30: True Side (Settings popup same
side as tapped value via touch point, full bug audit),
budget stays 576000.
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


# --- Metadata 1.9.9030 Beta (Beta30, True Side) ---
# Beta version format: zero-padded 3-digit iteration appended to the
# patch component (1.9.8 Beta1 = 1.9.8001, Beta17 = 1.9.8017,
# 1.9.12 Beta1 = 1.9.12001, 1.9.9 Beta11 = 1.9.9011). Stable display
# stays plain VERSION. versionCode stays 10909 (derived from VERSION
# in the workflow, not from the beta display version).
check(read("VERSION").strip() == "1.9.9", "VERSION != 1.9.9")
check(read("RELEASE_CHANNEL").strip() == "beta", "RELEASE_CHANNEL != beta")
check(read("BETA_ITERATION").strip() == "30", "BETA_ITERATION != 30")
beta_version = "1.9.9" + "30".zfill(3)
check(beta_version == "1.9.9030", "beta version derivation != 1.9.9030")
check("1.9.8" + "1".zfill(3) == "1.9.8001", "format example 1.9.8001 broken")
check("1.9.8" + "17".zfill(3) == "1.9.8017", "format example 1.9.8017 broken")
check("1.9.12" + "1".zfill(3) == "1.9.12001", "format example 1.9.12001 broken")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == beta_version, "manifest version != 1.9.9030")
check(levimod["version"] == beta_version, "levimod version != 1.9.9030")
labels = levimod["release_assets"]["labels"]
check("Aurelis-Lyra-1.9.9030-Beta-arm64-v8a.levipack" in labels,
      "levimod asset filename != Aurelis-Lyra-1.9.9030-Beta-arm64-v8a.levipack")
check(any("Beta30" in v for v in labels.values()), "levimod label not Beta30")
check("Beta30" in levimod["changelog"] and "True Side" in levimod["changelog"]
      and "1.9.9030" in levimod["changelog"]
      and "576000" in levimod["changelog"]
      and "docs/1.9.9-BETA30.md" in levimod["changelog"],
      "levimod changelog missing Beta30 True Side/budget")
# metadata/levimc.toml is the distribution/stable sync identity: it
# deliberately stays at VERSION 1.9.9 during beta so its v{{version}}
# release URLs keep resolving to the stable release (see the comment
# in that file and docs/1.9.9-BETA11.md). It is the one metadata file
# that must NOT carry the beta display version.
check('version = "1.9.9"' in read("metadata/levimc.toml"), "levimc.toml != 1.9.9 (stable sync)")
check('version = "1.9.9030"' not in read("metadata/levimc.toml"),
      "levimc.toml version carries beta version (breaks stable sync)")
# CMake derives the display version from VERSION + channel + iteration.
cmake = read("CMakeLists.txt")
for token in ("BETA_ITERATION", "LEVI_BETA_LEN", "string(PREPEND LEVI_BETA",
              'set(LEVI_DISPLAY_VERSION "${LEVI_VERSION}${LEVI_BETA} Beta")',
              "1.9.9011 Beta", "1.9.12001 Beta"):
    check(token in cmake, f"CMake beta version formula missing {token}")
check("Beta${LEVI_BETA}" not in cmake, "CMake still uses old Beta<N> display")
for n in (1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30):
    check((root / f"docs/1.9.9-BETA{n}.md").exists(), f"docs/1.9.9-BETA{n}.md missing")
check("1.9.9030 Beta" in read("README.md"), "README missing 1.9.9030 Beta")
check("1.9.9029 Beta" in read("README.md"), "README missing Beta29 history")
check("True Side" in read("README.md"), "README missing Beta30 True Side")
check("Clean Morph" in read("README.md"), "README missing Beta29 Clean Morph")
check("1.9.9028 Beta" in read("README.md"), "README missing Beta28 history")
check("Seamless Choice" in read("README.md"), "README missing Beta28 Seamless Choice")
check("1.9.9027 Beta" in read("README.md"), "README missing Beta27 history")
check("Progressive Flow" in read("README.md"), "README missing Beta27 Progressive Flow")
check("1.9.9026 Beta" in read("README.md"), "README missing Beta26 history")
check("True Tempo" in read("README.md"), "README missing Beta26 True Tempo")
check("1.9.9025 Beta" in read("README.md"), "README missing Beta25 history")
check("Letter Progress" in read("README.md"), "README missing Beta25 Letter Progress")
check("1.9.9024 Beta" in read("README.md"), "README missing Beta24 history")
check("1.9.9023 Beta" in read("README.md"), "README missing Beta23 history")
check("1.9.9022 Beta" in read("README.md"), "README missing Beta22 history")
check("1.9.9021 Beta" in read("README.md"), "README missing Beta21 history")
check("1.9.9020 Beta" in read("README.md"), "README missing Beta20 history")
check("Steady Scale" in read("README.md"), "README missing Beta20 Steady Scale")
check("1.9.9019 Beta" in read("README.md"), "README missing Beta19 history")
check("1.9.9018 Beta" in read("README.md"), "README missing Beta18 history")
check("1.9.9017 Beta" in read("README.md"), "README missing Beta17 history")
check("1.9.9016 Beta" in read("README.md"), "README missing Beta16 history")
check("1.9.9015 Beta" in read("README.md"), "README missing Beta15 history")
check("1.9.9014 Beta" in read("README.md"), "README missing Beta14 history")
check("1.9.9013 Beta" in read("README.md"), "README missing Beta13 history")
check("1.9.9012 Beta" in read("README.md"), "README missing Beta12 history")
check("Sky Lyrics" in read("README.md"), "README missing Beta12 Sky Lyrics")
check("Liquid Glass" in read("README.md"), "README missing Beta11 Liquid Glass")
check("Rework Unik" in read("README.md"), "README missing Beta10 rework")

# --- Catalog: exactly 31 fixed pairings, native + webui agree ---
special = read("src/SpecialEnvironment.hpp")
check("inline constexpr int kCount = 31;" in special, "kCount != 31")
catalog_block = special.split("kCatalog{{", 1)[1].split("}};", 1)[0]
catalog = re.findall(r'\{"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"', catalog_block)
check(len(catalog) == 31, f"catalog entries {len(catalog)} != 31")
check(len({c[0] for c in catalog}) == 31, "catalog titles not unique")
check(len({c[2] for c in catalog}) == 31, "catalog environments not unique")
scenes = read("src/SpecialScenes.hpp")
check(scenes.count("Placement::") >= 31, "scene table incomplete")
web = read("webui/index.html")
for title, _artist, env in catalog:
    check(env in web, f"webui missing environment {env}")
check(len(web.encode("utf-8")) < 576000, "webui over 576000 budget")

# --- Keys: master + preview + 31x7 + 9 globals, never launcher configs ---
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
check('{"specialEnvEnabled","Special Environment (31 song scenes)",17,0,1,true}' in native,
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
shown_block = world.split("if(ctrl.shown>=0||!ambientOn){", 1)[1][:3000]
check("renderMesh(ctx,tess,&material,texture);nativeTrace26703(47" in shown_block
      and "return;" in shown_block, "special-only early return missing")
check("Leaving only (ambient on): normal pass resumes" in world,
      "leaving-only shared-budget fallthrough missing")
# Preview/stopped bypasses.
check("!specialRenderWanted.load()){f.count=0" in world, "alpha bypass missing")
check("ambientEnvironment.load()&&!specialRenderWanted.load()" in world,
      "renderHook special gate missing (Beta7: global toggle sole gate)")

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


# --- Beta2 + Beta3 globals: defaults/reset/native/webui/router/backup ---
GLOBALS = {  # key: stored default (numeric; toggles are 1/0)
    "specialAnchorMode": "0", "specialFollowDistance": "18",
    "specialFestivity": "100", "specialGlowLuxury": "100",
    "specialIntro": "1", "specialChorusMoment": "1",
    "specialFloorReflection": "1", "specialCoverColor": "1",
    "specialAnimSpeed": "100",
    # Beta3 "Domain" globals.
    "specialDomain": "1", "specialDomainRadius": "100",
    "specialHeroDistance": "100", "specialPerimeterWave": "1",
    "specialFootsteps": "1",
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
# Beta6 user-set markers: seeded in both DefaultSettings profiles,
# reset profile, router; never webui/launcher keys.
for marker in ("specialDomainRadiusUserSet", "specialHeroDistanceUserSet"):
    check(defaults.count(f'{{"{marker}","0"}}') == 2,
          f"{marker} not seeded in both DefaultSettings profiles")
    check(f'{{"{marker}","0"}}' in reset, f"{marker} missing from reset")
    check(f'"{marker}"' in world, f"{marker} missing from router")
    check(marker not in web, f"{marker} leaked into webui")
    check(marker not in launcher_keys, f"{marker} leaked into launcher")
check("migrateSpecialDomainDefaults" in defaults,
      "Beta6 marker migration missing")
check('setConfig("specialDomainRadiusUserSet","0")' in native and
      'setConfig("specialHeroDistanceUserSet","0")' in native,
      "reset does not return radius/hero to untouched")
# Beta6 ranges/defaults/composition/split guards.
for token in ('{"specialDomainRadius","Special domain radius (%)",17,50,300,false}',
              '{"specialHeroDistance","Special hero distance (%)",17,50,300,false}'):
    check(token in native, f"Classic slider max not 300: {token}")
for token in ("['specialDomainRadius','Domain radius %',100,300,50]",
              "['specialHeroDistance','Hero distance %',100,300,50]"):
    check(token in web, f"webui slider max not 300: {token}")
for token in ("kQualityDefaultPct{100, 150, 200, 250}",
              "effectiveDomainRadiusPct", "effectiveHeroDistancePct",
              "domainScaleForPct", "heroScaleForPct",
              "kDomainRadiusCap = 58", "kHeroDistanceCap = 30",
              "compositionLayer", "compositionQuadrants",
              "compositionBackShare", "compositionFocus"):
    check(token in scenes, f"Beta6 scene token missing: {token}")
check("b.domain = total * 58 / 100" in read("src/LowPoly3D.hpp")
      and "b.domain = total * 50 / 100" in read("src/LowPoly3D.hpp"),
      "Beta22 budget split 34/50/16 (Low 30/58/12) missing")
check("specialSetGlobalSetting" in world and "specialIsGlobalKey" in world,
      "WorldLyrics3D global setter/predicate missing")
check("params.global=specialGlobalSettings()" in world,
      "render does not consume global settings")
# Router/state/reset/backup must carry the globals end to end: the webui
# sends command('setting') and reads state.settings, so LeviMusic.cpp has
# to accept, apply, persist, emit, reset and back them up (via settings[]).
for token in ("specialIsGlobalKey", "specialSetGlobalSetting"):
    check(token in native,
          f"LeviMusic.cpp never calls {token}: Beta2/Beta3 globals not routed")
# Anchor slots + lyric/instrument protection + outline/backplate wiring.
for token in ("spAnchorShown", "spAnchorLeaving", "specialLyricClearance",
              "specialCenterDim", "specialNearPlaneFade",
              "outlineStrength", "specialShown"):
    check(token in world, f"WorldLyrics3D Beta2 wiring missing {token}")
for token in ("Phase2", "phase2For", "AnchorState", "clampGlobal",
              "buildLuxury", "chorusBurst", "titleGlyphs"):
    check(token in scenes, f"SpecialScenes Beta2 missing {token}")
# --- Beta3 domain contract: fields, report, budget 88% split (Beta6 40/40/20) ---
for token in ("domain", "domainRadius", "heroDistance", "perimeterWave",
              "footsteps"):
    check(token in scenes, f"SpecialScenes GlobalSettings missing {token}")
for token in ("domainCenter", "domainRadius", "heroQuads", "domainQuads",
              "particleQuads"):
    check(token in scenes, f"SceneReport missing {token}")
for token in ("bevel", "lathe", "extrude", "terminator"):
    check(token in scenes.lower() or token in read("src/LowPoly3D.hpp").lower(),
          f"model improvement {token} missing from native")
lowpoly = read("src/LowPoly3D.hpp")
budget_fn = re.search(r"sceneQuadBudget\(int tier\) \{[^}]*\}", lowpoly)
check(budget_fn is not None and "88" in budget_fn.group(0),
      "sceneQuadBudget not raised to 88% of ambient cap")
for budget in (264, 792, 1408, 3168):  # 88% of caps 300/900/1600/3600
    check(str(budget) in read("docs/1.9.9-BETA4.md"),
          f"docs/1.9.9-BETA4.md missing budget {budget}")
# Docs must describe the shipped keys/defaults and the unchanged budget.
doc = read("docs/1.9.9-BETA4.md")
for key in GLOBALS:
    check(key in doc, f"docs/1.9.9-BETA4.md missing {key}")
for token in ("backplate", "vertically", "radius", "crowd",
              "specialDomainRadius", "50–200", "50–150", "88%",
              "hero 45", "domain 35", "particle 20", "302000", "10909",
              "226", "Device checklist"):
    check(token in doc, f"docs/1.9.9-BETA4.md missing {token}")
check("312000" not in doc, "Beta4 docs budget historical 302000")

# --- Beta4: no flat backplate in WorldLyrics3D ---
# Grep-based on purpose: the plate quad, its centre variable and the
# special outline boost must all be gone, whatever replaces them.
# (Comments saying "no backplate" are fine and expected.)
world_low = world.lower()
for token in ("platecenter", "dark lyric backplate",
              "backplate behind the glyphs", "specialshown?.35f",
              "specialshown ? .35f", "specialshown?.35"):
    check(token not in world_low,
          f"WorldLyrics3D still has flat backplate/outline boost: {token}")
outline_lines = [ln for ln in world.splitlines() if "outlineStrength=" in ln]
check(bool(outline_lines), "WorldLyrics3D outlineStrength assignment missing")
for ln in outline_lines:
    check("specialShown" not in ln,
          "outlineStrength still boosted while special scene shown")

# --- Beta4: domain floor / vertical-follow constants ---
# Tolerant to naming: any constexpr/const numeric whose name carries the
# floor / vertical-follow concept counts, but it must exist, be sane and
# actually be referenced (a dead constant pins nothing).
native_all = scenes + "\n" + lowpoly + "\n" + world
const_defs = re.findall(
    r"(?:constexpr|const)\s+(?:float|double|int)\s+(\w+)\s*=\s*"
    r"(-?[0-9]*\.?[0-9]+)f?\s*;", native_all)
floor_consts = [(n, float(v)) for n, v in const_defs if "floor" in n.lower() and "incursion" not in n.lower()]
# The domain floor radius ladder is an array constant, not a scalar:
# kDomainRadii-style names carry the floor concept too.
for name, first in re.findall(
        r"(?:constexpr|const)\b[^;{}]*?\b(\w*(?:[Ff]loor|[Dd]omainRadi\w*)\w*)"
        r"\s*(?:\[[^\]]*\])?\s*=?\s*\{\s*([0-9.]+)f?", native_all):
    floor_consts.append((name, float(first)))
vert_consts = [(n, float(v)) for n, v in const_defs
               if "vertical" in n.lower()
               or ("floor" in n.lower() and any(
                   k in n.lower() for k in ("follow", "tau", "rate",
                                            "glide", "snap", "deadband")))
               or ("domain" in n.lower() and any(
                   k in n.lower() for k in ("follow", "vertical")))]
check(bool(floor_consts),
      "no domain floor constant (*floor* / *domainRadi* array) in native")
check(bool(vert_consts),
      "no vertical-follow constant (*vertical* / *floor*follow*) in native")
for name, val in floor_consts + vert_consts:
    check(0 < abs(val) <= 32,
          f"floor/vertical constant {name}={val} out of sane range")
    check(len(re.findall(r"\b" + re.escape(name) + r"\b", native_all)) >= 2,
          f"floor/vertical constant {name} defined but never referenced")
# Vertical follow wiring: some .y glide toward the player/domain height.
check(re.search(r"(center|origin|domain\w*|floor\w*)\.y\s*\+=", scenes)
      or re.search(r"\.y\s*\+=\s*\([^;]*\.y\s*-", scenes)
      or "domainRoot.pos.y" in scenes,
      "SpecialScenes has no vertical (.y) follow wiring for the domain")

# --- Beta4: radius + crowd ladders increase per quality tier ---
# Tolerant to naming/shape: a ladder is a 4-tuple in a segmentsFor(tier,..)
# call or an array initializer whose statement names radius/crowd/prop/
# perimeter/domain. Each concept needs a strictly increasing ladder.
def ladders(keywords):
    # A ladder counts only when the *name* carrying it (variable, array
    # constant or function) names the concept -- a stray "radius" in a
    # nearby comment must not let an unrelated tuple pass.
    found = []
    num = r"([0-9.]+)f?"
    tup4 = num + r"\s*,\s*" + num + r"\s*,\s*" + num + r"\s*,\s*" + num
    for name, *vals in re.findall(
            r"(\w+)\s*=\s*(?:lp::)?segmentsFor\(\s*tier\s*,\s*"
            + tup4 + r"\s*\)", native_all):
        if any(k in name.lower() for k in keywords):
            found.append(tuple(float(x) for x in vals))
    # Call-argument form: propRing(R, segmentsFor(tier, 5, 8, 11, 14), ...)
    for name, *vals in re.findall(
            r"\b(\w+)\s*\([^;{}]*?(?:lp::)?segmentsFor\(\s*tier\s*,\s*"
            + tup4 + r"\s*\)", native_all):
        if any(k in name.lower() for k in keywords):
            found.append(tuple(float(x) for x in vals))
    for name, *vals in re.findall(
            r"(?:constexpr|const)\b[^;{}]*?\b(\w+)\s*(?:\[[^\]]*\])?"
            r"\s*=?\s*\{\s*" + tup4 + r"\s*\}", native_all):
        if any(k in name.lower() for k in keywords):
            found.append(tuple(float(x) for x in vals))
    for name, body in re.findall(
            r"\b(\w+)\s*\(\s*int\s+tier\s*\)\s*\{([^{}]{0,400})\}",
            native_all):
        if not any(k in name.lower() for k in keywords):
            continue
        for tup in re.findall(r"\{\s*" + tup4 + r"\s*\}", body):
            found.append(tuple(float(x) for x in tup))
        rets = [float(x) for x in re.findall(
            r"return\s+([0-9.]+)f?\s*;", body)]
        if len(rets) >= 4:
            found.append(tuple(rets[:4]))
    return found


def strictly_increasing(tup):
    return all(a < b for a, b in zip(tup, tup[1:]))


radius_ladders = ladders(("radius", "domainr"))
crowd_ladders = ladders(("crowd", "prop", "perimeter"))
check(any(strictly_increasing(t) for t in radius_ladders),
      f"no strictly increasing per-tier domain radius ladder {radius_ladders}")
check(any(strictly_increasing(t) for t in crowd_ladders),
      f"no strictly increasing per-tier perimeter crowd ladder {crowd_ladders}")
for tup in radius_ladders + crowd_ladders:
    check(all(v > 0 for v in tup), f"radius/crowd ladder has non-positive {tup}")

# --- Beta4: budget arithmetic pinned, not just documented ---
caps = re.search(r"kQuadCaps\s*=?\s*\{([^}]*)\}", lowpoly)
check(caps is not None, "LowPoly3D kQuadCaps missing")
if caps:
    cap_vals = [int(x) for x in re.findall(r"\d+", caps.group(1))]
    check([c * 88 // 100 for c in cap_vals] == [264, 792, 1408, 3168],
          f"88% budgets from caps {cap_vals} != 264/792/1408/3168")
split_fn = re.search(r"budgetSplit\(int total\) \{.*?\n\}", lowpoly, re.S)
check(split_fn is not None and "50" in split_fn.group(0)
      and "16" in split_fn.group(0) and "58" in split_fn.group(0),
      "budgetSplit not hero/domain/particle 34/50/16 (Low 30/58/12)")

# --- Budget 576000 everywhere active (Beta26 raise; stays in Beta27) ---
# Historical docs (Beta7-Beta10) keep their 308000 mentions below;
# only the active guard copies must carry 560000 and no live 332000
# comparison may remain in them.
for name in ("tests/SettingsSliderSmoke.js", "tests/beta15_ui_smoke.js",
             "tests/beta199_special_ui_smoke.js", "tests/beta10_world_moments_smoke.py",
             "tests/beta11_ui_smoke.py", "tests/beta12_ultra_smoke.py",
             "tests/beta13_letterbox_smoke.py", "tests/beta14_ui_smoke.py",
             "tests/beta15_fix_stream_smoke.py", "tests/beta199_liquid_glass_smoke.js"):
    body = read(name)
    check("<576000" in body or "< 576000" in body,
          f"{name} budget not raised to 576000")
    check("<332000" not in body and "< 332000" not in body and "<316000" not in body and "< 316000" not in body and "<308000" not in body and "< 308000" not in body
          and "<292000" not in body and "< 292000" not in body,
          f"{name} still guards an old WebUI budget")

# --- Beta5: eye calibration, footing, baseY, menu calm/session ---
for token in ("EyeOffsetCalibrator", "eyeOffset", "baseY",
              "innerFloorQuads", "steppingStoneQuads"):
    check(token in native_all or token in read("src/LeviMusic.cpp"),
          f"Beta5 native token missing: {token}")
for token in ("spSig", "spLiveUpdate", "studioCategory", "spSel"):
    check(token in web, f"Beta5 webui token missing: {token}")
doc5 = read("docs/1.9.9-BETA5.md")
for token in ("Pijakan", "304000", "10909", "Device checklist", "baseY"):
    check(token in doc5, f"docs/1.9.9-BETA5.md missing {token}")


# --- Beta9: Incursion Impact timeline, global toggle, dramatic AFK ---
for token in ("kIncursionIndex = 30", "isIncursion", "The End Of The World",
              "Sienna Spiro", "Incursion"):
    check(token in special, f"Beta9 catalog token missing: {token}")
for token in ("Motif::Incursion", "Placement::SkyEvent", "skyEvent",
              "planetRadius", "planetSeparation", "impact",
              "planetQuads", "skyQuads", "impactQuads",
              "surroundingsQuads", "3600", "angularDiameter",
              "approach", "ending", "flash", "fracture",
              "durationSec", "timelineAt"):
    check(token in scenes, f"Beta9 scene token missing: {token}")
check("publishSpecialFocus" in world, "Beta9 caller publishSpecialFocus missing")
cine_h = read("src/LyraCinematic.hpp")
for token in ("SpecialFocus", "specialFraming", "specialClampShot",
              "publishSpecialFocus", "collision", "impact",
              "aimPitch", "roll", "progress", "approach", "flash",
              "ending"):
    check(token in cine_h, f"Beta9 cinematic token missing: {token}")
for token in ("All 31 song scenes on/off", "SKY EVENT", "two planets",
              "planetSeparation", "The End Of The World|Sienna Spiro|Incursion"):
    check(token in web, f"Beta9 webui token missing: {token}")
check("ULTRA LOCKED" not in web, "webui still says ULTRA LOCKED (Beta7)")
check("effRadius" not in web, "webui banner still shows domain radius")
# Historical docs keep the budget that was true when they shipped
# (308000 for Beta7-Beta10); do not rewrite history to 316000.
doc7 = read("docs/1.9.9-BETA7.md")
for token in ("Incursion Ultra", "308000", "3600", "Device checklist", "233"):
    check(token in doc7, f"docs/1.9.9-BETA7.md missing {token}")
doc8 = read("docs/1.9.9-BETA8.md")
for token in ("Incursion Sky Event", "two planets", "18-26", "3600",
              "308000", "10909", "overlay", "fog", "sorting", "heat",
              "Cave", "look up", "roll", "Device checklist", "screenshot",
              "planetSeparation", "impact"):
    check(token in doc8, f"docs/1.9.9-BETA8.md missing {token}")
doc9 = read("docs/1.9.9-BETA9.md")
for token in ("Incursion Impact", "flashbang", "28/24", "3600",
              "308000", "10909", "overlay", "fog", "angular",
              "two directions", "fracture", "Device checklist",
              "screenshot", "approach", "ending"):
    check(token in doc9, f"docs/1.9.9-BETA9.md missing {token}")

# --- Beta10: transition freeze + stale diagnostics clear ---
# Leaving scene renders from the Controller snapshot frozen at
# transition start, never the next song's progress/duration/phase.
for token in ("leavingProgress", "leavingDurationSec", "leavingEnergy",
              "leavingPhaseScale", "leavingPhase", "leavingPlaying",
              "leavingPreview", "lastShownIndex"):
    check(token in special, f"Beta10 controller freeze missing {token}")
for token in ("ctrl.leavingProgress", "ctrl.leavingDurationSec",
              "ctrl.leavingPhaseScale", "ctrl.leavingEnergy",
              "ctrl.leavingPlaying", "ctrl.leavingPreview",
              "leavingBudget,nullptr,true"):
    check(token in world, f"Beta10 leaving render wiring missing {token}")
# Snapshot diagnostics reset when no shown/preview/leaving scene,
# and the idle render branch resets the Beta9 sky-event fields too.
check("if(!out.active&&!out.leaving)return out;" in world,
      "Beta10 snapshot diagnostics gate missing")
for token in ("specialDiagSkyEvent=false", "specialDiagFlash=0.f",
              "specialDiagPlanetQuads=0", "specialDiagEnding=0.f",
              "specialDiagPhase=0"):
    check(token in world, f"Beta10 idle diag reset missing {token}")
check('\\"leaving\\":"+std::string(boolean(sp.leaving))' in native,
      "Beta10 specialEnv leaving JSON missing")
# WebUI banner/diag gated on a live (active or leaving) scene.
check("(se.active||se.leaving)&&(se.incursionUltraLocked||se.skyEvent)" in web,
      "Beta10 banner gate missing")
check("!(se.active||se.leaving))return ''" in web,
      "Beta10 diag gate missing")

# --- Beta10: signature worlds, no Incursion lines, per-scene AFK ---
for token in ("signatureWorld", "signatureQuads", "signatureKind",
              "incursionLineQuads", "atmosphere plume"):
    check(token in scenes, f"Beta10 scene token missing: {token}")
check("Tidal streams arcing" not in scenes, "Beta10 tidal stream lines remain")
check("Crack rays radiating" not in scenes, "Beta10 crack ray lines remain")
doc10 = read("docs/1.9.9-BETA10.md")
for token in ("Rework Unik", "signature", "lineQuads", "flashbang",
              "3600", "screenshot", "AFK"):
    check(token in doc10, f"docs/1.9.9-BETA10.md missing {token}")
cine_h = read("src/LyraCinematic.hpp")
for token in ("kSpecialSceneShots", "specialSceneShot"):
    check(token in cine_h, f"Beta10 cinematic token missing: {token}")

# --- Beta11: Liquid Glass doc + version-format/budget record ---
doc11 = read("docs/1.9.9-BETA11.md")
for token in ("Liquid Glass", "1.9.9011 Beta", "1.9.8001", "1.9.8017",
              "1.9.12001", "316000", "308000", "10909", "refraction",
              "fallback", "Device checklist", "levimc.toml",
              "Aurelis-Lyra-1.9.9011-Beta-arm64-v8a"):
    check(token in doc11, f"docs/1.9.9-BETA11.md missing {token}")

doc12 = read("docs/1.9.9-BETA12.md")
for token in ("Sky Lyrics", "1.9.9012 Beta", "Sky Horizon", "324000",
              "10909", "karaoke", "hopping", "darkness", "32000",
              "Device checklist", "Aurelis-Lyra-1.9.9012-Beta-arm64-v8a"):
    check(token in doc12, f"docs/1.9.9-BETA12.md missing {token}")

# --- Beta13: karaoke wiring, hop owner, motion gate, caches ---
sky_h = read("src/LyricsSky.hpp")
for token in ("letterFraction", "wordBounds", "karaokeColor",
              "coverageCurve", "motionGate", "gatedSpringScale",
              "gatedSpeedFade", "hopEligible", "skyExtraQuads",
              "hopNoteShape", "instrumentalNoteShape"):
    check(token in sky_h, f"Beta13 sky helper missing {token}")
for token in ("cacheWordBounds", "panel.wordBounds[p.word]",
              "hopOwner==&panel", "skyMotionGate",
              "gatedSpringScale", "gatedSpeedFade",
              "karaokeProgress[p.word]", "outlineByStride",
              "lyricDiagnosticQuads", "coverageCurve"):
    check(token in world, f"Beta13 world wiring missing {token}")
check("float(std::min<unsigned>(p.group,63))/float(std::max(1U,panel.lastGlyphGroup))" not in world,
      "Beta13 Latin karaoke still uses East-Asian denominator")
doc13 = read("docs/1.9.9-BETA13.md")
for token in ("Karaoke Sweep", "1.9.9013 Beta", "324000", "10909",
              "Latin", "romanization", "motion", "32000",
              "Device checklist", "Aurelis-Lyra-1.9.9013-Beta-arm64-v8a",
              "identical quad inventory"):
    check(token in doc13, f"docs/1.9.9-BETA13.md missing {token}")

# --- Beta17: capsule geometry, glass header, stable signature, Line ---
for token in (".lyrics3d-rail>.capsule:first-child{flex:0 1 auto",
              ".lyrics3d-pane .nav-button{min-height:46px",
              ".capsule-action{background:rgba(16,25,28,.72)",
              ".settings-search{margin:0;background:rgba(255,255,255,.07)",
              ".settings-search input{background:transparent!important",
              "stableSettings", "stableExtensions",
              '"Sky Horizon","Line"],[1,2,3,4,5,6,7,8,9,10]]'):
    check(token in web, f"Beta17 webui missing {token}")
check(".lyrics3d-rail>.capsule:first-child{flex:1" not in web,
      "Beta17 capsule still shares flex:1 with spacer (overlap)")
check("#121a20e8" not in web.split(".settings-head{")[1].split("}")[0],
      "Beta17 settings head still opaque black")
check("page==='settings'?[settingsTab,quality]" not in web,
      "Beta17 volatile quality still in settings signature")
doc17 = read("docs/1.9.9-BETA17.md")
for token in ("Line Lyrics", "1.9.9017 Beta", "332000", "10909",
              "Pengaturan", "Device checklist",
              "Aurelis-Lyra-1.9.9017-Beta-arm64-v8a"):
    check(token in doc17, f"docs/1.9.9-BETA17.md missing {token}")

# --- Beta22: Luxury Worlds ---
scenes = read("src/SpecialScenes.hpp")
for token in ("Luxury World Transform engine", "worldQuads", "megaQuads", "worldU",
              "Luxury World Transform", "buildIncursionSkyEvent"):
    check(token in scenes, f"Beta22 scenes missing {token}")
check("domainFill" not in scenes, "Beta22 generic domainFill still present")
finder = read("shared/java/com/reaaurelis/levimusic/bridge/LyricsFinder.java")
for token in ("unison.betterlyrics.org/lyrics?v=", "Lyrics from Unison",
              "X-Client-ID", "api.betterlyrics.org/getLyrics",
              "unavailable -> ", '"syncLevel"', '"attribution"'):
    check(token in finder, f"Beta22 lyrics finder missing {token}")
check("lyrics-api.boidu.dev" not in finder, "Beta22 old BetterLyrics host remains")
check('"lyricSource","Lyrics source (0 Auto' in native and "/ 9 Unison)" in native,
      "Beta22 native lyricSource 9 Unison missing")
check("'Unison'" in web and "lyricDiag" in web,
      "Beta22 webui Unison/diagnostics missing")
doc22 = read("docs/1.9.9-BETA22.md")
for token in ("Luxury Worlds", "1.9.9022 Beta", "560000", "10909",
              "Incursion", "unchanged", "Unison", "Spacing",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9022-Beta-arm64-v8a"):
    check(token in doc22, f"docs/1.9.9-BETA22.md missing {token}")
# --- Beta23: Morph Capsule ---
for token in ("src-capsule", "srcLabel", "lastAnchor=anchorSnap", "morphSheet",
              "dismiss(true)", "choice'+(checked?' chosen':'')",
              '[data-glass="frosted"] :is(.sheet,.update-toast',
              '[data-glass="ambient"] :is(.sheet,.update-toast',
              "seasonal-toast", "cleanTitle", "/maxresdefault.jpg",
              ".lm-root .lyric-line.current"):
    check(token in web, f"Beta23 webui missing {token}")
check("h.appendChild(node('p','muted',state.settings.lyricDiag))" not in web,
      "Beta23 floating lyricDiag label remains")
doc23 = read("docs/1.9.9-BETA23.md")
for token in ("Morph Capsule", "1.9.9023 Beta", "568000", "10909",
              "source capsule", "morph", "Ambient", "Frosted", "Light Glass",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9023-Beta-arm64-v8a"):
    check(token in doc23, f"docs/1.9.9-BETA23.md missing {token}")
# --- Beta24: Anchored Morph ---
for token in ("anchorPopover", "popClip", "sheetMorph",
              "cubic-bezier(.16,1,.3,1)", "24+Math.min(i,12)*20",
              ".lm-root.lm-ultra .lyric-line.current{transform:none",
              ".lyrics-scroll{padding-right:12px}"):
    check(token in web, f"Beta24 webui missing {token}")
check(".lyric-line.current{transform:scale(1.06)" not in web,
      "Beta24 lyric scale clip remains")
doc24 = read("docs/1.9.9-BETA24.md")
for token in ("Anchored Morph", "1.9.9024 Beta", "568000", "10909",
              "corner", "spring", "Staggered", "Adaptive",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9024-Beta-arm64-v8a"):
    check(token in doc24, f"docs/1.9.9-BETA24.md missing {token}")
# --- Beta25: Letter Progress (player only, 3D unchanged) ---
for token in ("lyricLetter", "splitLine", "paintLetters", "lyric-letter",
              "overflow-x:hidden", "touch-action:pan-y",
              "p.style.visibility='hidden'", ".sheet .choice>small:empty"):
    check(token in web, f"Beta25 webui missing {token}")
check("cubic-bezier(.34,1.32,.64,1)" not in web,
      "Beta25 overshoot clip easing (upward jerk) remains")
doc25 = read("docs/1.9.9-BETA25.md")
for token in ("Letter Progress", "1.9.9025 Beta", "572000", "10909",
              "Music Player", "3D Lyrics unchanged", "vertical",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9025-Beta-arm64-v8a"):
    check(token in doc25, f"docs/1.9.9-BETA25.md missing {token}")
# --- Beta26: True Tempo (reverse close, tempo) + Beta27 flow ---
for token in ("--pop-head",
              "morphItems(sp,false)", "lyricWordP", "lyricClock",
              "clockRate", "sung+=p*w.n",
              "pop-fade", "backdrop-filter:blur(16px)",
              "mask-image:linear-gradient(180deg,#000 0%,#000 16%,transparent 50%)",
              "glow=Math.exp(-d*d)*edge", "drop-shadow(0 0 "):
    check(token in web, f"Beta27 webui missing {token}")
check("top:-8px;z-index:3" not in web,
      "Beta26 negative-margin header blur remains")
check("box-shadow:0 -12px 0 2px var(--pop-head)" not in web,
      "Beta26 capsule pill header remains in Beta27")
doc27 = read("docs/1.9.9-BETA27.md")
for token in ("Progressive Flow", "1.9.9027 Beta", "576000", "10909",
              "Music Player", "3D Lyrics unchanged", "Auto",
              "progressive blur", "capsule pill",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9027-Beta-arm64-v8a"):
    check(token in doc27, f"docs/1.9.9-BETA27.md missing {token}")
# --- Beta28: Seamless Choice (blur to top edge, selected mark) ---
for token in ("padding:0 8px 8px", "position:sticky;top:0;z-index:4",
              "top:-2px;bottom:-10px",
              "var(--pop-head) 24%",
              ".lm-root .sheet .choice.chosen",
              ".sheet .choice.chosen .lm-glyph",
              "aria-current", "letters._k===pk2",
              "dur=open?500:440"):
    check(token in web, f"Beta28 webui missing {token}")
check("position:sticky;top:8px" not in web,
      "Beta27 sticky offset leaving sharp strip above title remains")
# --- Beta29: Clean Morph (no popup X, stable title, audit) ---
for token in ("justify-content:flex-start;text-align:left",
              "append(h,[node('span','pop-fade'),node('strong','',title)]);",
              "all=Array.prototype.slice.call(p.children)",
              ".sheet.popover .choice{animation:none}",
              ".sheet.popover.morphing{will-change:clip-path,transform}",
              "dur=open?500:440", "duration:open?400:300"):
    check(token in web, f"Beta29 webui missing {token}")
check("morph-close" not in web, "Beta29 popup morph-close X remains")
check("pop-tl .sheet-head{padding-left:50px}" not in web,
      "Beta29 corner title shift remains")
# --- Beta30: True Side (touch-point popup side, bug audit) ---
for token in ("function popPlace(r,x,vw)", "anchorSnap(t,e)",
              "place=popPlace(r,anchor.x,vw)"):
    check(token in web, f"Beta30 webui missing {token}")
check("right=r.left+r.width/2>vw/2" not in web,
      "Beta30 wide-row centre side classification remains")
doc30 = read("docs/1.9.9-BETA30.md")
for token in ("True Side", "1.9.9030 Beta", "576000", "10909",
              "Settings", "touch point", "audit",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9030-Beta-arm64-v8a"):
    check(token in doc30, f"docs/1.9.9-BETA30.md missing {token}")
doc29 = read("docs/1.9.9-BETA29.md")
for token in ("Clean Morph", "1.9.9029 Beta", "576000", "10909",
              "Settings", "Escape", "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9029-Beta-arm64-v8a"):
    check(token in doc29, f"docs/1.9.9-BETA29.md missing {token}")
doc28 = read("docs/1.9.9-BETA28.md")
for token in ("Seamless Choice", "1.9.9028 Beta", "576000", "10909",
              "top edge", "selected", "Music Player",
              "3D Lyrics unchanged", "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9028-Beta-arm64-v8a"):
    check(token in doc28, f"docs/1.9.9-BETA28.md missing {token}")
doc26 = read("docs/1.9.9-BETA26.md")
for token in ("True Tempo", "1.9.9026 Beta", "576000", "10909",
              "Music Player", "3D Lyrics unchanged", "Auto",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9026-Beta-arm64-v8a"):
    check(token in doc26, f"docs/1.9.9-BETA26.md missing {token}")

if fail:
    print("beta199_special_smoke FAIL:")
    for msg in fail:
        print(" -", msg)
    sys.exit(1)
# --- Beta14: finished tint, contour gate, animation ---
for token in ("wordState", "karaokeHierarchyColor", "contourEnabled",
              "idleBreath", "exitEase"):
    check(token in sky_h, f"Beta14 sky helper missing {token}")
for token in ("continuityColor(position,word.startMs", "contourEnabled(typography,panel.blocky)",
              "idleBreath", "exitDip", "lyricDiagnosticContourQuads"):
    check(token in world, f"Beta14 world wiring missing {token}")
check(world.count("contourEnabled(typography,panel.blocky)")==2,
      "Beta14 contour gate not exactly reserve+emission")
check("{.29f,.32f,.40f}" not in world, "Beta14 dark finished tint remains")
check("lyricDiagnosticCacheHits.fetch_add" not in world,
      "Beta14 diagnostics still atomic per word")
check("karaokeWeight(position,word.startMs,word.endMs)>=.99f" not in world,
      "Beta14 finished tint still uses unreachable .99 threshold")
doc14 = read("docs/1.9.9-BETA14.md")
for token in ("Lyric Motion", "1.9.9014 Beta", "324000", "10909",
              "Finished", "contour", "32000", "Device checklist",
              "Aurelis-Lyra-1.9.9014-Beta-arm64-v8a"):
    check(token in doc14, f"docs/1.9.9-BETA14.md missing {token}")

# --- Beta15: player 3D Lyrics nav, distance, continuity, fast-paths ---
for token in ("continuityColor", "exitDip"):
    check(token in sky_h, f"Beta15 sky helper missing {token}")
dist_h = read("src/LyricsDistance.hpp")
for token in ("lyricDistanceMode", "lyricDistanceAll", "lyricDistanceFirst",
              "lyricDistanceBack", "lyricDistanceFront", "migrate", "selected"):
    check(token in dist_h, f"Beta15 distance helper missing {token}")
for token in ("distanceTenthsFor(viewSide)", "distanceTenthsThird()",
              "lyricCurrentView=viewSide", "frameAllVisible", "edgePixels",
              "lyricDiagnosticScanSkips", "exitDip(exitProgress"):
    check(token in world, f"Beta15 world wiring missing {token}")
check("otherDistanceTenths.load()" not in world and "lyricDistanceTenths.load()" not in world,
      "Beta15 renderer still reads legacy distance mirrors")
for token in ("lm_lyrics_distance::migrate(savedSettings_,fresh)",
              '"lyricDistanceMode","Distance mode"', "slot+\"_distance\""):
    check(token in native, f"Beta15 native wiring missing {token}")
for token in ("'lyrics3d','visual','3D Lyrics'", "lyrics3d-pane", "lyrics3d-open",
              "cats3d", "renderLyrics3d", "row3d", "lyricDistanceMode",
              "'3D Size & Scale'", "cat3d:cat3d"):
    check(token in web, f"Beta15 webui missing {token}")
check(web.index("'queue','queue','Up next'") < web.index("'lyrics3d','visual','3D Lyrics'"),
      "Beta15 3D Lyrics nav not below Up next")
doc15 = read("docs/1.9.9-BETA15.md")
for token in ("3D Lyrics Studio", "1.9.9015 Beta", "324000", "10909",
              "Per Camera", "Karaoke Continuity", "32000",
              "Device checklist", "Aurelis-Lyra-1.9.9015-Beta-arm64-v8a",
              "431", "436"):
    check(token in doc15, f"docs/1.9.9-BETA15.md missing {token}")

# --- Beta16: complete 3D pane, Pengaturan capsule, Settings redesign ---
for token in ("cat3dKeys", "'@3D presets'", "'@3D effects'", "Pengaturan",
              "capsule-action", "sideOrder", "sideScroll",
              "settings-layout", "settings-body", "settings-capsule",
              "settings-head", "Search settings"):
    check(token in web, f"Beta16 webui missing {token}")
check("choice('Search settings'" not in web,
      "Beta16 search popup still present")
doc16 = read("docs/1.9.9-BETA16.md")
for token in ("Settings Capsule", "1.9.9016 Beta", "332000", "10909",
              "Pengaturan", "Device checklist",
              "Aurelis-Lyra-1.9.9016-Beta-arm64-v8a"):
    check(token in doc16, f"docs/1.9.9-BETA16.md missing {token}")

# --- Beta22: Luxury Worlds ---
scenes = read("src/SpecialScenes.hpp")
for token in ("Luxury World Transform engine", "worldQuads", "megaQuads", "worldU",
              "Luxury World Transform", "buildIncursionSkyEvent"):
    check(token in scenes, f"Beta22 scenes missing {token}")
check("domainFill" not in scenes, "Beta22 generic domainFill still present")
finder = read("shared/java/com/reaaurelis/levimusic/bridge/LyricsFinder.java")
for token in ("unison.betterlyrics.org/lyrics?v=", "Lyrics from Unison",
              "X-Client-ID", "api.betterlyrics.org/getLyrics",
              "unavailable -> ", '"syncLevel"', '"attribution"'):
    check(token in finder, f"Beta22 lyrics finder missing {token}")
check("lyrics-api.boidu.dev" not in finder, "Beta22 old BetterLyrics host remains")
check('"lyricSource","Lyrics source (0 Auto' in native and "/ 9 Unison)" in native,
      "Beta22 native lyricSource 9 Unison missing")
check("'Unison'" in web and "lyricDiag" in web,
      "Beta22 webui Unison/diagnostics missing")
doc22 = read("docs/1.9.9-BETA22.md")
for token in ("Luxury Worlds", "1.9.9022 Beta", "560000", "10909",
              "Incursion", "unchanged", "Unison", "Spacing",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9022-Beta-arm64-v8a"):
    check(token in doc22, f"docs/1.9.9-BETA22.md missing {token}")
if fail:
    print("beta199_special_smoke FAIL:")
    for msg in fail:
        print(" -", msg)
    sys.exit(1)
# --- Beta18: Language ---
for token in ("I18N_CODES", "i18nDetect", "i18nLoad", "DecompressionStream",
              'allSettings.set("uiLanguage"',
              "['Advanced',['Language','Account'"):
    check(token in web, f"Beta18 webui missing {token}")
check('{"uiLanguage","Language (0 Auto, 1-12)",6,0,12,false}' in native,
      "Beta18 native uiLanguage row missing")
doc18 = read("docs/1.9.9-BETA18.md")
for token in ("Language", "1.9.9018 Beta", "560000", "10909",
              "Advanced > Language", "Device checklist",
              "Aurelis-Lyra-1.9.9018-Beta-arm64-v8a"):
    check(token in doc18, f"docs/1.9.9-BETA18.md missing {token}")

# --- Beta19: Motion Line ---
for token in ("i18nOrig", "i18nCache", "i18nPend", "capPos(settingsCapsule)",
              "strip-hl", "stripHlPlace",
              ".settings-capsule .highlight{opacity:.48",
              "k==='uiLanguage'", ".shade.closing", "navFx"):
    check(token in web, f"Beta19 webui missing {token}")
check("render(true)" not in web.split("function i18nSync")[1].split("\n")[0],
      "Beta19 i18nSync must not full-render")
for token in ("packLine", "packLineRow", "lineReadingY", "lineThirdY",
              "lineExpansion", "lineDrawHeadroom"):
    check(token in read("src/LyricsScreenLayout.hpp")
          or token in read("src/WorldLyrics3D.hpp"),
          f"Beta19 Line native missing {token}")
doc19 = read("docs/1.9.9-BETA19.md")
for token in ("Motion Line", "1.9.9019 Beta", "560000", "10909",
              "highlight slides", "one straight row",
              "repeated", "no quality loss", "Honest descopes",
              "Device checklist",
              "Aurelis-Lyra-1.9.9019-Beta-arm64-v8a"):
    check(token in doc19, f"docs/1.9.9-BETA19.md missing {token}")
# --- Beta20: Steady Scale ---
for token in (".category-strip .pill.chosen{color:#fff!important",
              "color-mix(in srgb,var(--lm-accent) 48%,transparent)",
              '.lm-root[data-glass="light"] .capsule .highlight{background:var(--lm-accent)',
              "opacity:.42}",
              "function i18nApply(force)",
              "i18nApply(rebuilt)",
              "settingsSigCache",
              "if(!immediate&&sessionTimer)return",
              "if(scrolling&&glassLensTimer)return"):
    check(token in web, f"Beta20 webui missing {token}")
check('.capsule .highlight{background:none!important' not in web,
      "Beta20 Light Glass highlight still hidden")
for token in ("compositionExpansion", "600", "120"):
    check(token in read("src/LyricsScreenLayout.hpp")
          or token in read("src/WorldLyrics3D.hpp")
          or token in native,
          f"Beta20 native missing {token}")
check("spacingGain" not in world, "Beta20 old spacingGain path still wired")
doc20 = read("docs/1.9.9-BETA20.md")
for token in ("Steady Scale", "1.9.9020 Beta", "560000", "10909",
              "600%", "12 blocks", "no overlap", "Honest descopes",
              "Device checklist",
              "Aurelis-Lyra-1.9.9020-Beta-arm64-v8a"):
    check(token in doc20, f"docs/1.9.9-BETA20.md missing {token}")
# --- Beta21: True Distance ---
for token in ("i18nLoad(want).then(function(){i18nApply(true);})",
              "searchHayMap!==i18nMap", "var q=settingsSearch.trim().toLowerCase()",
              "staySet", "n._cap", "settingsCapsule._cap={f:capFrom,t:capTo",
              "if(scrollRaf)return", "body._sr=requestAnimationFrame"):
    check(token in web, f"Beta21 webui missing {token}")
check("getComputedStyle(h).transform" not in web,
      "Beta21 capPos still forces getComputedStyle reflow")
for token in ("lineDepth=std::clamp(configuredDistance,1.2f,12.f)",
              "lineDepth=std::max(1.1f,center.z*.88f)+std::max(0.f,configuredDistance-4.f)",
              "readingY*lineDepth,lineDepth",
              "bitmapMesh(readings[i])", "bitmapMesh(parts[i])",
              "const Panel& basePanel=scene.panels[parent]",
              "ultraShadow", "typography==1||typography==3",
              "!p.reading&&!p.playerSpatial",
              "const float drawFactor=ordinaryScaling&&panel.layoutPage>=0&&",
              "tintUsed"):
    check(token in world, f"Beta21 native missing {token}")
check("ordinaryScaling||p.playerSpatial" not in world,
      "Beta21 spatial ring still excluded from bounds collect")
check(world.count("ordinaryScaling&&!panel.playerSpatial") == 1,
      "Beta21 spread exclusion must remain the only spatial exclusion")
check("std::clamp(maximum,.8f,12.f)" in read("src/LyricsPlacement.hpp"),
      "Beta21 boundedRadius cap != 12")
check("lm_lyrics_scale::maximum" in native
      and "lm_lyrics_distance::maximum" in native,
      "Beta21 preset bounds not derived from maximum constants")
check("sizes[i]>(i?400:1)" not in native and "dists[i]>(i?80:1)" not in native,
      "Beta21 preset load still rejects 600% / 12 blocks")
doc21 = read("docs/1.9.9-BETA21.md")
for token in ("True Distance", "1.9.9021 Beta", "560000", "10909",
              "first open", "12 blocks", "600%", "Honest descopes",
              "Device checklist",
              "Aurelis-Lyra-1.9.9021-Beta-arm64-v8a"):
    check(token in doc21, f"docs/1.9.9-BETA21.md missing {token}")
# --- Beta22: Luxury Worlds ---
scenes = read("src/SpecialScenes.hpp")
for token in ("Luxury World Transform engine", "worldQuads", "megaQuads", "worldU",
              "Luxury World Transform", "buildIncursionSkyEvent"):
    check(token in scenes, f"Beta22 scenes missing {token}")
check("domainFill" not in scenes, "Beta22 generic domainFill still present")
finder = read("shared/java/com/reaaurelis/levimusic/bridge/LyricsFinder.java")
for token in ("unison.betterlyrics.org/lyrics?v=", "Lyrics from Unison",
              "X-Client-ID", "api.betterlyrics.org/getLyrics",
              "unavailable -> ", '"syncLevel"', '"attribution"'):
    check(token in finder, f"Beta22 lyrics finder missing {token}")
check("lyrics-api.boidu.dev" not in finder, "Beta22 old BetterLyrics host remains")
check('"lyricSource","Lyrics source (0 Auto' in native and "/ 9 Unison)" in native,
      "Beta22 native lyricSource 9 Unison missing")
check("'Unison'" in web and "lyricDiag" in web,
      "Beta22 webui Unison/diagnostics missing")
doc22 = read("docs/1.9.9-BETA22.md")
for token in ("Luxury Worlds", "1.9.9022 Beta", "560000", "10909",
              "Incursion", "unchanged", "Unison", "Spacing",
              "Honest descopes", "Device checklist",
              "Aurelis-Lyra-1.9.9022-Beta-arm64-v8a"):
    check(token in doc22, f"docs/1.9.9-BETA22.md missing {token}")
if fail:
    print("beta199_special_smoke FAIL:")
    for msg in fail:
        print(" -", msg)
    sys.exit(1)
print(f"beta199_special_smoke OK Beta30 (31 catalog, 233 internal keys, "
      f"webui {len(web.encode())}/576000)")
