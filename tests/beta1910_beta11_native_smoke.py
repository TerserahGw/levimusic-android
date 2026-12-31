#!/usr/bin/env python3
"""1.9.10 Beta11 native scope guards (tokens/wiring).

Behavioural coverage: tests/beta1910_beta11_native_smoke.cpp and
tests/beta1910_discord_presence_smoke.cpp. This file pins the
LeviMusic.cpp wiring that host tests cannot reach: settings
coalescing flush/retry, preview scrub command + whitelists,
snapshot segment revisions, HUD sweep span use, and the keybind
ordinary-reset whitelist rows.
"""
import pathlib

root = pathlib.Path(__file__).resolve().parent.parent


def read(p):
    return (root / p).read_text(encoding="utf-8", errors="ignore")


fail = []


def check(cond, msg):
    if not cond:
        fail.append(msg)


native = read("src/LeviMusic.cpp")
world = read("src/WorldLyrics3D.hpp")
scenes = read("src/SpecialScenes.hpp")
controller = read("src/SpecialEnvironment.hpp")
discord = read("src/DiscordPresence.hpp")
timing = read("src/WordTiming.hpp")
reset = read("src/SettingsReset.hpp")

# 1. Settings coalescing: synchronous shutdown flush + retry.
for token in ("bool writeSettingsLocked()", "void flushSettingsNow()",
              "settingsFlushRetryMs_", "flushSettingsNow();"):
    check(token in native, f"settings flush token missing: {token}")
disable = native[native.index("bool disable(){"):
                 native.index("bool unload()")]
check("flushSettingsNow();" in disable,
      "disable() must flush coalesced settings synchronously")
check(disable.index("lyricWorker_.join()") <
      disable.index("flushSettingsNow();"),
      "flush must run after workers join")
flush_due = native[native.index("void flushSettingsIfDue()"):]
flush_due = flush_due[:flush_due.index("void paint()")]
check("settingsFlushAtMs_=nowMs+settingsFlushRetryMs_" in flush_due,
      "write failure must schedule a retry, not clear the deadline")
# Serialization unchanged (byte-identical final file).
check("for(const auto& [key,value]:savedSettings_)file<<key<<'='<<value<<'\\n';"
      in native, "settings serialization changed")

# 2. Discord conservative classification wiring.
for token in ("enum class ErrorClass", "classifyError",
              "transientError", "transientEpisode",
              "transientDetailText", "retry_after",
              "ErrorClass::Definitive"):
    check(token in discord, f"discord classification missing: {token}")

# 3. Preview scrub wiring + transition state.
check(native.count('cmd.action!="specialPreviewProgress"') == 3,
      "specialPreviewProgress must be whitelisted in all 3 filters")
for token in ('action=="specialPreviewProgress"',
              "specialSetPreviewProgress(index,float(pct)/100.f)"):
    check(token in native, f"scrub command missing: {token}")
for token in ("specialSetPreviewProgress", "previewPct",
              "previewEnergyForProgress", "leavingPreviewVerse"):
    check(token in world, f"world preview wiring missing: {token}")
for token in ("setPreviewProgress", "previewProgress",
              "leavingPreviewVerse"):
    check(token in controller, f"controller scrub missing: {token}")
for token in ("previewEnergyForProgress", "phaseSmoothStepTau",
              "wasPreview", "std::swap(variantKind, variantPrevKind)"):
    check(token in scenes, f"scene transition fix missing: {token}")
# Incursion preview stays the .5 impact moment.
check("previewOrdinary?previewProg:.5f" in world,
      "Incursion preview progress must stay .5")

# 4. HUD continuous sweep (Capsule branch untouched by the span).
for token in ("sweepSpan", "SweepPartial", "wordSweepFraction",
              "accentedVowel"):
    check(token in timing, f"word timing missing: {token}")
check("lm_timing::sweepSpan(item.line" in native,
      "HUD must draw from the continuous sweep span")
check("drawSweep(1.f,0)" in native and "drawSweep(wordBlend,old.size())"
      in native, "Progressive/Smooth HUD must use continuous alpha")

# 5. Snapshot segment revisions + cache.
for token in ("SnapshotSegment", "TrackSegmentCache", "snapshotSegMu_",
              '\\"rev\\":', '\\"revs\\":{\\"tracks\\":',
              '\\"queue\\":', '\\"playlists\\":', '\\"lyrics\\":',
              '\\"settings\\":'):
    check(token in native, f"snapshot revision token missing: {token}")

# 6. Keybind ordinary-reset whitelist.
for token in ('{"keybindToast","false"}', '{"keybindTestMode","false"}'):
    check(token in reset, f"reset whitelist missing: {token}")

if fail:
    print("beta1910_beta11_native_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print("beta1910_beta11_native_smoke OK")
