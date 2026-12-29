#!/usr/bin/env python3
"""1.9.10 Beta3 Felt Beat guards.

Ana's Beta2 device test: camera beat had no effect in first person,
third-person back or front. Pins both fixes (felt caps, envelope
fallback feeding the beat), Audio settings placement synced by key
in Modern + Classic, and Cinematic/Incursion unchanged tokens.
Behavioral magnitude coverage: tests/gameplay_beat_smoke.cpp.
"""
import pathlib

root = pathlib.Path(__file__).resolve().parent.parent


def read(p):
    return (root / p).read_text(encoding="utf-8", errors="ignore")


fail = []


def check(cond, msg):
    if not cond:
        fail.append(msg)


check(read("BETA_ITERATION").strip() == "3", "BETA_ITERATION != 3")
beat = read("src/GameplayBeat.hpp")
for token in ("kMaxRollDeg=.80f", "kMaxPitchDeg=.28f",
              "Ana could not feel it on device"):
    check(token in beat, f"GameplayBeat felt token missing: {token}")
check("kMaxRollDeg=.15f" not in beat, "Beta2 imperceptible cap back")

cine = read("src/LyraCinematic.cpp")
for token in ("envelopeBeatSerial", "publishEnvelopeBeat",
              "envFresh?envelopeBeatSerial.load():frame.serial",
              "test.stage!=0||test.studio||forceThird.load()"):
    check(token in cine, f"LyraCinematic envelope token missing: {token}")

native = read("src/LeviMusic.cpp")
for token in ('{"cineGameplayBeat","Gameplay camera beat",4,0,1,true}',
              '{"cineGameplayBeatStrength","Gameplay beat strength (%)",4,0,100,false}',
              '{"cineGameplayBeat","Gameplay camera beat",22,0,1,true}',
              "publishEnvelopeBeat(lm_world3d::beatPulseSerial.load()",
              'row.page==4&&std::string_view(row.key).starts_with("cineGameplayBeat")'):
    check(token in native, f"LeviMusic Audio beat token missing: {token}")

web = read("webui/index.html")
for token in ("['Camera beat','Camera sway to the beat in first and third person. Cinematic AFK is unchanged.',['cineGameplayBeat','cineGameplayBeatStrength','cineGameplayBeatReduced']]",
              "['Audio',['Playback','Equalizer','Audio effects','Camera beat','Resonance Engine']]",
              '"cineBeatSway","cineGameplayBeat","cineGameplayBeatStrength","cineGameplayBeatReduced"',
              "(k==='cineEnabled'||k==='cineGameplayBeat')"):
    check(token in web, f"WebUI Audio beat token missing: {token}")
check(len(web.encode("utf-8")) < 580000, "webui over 580000 budget")

doc = read("docs/1.9.10-BETA3.md")
for token in ("Felt Beat", "1.9.10003 Beta", "578336", "580000",
              "10910", "Device checklist", "Incursion is unchanged",
              "Aurelis-Lyra-1.9.10003-Beta-arm64-v8a",
              "Settings > Audio > Camera beat"):
    check(token in doc, f"docs/1.9.10-BETA3.md missing {token}")

if fail:
    print("beta1910_felt_beat_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print(f"beta1910_felt_beat_smoke OK Beta3 (webui {len(web.encode())}/580000)")
