#!/usr/bin/env python3
"""Beta16 search-crash guard: pollSuggestions JNI use-after-free.

Beta15 deleted the JNI local ref `arr` (suggestions JSONArray)
after reading the first hint, then reused the freed ref in the
hintJson rebuild block -> crash on typing/search (suggest
debounce; Java always returns a JSONArray).

This guard asserts, inside the pollSuggestions block:
- DeleteLocalRef(arr) occurs exactly once,
- that delete is AFTER hintJson_=safe (and after the rebuild),
- no DeleteLocalRef(arr) occurs before the rebuild,
- the length exception is cleared.
It also proves the same check FAILS on the Beta15 source
(git show 86d041f:src/LeviMusic.cpp) when that commit is present.
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
fails = []


def check(cond, msg):
    if not cond:
        fails.append(msg)


def poll_block(src):
    anchor = src.find('embedded.call("pollSuggestions"')
    if anchor < 0:
        return ""
    end = src.find("env->DeleteLocalRef(root);", anchor)
    if end < 0:
        return ""
    return src[anchor:end]


def block_problems(src):
    """Return list of use-after-free problems in the poll block."""
    block = poll_block(src)
    if not block:
        return ["pollSuggestions block not found"]
    problems = []
    deletes = [i for i in range(len(block))
               if block.startswith("DeleteLocalRef(arr)", i)]
    hint = block.find("hintJson_=safe")
    rebuild = block.find('std::string safe="["')
    if hint < 0:
        problems.append("hintJson_=safe not found in poll block")
    if rebuild < 0:
        problems.append("hintJson rebuild not found in poll block")
    if len(deletes) != 1:
        problems.append(
            f"DeleteLocalRef(arr) occurs {len(deletes)}x, want exactly 1")
    if deletes and hint >= 0 and deletes[0] < hint:
        problems.append(
            "DeleteLocalRef(arr) before hintJson_=safe (use-after-free)")
    if deletes and rebuild >= 0 and deletes[0] < rebuild:
        problems.append(
            "DeleteLocalRef(arr) before hintJson rebuild (use-after-free)")
    if 'clearException(env,"suggestion length")' not in block:
        problems.append("suggestion length exception not cleared")
    return problems


src = (ROOT / "src/LeviMusic.cpp").read_text(encoding="utf-8")
for problem in block_problems(src):
    fails.append("current source: " + problem)

# Prove FAIL on Beta15 source fixture.
try:
    beta15 = subprocess.run(
        ["git", "show", "86d041f:src/LeviMusic.cpp"],
        cwd=ROOT, capture_output=True, text=True, timeout=30)
    if beta15.returncode == 0 and beta15.stdout:
        problems = block_problems(beta15.stdout)
        check(bool(problems),
              "Beta15 fixture unexpectedly passes (guard is blind)")
        print("Beta15 fixture correctly FAILS:", "; ".join(problems))
    else:
        print("Beta15 fixture unavailable (git show failed); skipped")
except Exception as exc:  # git missing etc: do not break CI
    print(f"Beta15 fixture unavailable ({exc}); skipped")

# WebUI row-malformed hardening (audit fold-in).
web = (ROOT / "webui/index.html").read_text(encoding="utf-8")
check(web.count("t&&typeof t.id==='string'&&!t.id.startsWith('browse:')")
      >= 2, "rows()/search() some() typeof id guard missing")
check("typeof t.kind==='string'&&t.kind?t.kind.charAt(0)" in web,
      "row() kind charAt typeof guard missing")
check("(t.kind?t.kind.charAt(0)" not in web,
      "unguarded kind charAt remains")
check("list.some(function(t){return !t.id.startsWith('browse:');})"
      not in web, "unguarded rows() some() remains")
check("(state.tracks||[]).some(function(t){return !t.id.startsWith"
      not in web, "unguarded search() some() remains")
check("homeSig=sig;rebuilt=true" not in web,
      "homeSig still set before dispatch")
dispatch = web.find("else if(page==='search')search();")
check(dispatch >= 0 and web.find("homeSig=sig;", dispatch) > dispatch,
      "homeSig not set after search() dispatch")
check("catch(e){homeSig='';sessionRestoring=false;showStatus(hasGoodSnap"
      in web, "poll catch does not reset homeSig/sessionRestoring")
check(len(web.encode()) < 612000, "webui over 612000 budget")
# Fixture: malformed rows must not throw through the guard predicate.
try:
    fixture = subprocess.run(
        ["node", "-e",
         "var list=[null,{}, {id:123}, {id:null}, {kind:7},"
         " {id:'browse:MPRE1',kind:'album'}, {id:'abc',kind:'song'}];"
         "var some=list.some(function(t){return t&&typeof t.id==='string'"
         "&&!t.id.startsWith('browse:');});"
         "if(some!==true)throw new Error('some');"
         "var onlyBad=[null,{}, {id:123}];"
         "if(onlyBad.some(function(t){return t&&typeof t.id==='string'"
         "&&!t.id.startsWith('browse:');})!==false)throw new Error('bad');"
         "[{kind:7},{kind:null},{}, {kind:'album'}].forEach(function(t){"
         "var k=(typeof t.kind==='string'&&t.kind"
         "?t.kind.charAt(0).toUpperCase()+t.kind.slice(1):'x');});"
         "console.log('malformed fixture ok');"],
        capture_output=True, text=True, timeout=30)
    check(fixture.returncode == 0
          and "malformed fixture ok" in fixture.stdout,
          "malformed-row node fixture failed: " + fixture.stderr.strip())
except Exception as exc:
    print(f"node fixture unavailable ({exc}); token checks only")

# Metadata Stable candidate (current-version guards).
check((ROOT / "BETA_ITERATION").read_text().strip() == "0",
      "BETA_ITERATION != 0 (stable)")
manifest = json.loads((ROOT / "manifest.json").read_text())
levimod = json.loads((ROOT / "levimod.json").read_text())
check(manifest["version"] == "1.9.10", "manifest != 1.9.10")
check(levimod["version"] == "1.9.10", "levimod != 1.9.10")
check("Aurelis-Lyra-1.9.10-arm64-v8a.levipack"
      in levimod["release_assets"]["labels"], "levipack label filename")
check(any("Stable" in v
          for v in levimod["release_assets"]["labels"].values()),
      "label not Stable")
check("Cari Aman" in levimod["changelog"]
      and "docs/1.9.10-BETA16.md" in levimod["changelog"],
      "changelog missing Beta16")
check('version = "1.9.10"' in (ROOT / "metadata/levimc.toml").read_text(),
      "levimc.toml != target stable 1.9.10")
check("1.9.10 Stable candidate" in (ROOT / "metadata/levimc.toml").read_text(),
      "levimc.toml display comment not Stable candidate")
check('kMarkerVersion = "1.9.10"'
      in (ROOT / "src/DiscordPresence.hpp").read_text(),
      "Discord marker version != 1.9.10")
check((ROOT / "docs/1.9.10-BETA16.md").exists(),
      "docs/1.9.10-BETA16.md missing")
check('Beta16 "Cari Aman" (1.9.10016 Beta)'
      in (ROOT / "README.md").read_text(), "README missing Beta16 entry")

if fails:
    print("beta1910_beta16_search_crash_smoke FAIL")
    for msg in fails:
        print(" -", msg)
    sys.exit(1)
print("beta1910_beta16_search_crash_smoke OK")
