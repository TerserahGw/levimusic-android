#!/usr/bin/env python3
"""1.9.10 Beta5 guards (Beta4 Seamless Worlds retained).

Headline: gameplay camera beat removed entirely (absence is also
pinned by beta1910_detail_camera_smoke.py); Cinematic AFK beat
unchanged (LyraCinematic back to Beta1 form). Special polish
tokens, Library/Search/Queue/karaoke/popup bug-fix tokens, and
extract-and-run JS checks for grapheme clusters, joining scripts,
share-code round-trip and Search back-stack logic.
Behavioral native coverage: tests/special_environment_smoke.cpp
(azimuth/phase/cycle/compact/Incursion golden) and
tests/default_settings_smoke.cpp (purge/counts).
"""
import json
import pathlib
import subprocess

root = pathlib.Path(__file__).resolve().parent.parent


def read(p):
    return (root / p).read_text(encoding="utf-8", errors="ignore")


fail = []


def check(cond, msg):
    if not cond:
        fail.append(msg)


# Identity.
check(read("BETA_ITERATION").strip() == "0", "BETA_ITERATION != 0 (stable)")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == "1.9.10", "manifest != 1.9.10009")
check(levimod["version"] == "1.9.10", "levimod != 1.9.10009")
check("Aurelis-Lyra-1.9.10-arm64-v8a.levipack"
      in levimod["release_assets"]["labels"], "levipack filename")
check('version = "1.9.10"' in read("metadata/levimc.toml"),
      "levimc.toml must stay at target stable 1.9.10")
check("1.9.10 Stable candidate" in read("metadata/levimc.toml"),
      "levimc.toml display comment not updated")
doc6 = read("docs/1.9.10-BETA6.md")
for token in ("Discord Bridge Fix", "1.9.10006 Beta", "592000", "10910",
              "Aurelis-Lyra-1.9.10006-Beta-arm64-v8a",
              "Settings > Advanced", "InMemoryDexClassLoader",
              "Device checklist"):
    check(token in doc6, f"docs/1.9.10-BETA6.md missing {token}")
doc7 = read("docs/1.9.10-BETA7.md")
for token in ("Discord Launch Safety", "1.9.10007 Beta", "592000", "10910",
              "Aurelis-Lyra-1.9.10007-Beta-arm64-v8a",
              "black screen", "kLaunchDeferMs", "crash",
              "Device checklist"):
    check(token in doc7, f"docs/1.9.10-BETA7.md missing {token}")
doc5 = read("docs/1.9.10-BETA5.md")
for token in ("Discord Presence", "1.9.10005 Beta", "592000", "10910",
              "Aurelis-Lyra-1.9.10005-Beta-arm64-v8a",
              "default OFF", "Device checklist",
              "licence caveat", "Public/CI"):
    check(token in doc5, f"docs/1.9.10-BETA5.md missing {token}")
doc = read("docs/1.9.10-BETA4.md")
for token in ("Seamless Worlds", "1.9.10004 Beta", "584000", "10910",
              "Aurelis-Lyra-1.9.10004-Beta-arm64-v8a",
              "gameplay camera beat removed",
              "Cinematic AFK beat is unchanged exactly",
              "polarBearing", "chorus01", "cycleFade01",
              "Device checklist"):
    check(token in doc, f"docs/1.9.10-BETA4.md missing {token}")
for old in ("docs/1.9.10-BETA2.md", "docs/1.9.10-BETA3.md"):
    check("Superseded by" in read(old) and "removed" in read(old),
          f"{old} missing Beta4 superseded banner")

native = read("src/LeviMusic.cpp")
scenes = read("src/SpecialScenes.hpp")
web = read("webui/index.html")

# Special polish tokens (ordinary only; Incursion never reads).
for token in ("polarBearing(w.dx, w.dz)", "w.polarBearing",
              "phaseSmoothStep", "chorus01ForPhaseSmooth",
              "cycleFade01(cycle)", "compactNearFade01(r, compact01)",
              "chorus01 * .07f", "chorus01 * 1.2f",
              "chorus01 * .35f", "chorus01 * .3f",
              "matCache", "heroOffset(index, p.variant"):
    check(token in scenes, f"SpecialScenes Beta4 token missing: {token}")
check("phase2 == Phase2::Chorus ?" not in scenes,
      "discrete Chorus term remains in SpecialScenes")
check("atan2(w.dx, w.dz)" not in scenes,
      "swapped bright-zone azimuth remains")

# Beta10 seamless Special Environment (ordinary only; Incursion
# legacy-exact). Behavioural coverage: special_environment_smoke.cpp
# beta10 section (chorus step/hysteresis/seek/compact/domain-off
# cap/crossfade density/preview verse/Incursion golden).
for token in ("phase2ForHysteresis", "chorusPulseStep",
              "worldSmoothStep", "outroUForProgress",
              "crossfadeCurve01", "crossfadeDensity01",
              "unitReveal01", "hudNearDim01", "verseAlpha01",
              "verseScale01", "previewVerse", "compact01",
              "budget * 38 / 100", "detailExtra", "atmoExtra",
              "fillUnit(", "chorusTarget"):
    check(token in scenes, f"SpecialScenes Beta10 token missing: {token}")
ambient = read("src/AmbientEnvironment.hpp")
for token in ("specialLyricClearanceOrdinary",
              "specialCenterDimOrdinary",
              "specialNearPlaneFadeOrdinary", "specialHudZoneDim"):
    check(token in ambient, f"Ambient Beta10 token missing: {token}")
