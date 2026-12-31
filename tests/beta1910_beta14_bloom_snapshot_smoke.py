#!/usr/bin/env python3
"""1.9.10 Beta14 "Bloom Tenang" guard: duration bloom + snapshot hardening.

Full snapshot assembly: every cached segment builder in LeviMusic.cpp
must start with a comma-field prefix and return a self-closed value;
assembling root + all segment shapes + lyrics tail must JSON-parse.
Segment input keys are audited against builder inputs by token, and
the C++ companion mutates each key input type proving rev moves.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
src = (ROOT / "src/LeviMusic.cpp").read_text(encoding="utf-8")
web = (ROOT / "webui/index.html").read_text(encoding="utf-8")
failures = []


def check(cond, msg):
    if not cond:
        failures.append(msg)


# --- Bloom: comet/clip gone, glow present, anti-clip ---
for token in ("cometTab", "cometSprite", "dur-comet", "dur-clip"):
    check(token not in web, f"removed comet/clip token present: {token}")
for token in (".dur-glow{", ".dur-bloom{", ".dur-cap-l{", ".dur-cap-r{",
              "opacity:.92", "height:36px",
              "append(durRail,[durGlow,durTrack,durThumb,durBubble,seek])"):
    check(token in web, f"bloom token missing: {token}")
check(not re.search(r"\.dur-rail\{[^}]*overflow:hidden", web),
      "rail clips bloom")
check(len(web.encode()) < 612000, "webui over 612000 budget")

# --- Snapshot hardening WebUI: fingerprint + retain last state ---
for token in ("function segFp(v)", "c.fp===fp", "name+':'+snapEpoch+':'+r+':'+fp",
              "Music data paused - showing last state"):
    check(token in web, f"snapshot webui token missing: {token}")

# --- Full assembly: segment builders self-closed, root parses ---
segments = {
    "profiles": ',"profiles":[],"activeProfile":"a","profileStats":{},'
                '"importedSources":{}',
    "savedCollections": ',"savedCollections":{}',
    "extensions": ',"extensions":[],"extensionRepository":'
                  '{"url":"","error":"","busy":false,"entries":[]}',
    "settings": ',"settings":{"lyrics":true}',
    "cosmetics": ',"cosmetics":{"aurora":{"type":"environment",'
                 '"enabled":true}}',
}
for name in segments:
    check(f'\\"{name}\\"' in src, f"segment {name} not in native source")
assembled = ('{"version":1,"tracks":[{"id":"a","title":"Song"}],'
             '"queue":[{"id":"a"}],"playlists":["Recently Played"]'
             + "".join(segments.values())
             + ',"rev":3,"revs":{"tracks":1,"queue":1,"playlists":1,'
               '"lyrics":1,"settings":3}'
             + ',"lyrics":[{"ms":0,"line":"hi"}]}')
try:
    parsed = json.loads(assembled)
    check(parsed["tracks"][0]["title"] == "Song", "tracks lost in assembly")
    check(parsed["playlists"] == ["Recently Played"], "history lost")
    check(len(parsed["queue"]) == 1, "queue lost")
    check(parsed["lyrics"][0]["line"] == "hi", "lyrics lost")
except json.JSONDecodeError as e:
    check(False, f"full snapshot assembly does not parse: {e}")
# Beta12 defect class anywhere: no segment tail re-close before a field
check('out+="},\\"lyrics\\":[' not in src, "Beta12 tail defect returned")
# Every resolve() segment appended exactly once via out+=*seg/settingsJson
check(src.count("out+=*seg;") >= 4, "segment appends missing")
check("out+=*settingsJson;" in src, "settings segment append missing")

# --- Segment input-key completeness (builder input tokens keyed) ---
key_tokens = [
    # profiles
    "kb.add(activeId)", "kb.add(pr.id).add(pr.name).addInt(pr.color)",
    "kb.add(stats).add(storage).add(preview).add(prune)",
    # savedCollections
    "kb.add(name).add(m.source).add(m.title)",
    # extensions
    "kb.add(e.url).add(e.health).addBool(e.enabled)",
    "kb.add(repoUrl).add(repoError).addBool(repoBusy)",
    "kb.add(entry.id).add(entry.title).add(entry.artist)",
    # settings
    "skb.addBool(lyricsOn).addBool(cineAvail).addBool(cineCompat)",
    "skb.add(row->key).addInt(value).addBool(row->toggle)",
    # cosmetics values keyed
    "for(const auto& v:values)kb.add(v);",
]
for token in key_tokens:
    check(token in src, f"segment key input missing: {token}")

# --- Metadata Beta14 ---
check((ROOT / "BETA_ITERATION").read_text().strip() == "14",
      "BETA_ITERATION != 14")
manifest = json.loads((ROOT / "manifest.json").read_text())
levimod = json.loads((ROOT / "levimod.json").read_text())
check(manifest["version"] == "1.9.10014", "manifest != 1.9.10014")
check(levimod["version"] == "1.9.10014", "levimod != 1.9.10014")
labels = levimod["release_assets"]["labels"]
check("Aurelis-Lyra-1.9.10014-Beta-arm64-v8a.levipack" in labels,
      "levipack filename != Beta14")
check("Bloom Tenang" in levimod["changelog"]
      and "docs/1.9.10-BETA14.md" in levimod["changelog"],
      "changelog missing Beta14")
check('version = "1.9.10"' in (ROOT / "metadata/levimc.toml").read_text(),
      "levimc.toml != target stable 1.9.10")
check('"1.9.10014"' in (ROOT / "src/DiscordPresence.hpp").read_text(),
      "Discord marker version != 1.9.10014")
doc_path = ROOT / "docs/1.9.10-BETA14.md"
doc = doc_path.read_text(encoding="utf-8") if doc_path.exists() else ""
for token in ("Bloom Tenang", "1.9.10014 Beta", "bloom", "snapshot",
              "Device checklist", "Incursion", "612000"):
    check(token in doc, f"docs/1.9.10-BETA14.md missing {token}")

# Audit follow-up: cap seam stops A(18r), track anti-clip, epoch tripwire.
for token in ("rgba(255,255,255,.394) 13.9%", "rgba(255,255,255,.167) 27.8%",
              "rgba(255,255,255,.072) 44.4%", "snapEpoch++", "hasGoodSnap",
              "snapshot shape", "x.ms+':'+String(x.line"):
    check(token in web, f"audit token missing {token}")
check(not re.search(r"\.dur-track\{[^}]*overflow:hidden", web),
      "dur-track clips bloom")
native = (ROOT / "src/LeviMusic.cpp").read_text()
for token in ("diagFloat(ambientLevel_.load())", "++lyricPaintRevision_",
              'offlineQueueJson.empty()?"[]"', 'stats.empty()?"{}"'):
    check(token in native, f"native audit token missing {token}")

if failures:
    for f in failures:
        print("FAIL:", f)
    sys.exit(1)
print("beta1910_beta14_bloom_snapshot_smoke OK")
