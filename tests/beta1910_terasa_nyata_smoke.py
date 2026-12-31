#!/usr/bin/env python3
"""Beta10 'Terasa Nyata' (1.9.10012 Beta) headline guards."""
import pathlib, sys
root = pathlib.Path(__file__).resolve().parent.parent
def read(p): return (root / p).read_text(encoding="utf-8", errors="ignore")
fails = []
def check(cond, msg):
    if not cond: fails.append(msg)

check(read("BETA_ITERATION").strip() == "14", "BETA_ITERATION != 13")
check('"version": "1.9.10014"' in read("manifest.json"), "manifest version")
check('"version": "1.9.10014"' in read("levimod.json"), "levimod version")
check('version = "1.9.10"' in read("metadata/levimc.toml"), "levimc target stays 1.9.10")
check((root / "docs/1.9.10-BETA10.md").exists(), "docs/1.9.10-BETA10.md missing")

wt = read("src/WordTiming.hpp")
check("sweepSpan" in wt and "letterSingWeight" in wt, "HUD sweep helper")  # Beta11 continuous alpha
lm = read("src/LeviMusic.cpp")
check("sweepSpan(item.line" in lm, "HUD sweep wired")
check("karaokeStyle==2&&shown" in lm and "drawSweep(1.f,0)" in lm, "Progressive sweep")
check("settingsFlushAtMs_" in lm and "flushSettingsIfDue" in lm, "settings coalescing")
check("fadeCue_.winBegin" in lm, "fadeCue window guard")
check('displayValue=value==1?"Listening":"Playing"' in lm, "Classic Discord labels")
w3 = read("src/WorldLyrics3D.hpp")
check("advancedMode==7||advancedMode==4||advancedMode==3" in w3, "3D reading measured row Front/Stack/Arc")
check("readingOccurrence" in w3, "Scatter/Orbit reading de-overlap")
dc = read("src/DiscordPresence.hpp")
check("1.9.10014" in dc, "discord marker version bumped")
web = read("webui/index.html")
check(len(web.encode()) < 612000, f"webui {len(web.encode())}/612000")

if fails:
    print("beta1910_terasa_nyata_smoke FAIL:", "; ".join(fails)); sys.exit(1)
print("beta1910_terasa_nyata_smoke OK (webui %d/612000)" % len(web.encode()))