# Legacy Incursion lyric floors stay exact in Ambient.
check("return std::clamp(1.f-.82f*a*inside,.18f,1.f);" in ambient,
      "legacy Incursion lyric floor changed")
check("chorusPulse = 1.f;" in scenes,
      "Incursion legacy instant chorus pulse removed")

# Bug 1: Library enrich + Duration sort hidden.
for token in ("offlineIdsSnapshot", "std::chrono::seconds(5)",
              '\\"addedAt\\"', '\\"playCount\\"', '\\"offline\\"',
              "resolve(playlistTracksSeg_,songs,true)"):  # Beta11 segment cache
    check(token in native, f"Library enrich token missing: {token}")
check("'Duration (shortest)'" not in web.split("sortLabels=")[1][:200],
      "dead Duration sort still offered")
check("plSort=Math.min(4" in web, "plSort not clamped after sort removal")

# Bug 2: stale render signatures.
for token in ("state.title,state.artist,state.duration",
              "state.discoveryError,state.discoverySource",
              "state.playlistCovers,state.profiles,state.activeProfile,"
              "state.importedSources",
              "state.profiles,state.activeProfile,state.profileStats,"
              "state.recap,state.listeningStats"):
    check(token in web, f"render sig token missing: {token}")

# Bug 3/4/5/6 + piggybacks (presence; behaviour extract-and-run below).
for token in ("pushCollectionBack", "discoveryRequest=target",
              "prev.request===discoveryRequest",
              "sideScroll.queue=oldQ.scrollTop",
              "prefill=mode==='queue'",
              "graphemeClusters", "joiningScript", "fillOnly",
              "Intl.Segmenter", "popReposition",
              "addEventListener('resize',popReposition)",
              "addEventListener('orientationchange'",
              "cosmeticNum", "envSet('ambientComposition',f[0])",
              "profile-name", "spReactive",
              "studioStatus!=='reactive'||spReactive(entry[2])"):
    check(token in web, f"WebUI Beta4 token missing: {token}")
check("collectionBack.push({title:collectionTitle,"
      "request:state.discoveryQuery" not in web,
      "save/open still pushes stale discoveryQuery")
check(len(web.encode("utf-8")) < 612000, "webui over 612000 budget")

# Extract-and-run: grapheme/joining/share/search-back helpers.
def extract(name):
    start = web.index(f"function {name}(")
    depth = 0
    for i in range(start, len(web)):
        if web[i] == "{":
            depth += 1
        elif web[i] == "}":
            depth -= 1
            if depth == 0:
                return web[start:i + 1]
    raise AssertionError(name)


js = "\n".join(extract(n) for n in (
    "graphemeClusters", "joiningScript", "cosmeticNum",
    "cosmeticShareEncode", "cosmeticShareDecode",
    "pushCollectionBack"))
js += r"""
var assert=require('assert');
// Grapheme clusters: combining accent, ZWJ emoji, flag, skin tone.
assert.deepStrictEqual(graphemeClusters('e\u0301x'), ['e\u0301','x']);
assert.strictEqual(graphemeClusters('a👨‍👩‍👧b').length, 3);
assert.strictEqual(graphemeClusters('🇮🇩!').length, 2);
assert.strictEqual(graphemeClusters('👍🏽.').length, 2);
assert.deepStrictEqual(graphemeClusters('hello'), ['h','e','l','l','o']);
// Joining scripts are single-span fill-only; Latin/CJK are not.
assert(joiningScript('سلام'));
assert(joiningScript('שלום'));
assert(joiningScript('नमस्ते'));
assert(joiningScript('สวัสดี'));
assert(!joiningScript('hello'));
assert(!joiningScript('你好世界'));
// Share code: zero / NaN / composition 0 round-trip.
var code=cosmeticShareEncode([0,0,360,0,0,0,0,0]);
assert.deepStrictEqual(cosmeticShareDecode(code), [0,0,360,0,0,0,0,0]);
assert.deepStrictEqual(
  cosmeticShareDecode(cosmeticShareEncode([NaN,undefined,NaN,0,0,0,0,0])),
  [0,0,0,0,0,0,0,0]);
assert.deepStrictEqual(
  cosmeticShareDecode(cosmeticShareEncode([3,1,205,65,100,100,100,100])),
  [3,1,205,65,100,100,100,100]);
// Search back-stack: dedupe, optimistic request, category fallback.
var collectionBack=[],collectionTitle='',discoveryRequest='lofi',
    state={discoveryQuery:'stale'},query='lofi',discoveryCategory=0,
    discoveryCats=['songs','videos','albums','artists','playlists'];
pushCollectionBack('@browse:VL1');
assert.deepStrictEqual(collectionBack,[{title:'',request:'lofi'}]);
pushCollectionBack('@browse:VL1');  // duplicate push deduped
assert.strictEqual(collectionBack.length,1);
discoveryRequest='@browse:VL1';collectionTitle='Mix';
pushCollectionBack('@browse:VL1');  // same target: no push
assert.strictEqual(collectionBack.length,1);
discoveryRequest='';state={};query='jazz';discoveryCategory=2;
collectionTitle='';
pushCollectionBack('@browse:MPRE1');  // category fallback
assert.strictEqual(collectionBack[1].request,'@cat:albums:jazz');
console.log('extract-and-run JS OK');
"""
proc = subprocess.run(["node", "-e", js], capture_output=True,
                      text=True, timeout=30)
check(proc.returncode == 0,
      f"extract-and-run JS failed: {proc.stderr.strip()[:400]}")

if fail:
    print("beta1910_seamless_worlds_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print(f"beta1910_seamless_worlds_smoke OK Beta7 "
      f"(webui {len(web.encode())}/612000)")
