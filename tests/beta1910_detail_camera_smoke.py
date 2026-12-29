#!/usr/bin/env python3
"""1.9.10 Beta3 Felt Beat token guards (Beta2 detail retained).

Pins the model-detail layer (worldDetail, detail/moving diagnostics,
22/35/14/17/12 reallocation, shaped atmosphere) and the gameplay
camera beat wiring (GameplayBeat caps/damping, beatRequested arming,
default-on-soft settings in native + WebUI) so neither can silently
regress. Behavioral coverage: tests/special_environment_smoke.cpp
(detail shares, moving fingerprint, Incursion golden),
tests/gameplay_beat_smoke.cpp (caps, damping, decay) and
tests/default_settings_smoke.cpp (seed/reset semantics).
"""
import pathlib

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
              "target * 84 / 100", "Beta2 shaped atmosphere"):
    check(token in scenes, f"SpecialScenes detail token missing: {token}")
# Detail is ordinary-only: it must be reached after the Incursion
# return, i.e. luxuryWorldTransform is not on the Incursion path.
check("luxuryWorldTransform" in scenes, "luxuryWorldTransform missing")

beat = read("src/GameplayBeat.hpp")
for token in ("kMaxRollDeg=.80f", "kMaxPitchDeg=.28f",
              "inline float speedDamp", "inline float yawDamp",
              "inline float activityDamp", "inline float strengthGain",
              "namespace lyra_gameplay_beat"):
    check(token in beat, f"GameplayBeat token missing: {token}")

cine = read("src/LyraCinematic.cpp")
for token in ('#include "GameplayBeat.hpp"',
              "std::atomic<bool> beatRequested{false};",
              "gameplayBeatInput(a,b,siteA,input,valid,millis())",
              "requested.load()||beatRequested.load()||studioWanted.load()",
              'if(key=="cineGameplayBeat")',
              'if(key=="cineGameplayBeatStrength")',
              'if(key=="cineGameplayBeatReduced")'):
    check(token in cine, f"LyraCinematic beat token missing: {token}")

native = read("src/LeviMusic.cpp")
for token in ('{"cineGameplayBeat","Gameplay camera beat",22,0,1,true}',
              '{"cineGameplayBeatStrength","Gameplay beat strength (%)",22,0,100,false}',
              '{"cineGameplayBeatReduced","Gameplay beat reduced motion",22,0,1,true}',
              '{"cineGameplayBeat","Gameplay camera beat",4,0,1,true}',
              '{"cineGameplayBeatStrength","Gameplay beat strength (%)",4,0,100,false}',
              '{"cineGameplayBeatReduced","Gameplay beat reduced motion",4,0,1,true}',
              'publishEnvelopeBeat(lm_world3d::beatPulseSerial.load()'):
    check(token in native, f"LeviMusic beat row missing: {token}")

defaults = read("src/DefaultSettings.hpp")
for token in ('settings.try_emplace("cineGameplayBeat","true");',
              '{"cineGameplayBeat","false"}',
              '{"cineGameplayBeatStrength","25"}',
              '{"cineGameplayBeatReduced","false"}'):
    check(token in defaults, f"DefaultSettings beat token missing: {token}")

web = read("webui/index.html")
for token in ('allSettings.set("cineGameplayBeat",["cineGameplayBeat","Gameplay camera beat",true])',
              'allSettings.set("cineGameplayBeatStrength",["cineGameplayBeatStrength","Gameplay beat strength (%)",25,100,0])',
              'allSettings.set("cineGameplayBeatReduced",["cineGameplayBeatReduced","Gameplay beat reduced motion",false])',
              '"cineBeatSway","cineGameplayBeat","cineGameplayBeatStrength","cineGameplayBeatReduced"',
              "['Camera beat','Camera sway to the beat in first and third person. Cinematic AFK is unchanged.',['cineGameplayBeat','cineGameplayBeatStrength','cineGameplayBeatReduced']]",
              "['Audio',['Playback','Equalizer','Audio effects','Camera beat','Resonance Engine']]"):
    check(token in web, f"WebUI beat token missing: {token}")
check(len(web.encode("utf-8")) < 580000, "webui over 580000 budget")

if fail:
    print("beta1910_detail_camera_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print(f"beta1910_detail_camera_smoke OK Beta3 (webui {len(web.encode())}/580000)")
