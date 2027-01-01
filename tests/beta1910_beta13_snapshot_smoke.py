#!/usr/bin/env python3
"""1.9.10 Beta13 "Snapshot Pulih" regression guard.

Beta12 shipped a malformed snapshot JSON: the cosmetics segment
builder self-closed its object (return o+"}") while the snapshot
tail still appended the Beta11 closing brace before "lyrics".
Root closed early, trailing ]} made WebUI JSON.parse throw on
every poll, so search/history/queue all rendered empty.

This guard assembles the snapshot tail exactly as the source
writes it (cosmetics segment + lyrics tail) and JSON-parses the
result, so the "segment correct, assembly wrong" class is caught.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
src = (ROOT / "src/LeviMusic.cpp").read_text(encoding="utf-8")
failures = []


def check(cond, msg):
    if not cond:
        failures.append(msg)


# The exact Beta12 defect must not return.
check('out+="},\\"lyrics\\":[";' not in src,
      "snapshot tail re-closes cosmetics before lyrics (Beta12 bug)")
check('out+=",\\"lyrics\\":[";' in src,
      "snapshot tail missing plain ,\"lyrics\":[ append")

# Assemble root + self-closed cosmetics segment + extracted tail
# literal + lyrics body + root close, then parse as WebUI does.
m = re.search(r'out\+="((?:[^"\\]|\\.)*lyrics(?:[^"\\]|\\.)*)";', src)
check(m is not None, "lyrics tail append not found in source")
if m:
    tail = m.group(1).encode().decode("unicode_escape")
    assembled = (
        '{"version":1,"tracks":[{"id":"a","title":"Song"}],'
        '"queue":[{"id":"a"}],"playlists":["Recently Played"]'
        ',"cosmetics":{"aurora":{"type":"environment","enabled":true}}'
        + tail
        + '{"ms":0,"line":"hi"}]}'
    )
    try:
        parsed = json.loads(assembled)
    except json.JSONDecodeError as e:
        parsed = None
        check(False, f"assembled snapshot JSON does not parse: {e}")
    if parsed is not None:
        check(parsed["tracks"][0]["title"] == "Song", "tracks lost")
        check(len(parsed["queue"]) == 1, "queue lost")
        check(parsed["playlists"] == ["Recently Played"], "history lost")
        check(parsed["lyrics"][0]["line"] == "hi", "lyrics lost")
        check(parsed["cosmetics"]["aurora"]["enabled"] is True,
              "cosmetics lost")

# Metadata Beta13.
check((ROOT / "BETA_ITERATION").read_text().strip() == "17",
      "BETA_ITERATION != 17")
manifest = json.loads((ROOT / "manifest.json").read_text())
levimod = json.loads((ROOT / "levimod.json").read_text())
check(manifest["version"] == "1.9.10017", "manifest != 1.9.10017")
check(levimod["version"] == "1.9.10017", "levimod != 1.9.10017")
labels = levimod["release_assets"]["labels"]
check("Aurelis-Lyra-1.9.10017-Beta-arm64-v8a.levipack" in labels,
      "levipack filename != Beta14")
check(any("Beta17" in v for v in labels.values()), "label not Beta17")
check("Snapshot Pulih" in levimod["changelog"]
      and "docs/1.9.10-BETA13.md" in levimod["changelog"],
      "changelog missing Beta13")
check('version = "1.9.10"' in (ROOT / "metadata/levimc.toml").read_text(),
      "levimc.toml != target stable 1.9.10")
doc_path = ROOT / "docs/1.9.10-BETA13.md"
doc = doc_path.read_text(encoding="utf-8") if doc_path.exists() else ""
for token in ("Snapshot Pulih", "1.9.10013 Beta", "JSON.parse",
              "search", "history", "queue", "Device checklist",
              "Incursion"):
    check(token in doc, f"docs/1.9.10-BETA13.md missing {token}")

if failures:
    for f in failures:
        print("FAIL:", f)
    sys.exit(1)
print("beta1910_beta13_snapshot_smoke OK")
