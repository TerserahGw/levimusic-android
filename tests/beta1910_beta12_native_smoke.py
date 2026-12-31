#!/usr/bin/env python3
"""1.9.10 Beta12 "Comet Sejati" native wiring guards (part 2).

Behavioural coverage: tests/beta1910_beta12_native_smoke.cpp
(segment cache, benchmarks, Classic i18n) and
tests/beta1910_beta12_diag_smoke.js (copy diagnostics). This
file pins the LeviMusic.cpp wiring host tests cannot reach,
Beta12 metadata, and the standing invariants.
"""
import json
import pathlib

root = pathlib.Path(__file__).resolve().parent.parent


def read(p):
    return (root / p).read_text(encoding="utf-8", errors="ignore")


fail = []


def check(cond, msg):
    if not cond:
        fail.append(msg)


native = read("src/LeviMusic.cpp")
segments = read("src/SnapshotSegments.hpp")
classic = read("src/ClassicI18n.hpp")
discord = read("src/DiscordPresence.hpp")
web = read("webui/index.html")

# 1. Metadata Beta12.
check(read("BETA_ITERATION").strip() == "13", "BETA_ITERATION != 13")
check(read("VERSION").strip() == "1.9.10", "VERSION != 1.9.10")
check(read("RELEASE_CHANNEL").strip() == "beta", "channel != beta")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == "1.9.10013", "manifest != 1.9.10012")
check(levimod["version"] == "1.9.10013", "levimod != 1.9.10012")
labels = levimod["release_assets"]["labels"]
check("Aurelis-Lyra-1.9.10013-Beta-arm64-v8a.levipack" in labels,
      "levipack filename != Beta13")
check(any("Beta13" in v for v in labels.values()), "label not Beta13")
for token in ("Comet Sejati", "1.9.10012 Beta", "610000", "10910",
              "docs/1.9.10-BETA12.md", "default off",
              "Incursion unchanged", "458/675", "217 English fallback"):
    check(token in levimod["changelog"], f"changelog missing {token}")
check('version = "1.9.10"' in read("metadata/levimc.toml"),
      "levimc.toml != target stable 1.9.10")
check("1.9.10013 Beta" in read("metadata/levimc.toml"),
      "levimc.toml display comment not Beta13")
check('kMarkerVersion = "1.9.10013"' in discord,
      "Discord marker version not bumped to 1.9.10013")
doc = read("docs/1.9.10-BETA12.md")
for token in ("Comet Sejati", "1.9.10012 Beta", "610000", "10910",
              "458", "217", "username", "Device checklist",
              "Incursion golden exact", "byte-identical"):
    check(token in doc, f"docs/1.9.10-BETA12.md missing {token}")
check("Comet Sejati" in read("README.md")
      and "1.9.10012 Beta" in read("README.md"),
      "README missing Beta12 Comet Sejati")
check(len(web.encode("utf-8")) < 610000, "webui over 610000 budget")

# 2. Snapshot segment cache wiring: every segment resolves
# through the input-keyed cache; revs fields all sent.
for token in ("savedCollectionsSeg_.resolve", "extensionsSeg_.resolve",
              "cosmeticsSeg_.resolve", "profilesSeg_.resolve",
              "settingsSeg_[web?1:0].resolve",
              "lm_snapshot::KeyBuilder"):
    check(token in native, f"segment cache wiring missing: {token}")
for token in ('\\"rev\\":', '\\"revs\\":{\\"tracks\\":', '\\"queue\\":',
              '\\"playlists\\":', '\\"lyrics\\":', '\\"settings\\":'):
    check(token in native, f"revs field missing: {token}")
# Revision bumps only on real byte change (track/name segments).
check(native.count("if(!cache.seg.json||*cache.seg.json!=built)") == 1,
      "track segment rev must byte-compare before bumping")
check("if(!namesSeg_.json||*namesSeg_.json!=built)" in native,
      "names segment rev must byte-compare before bumping")
check("if (json && *json == built) return {json, rev};" in segments,
      "SegmentCache must not bump rev on identical bytes")
check("if (has && key == inputKey) return {json, rev};" in segments,
      "SegmentCache key hit must skip the builder")

# 3. Classic i18n wiring: per-paint resolve (immediate switch),
# Auto from system locale, user strings vetoed, HUD untouched
# (panelVisible gate).
for token in ("lm_classic_i18n::label(classicLang,v)",
              "lm_classic_i18n::resolveAuto(locale)",
              'persist.sys.locale',
              "classicUserStrings",
              "const bool classicI18n=panelVisible&&"):
    check(token in native, f"classic i18n wiring missing: {token}")
for token in ("kSettingLabels = 675", "kSettingLabelsInDictionary = 458",
              "kSettingLabelsFallback = 217", "GENERATED"):
    check(token in classic, f"ClassicI18n.hpp missing: {token}")
check("scripts/gen_classic_i18n.py" in classic,
      "ClassicI18n.hpp must name its generator")

# 4. Copy diagnostics lines (behaviour in the JS smoke).
for token in ("'Discord: '+[state.discordStatus",
              "discordTypeFallback?'type-fallback'",
              "'Last key: '+(state.keyLast.name",
              "'Last key: none'"):
    check(token in web, f"copy diagnostics token missing: {token}")

# 5. Invariants.
check("specialEnvEnabled" in native, "special master key missing")
check("cameraBeat" not in native and "beatCamera" not in native,
      "gameplay camera beat must stay deleted")
check("discordPresence_{false}" in native,
      "Discord must default off")
check("discordActivityType_{1}" in native,
      "Discord Listening must stay the default activity type")
check("lyric3dRomanized_{false}" in native,
      "3D romanization must stay separate and default off")

if fail:
    print("beta1910_beta12_native_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print("beta1910_beta12_native_smoke OK")
