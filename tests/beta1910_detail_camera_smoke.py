#!/usr/bin/env python3
"""1.9.10 Beta5: Beta2 model detail retained, gameplay beat removed.

Pins the model-detail layer (worldDetail, detail/moving diagnostics,
22/35/14/17/12 reallocation, shaped atmosphere) and asserts the
Beta2/Beta3 gameplay camera beat is absent everywhere: no
GameplayBeat header, no beat arming/envelope publish in the
cinematic layer, no native/WebUI settings rows, and the retired
keys survive only in the DefaultSettings purge list.
Behavioral coverage: tests/special_environment_smoke.cpp (detail
shares, moving fingerprint, Incursion golden),
tests/default_settings_smoke.cpp (purge/seed semantics) and
tests/beta1910_seamless_worlds_smoke.py (Beta4 identity + bugs).
"""
import pathlib
import re

root = pathlib.Path(__file__).resolve().parent.parent


def read(p):
    return (root / p).read_text(encoding="utf-8", errors="ignore")


fail = []


def check(cond, msg):
    if not cond:
        fail.append(msg)


scenes = read("src/SpecialScenes.hpp")
for token in ("void worldDetail(int index, const WorldFrame& w, int target)",
              "worldDetail(index, w, detailTarget)",
              "sky 22 / mega 35 /",
              "detail 14 / ground 17 / atmosphere 12 (Low 30/32/12/14/12)",
              "int detailQuads = 0;", "int movingQuads = 0;",
              "report.detailQuads = c.detailQuads;",
              "report.movingQuads = c.movingQuads;",
              "Beta2 shaped atmosphere"):
    check(token in scenes, f"SpecialScenes detail token missing: {token}")
check("luxuryWorldTransform" in scenes, "luxuryWorldTransform missing")

# Gameplay camera beat: files deleted, tokens absent.
for gone in ("src/GameplayBeat.hpp", "tests/gameplay_beat_smoke.cpp",
             "tests/beta1910_felt_beat_smoke.py"):
    check(not (root / gone).exists(), f"{gone} must stay deleted (Beta4)")

beat_tokens = ("cineGameplayBeat", "GameplayBeat", "beatRequested",
               "envelopeBeat", "publishEnvelopeBeat",
               "gameplayBeatInput", "Camera beat")
for path in sorted((root / "src").glob("*")) + [root / "webui/index.html"]:
    if not path.is_file():
        continue
    body = path.read_text(encoding="utf-8", errors="ignore")
    for token in beat_tokens:
        if token in body:
            # Only the purge list in DefaultSettings.hpp may keep the
            # retired key strings (cineGameplayBeat*).
            allowed = (
                (path.name == "DefaultSettings.hpp"
                 and token in ("cineGameplayBeat", "GameplayBeat"))
                or (token == "GameplayBeat"
                    and body.count("GameplayBeat")
                    == body.count("purgeGameplayBeat")
                    + body.count("isGameplayBeatKey")))
            check(allowed,
                  f"{path.relative_to(root)} still contains {token}")

defaults = read("src/DefaultSettings.hpp")
for token in ("purgeGameplayBeat", "isGameplayBeatKey"):
    check(token in defaults, f"DefaultSettings purge token missing: {token}")
profile = defaults.split("cameraProfile", 1)[1].split("};", 1)[0]
check(profile.count('{"cine') == 73, "cameraProfile != 73 rows")

native = read("src/LeviMusic.cpp")
check("lm_defaults::purgeGameplayBeat(savedSettings_)" in native,
      "load() does not purge retired beat keys before seed")
check(native.count("lm_defaults::isGameplayBeatKey(k)") == 3,
      "backup export/import (v1+v2) must skip retired beat keys")
check(len(re.findall(r'\{"cine\w+",', native)) == 73,
      "native cine rows != 73")

web = read("webui/index.html")
check(len(re.findall(r'allSettings\.set\("cine', web)) == 73,
      "WebUI cine rows != 73")
check("['Audio',['Playback','Equalizer','Audio effects','Resonance Engine']]" in web,
      "Audio section must not carry Discord or Camera beat group")
check("['Advanced',['Language','Account','Discord Rich Presence',"
      "'Engine & connection','Keybinds']]" in web,
      "Advanced section must carry Discord group")
check(len(web.encode("utf-8")) < 592000, "webui over 592000 budget")

if fail:
    print("beta1910_detail_camera_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print(f"beta1910_detail_camera_smoke OK Beta6 "
      f"(webui {len(web.encode())}/592000)")
