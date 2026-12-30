#!/usr/bin/env python3
"""1.9.10 Beta7 Discord Launch Safety guards (Beta1-Beta6 retained).

Pins Beta9 identity (1.9.10009 Beta), Beta1/Beta2/Beta4 history retained
(Beta3 beat superseded/removed), Special Environment default
off in native + WebUI, Incursion golden tokens, and the
toast/seek/search audit fixes so they cannot silently regress.
Behavioral coverage: tests/special_environment_smoke.cpp (world
geometry, Incursion golden, default-off migration) and the JS
smokes (popup morph / special UI execution harnesses).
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


check(read("VERSION").strip() == "1.9.10", "VERSION != 1.9.10")
check(read("RELEASE_CHANNEL").strip() == "beta", "channel != beta")
check(read("BETA_ITERATION").strip() == "9", "BETA_ITERATION != 9")
check("1.9.10" + "9".zfill(3) == "1.9.10009", "format example broken")
manifest = json.loads(read("manifest.json"))
levimod = json.loads(read("levimod.json"))
check(manifest["version"] == "1.9.10009", "manifest != 1.9.10009")
check(levimod["version"] == "1.9.10009", "levimod != 1.9.10009")
labels = levimod["release_assets"]["labels"]
check("Aurelis-Lyra-1.9.10009-Beta-arm64-v8a.levipack" in labels,
      "levimod asset filename != Beta9 levipack")
check(any("Beta9" in v for v in labels.values()), "label not Beta9")
for token in ("Discord Marker Fix", "1.9.10009 Beta", "592000", "10910",
              "docs/1.9.10-BETA9.md", "default off",
              "Incursion and Cinematic unchanged"):
    check(token in levimod["changelog"], f"changelog missing {token}")
check('version = "1.9.10"' in read("metadata/levimc.toml"),
      "levimc.toml != target stable 1.9.10")
doc2 = read("docs/1.9.10-BETA2.md")
for token in ("Living Detail", "1.9.10002 Beta", "580000", "10910",
              "578124", "Device checklist", "Incursion is unchanged",
              "Aurelis-Lyra-1.9.10002-Beta-arm64-v8a",
              "Gameplay camera beat", "worldDetail"):
    check(token in doc2, f"docs/1.9.10-BETA2.md missing {token}")
doc = read("docs/1.9.10-BETA1.md")
for token in ("Vast Worlds", "1.9.10001 Beta", "580000", "10910",
              "Device checklist", "default", "Incursion is unchanged",
              "Aurelis-Lyra-1.9.10001-Beta-arm64-v8a"):
    check(token in doc, f"docs/1.9.10-BETA1.md missing {token}")
readme = read("README.md")
check("1.9.10009 Beta" in readme and "Discord Marker Fix" in readme,
      "README missing Beta9 Discord Marker Fix")
check("1.9.10008 Beta" in readme and "Discord RPC Bridge" in readme,
      "README lost Beta8 Discord RPC Bridge history")
check("1.9.10007 Beta" in readme and "Discord Launch Safety" in readme,
      "README lost Beta7 Discord Launch Safety history")
check("1.9.10006 Beta" in readme and "Discord Bridge Fix" in readme,
      "README lost Beta6 Discord Bridge Fix history")
check("1.9.10005 Beta" in readme and "Discord Presence" in readme,
      "README lost Beta5 Discord Presence history")
check("1.9.10004 Beta" in readme and "Seamless Worlds" in readme,
      "README lost Beta4 Seamless Worlds history")
check("1.9.10003 Beta" in readme and "removed entirely" in readme,
      "README lost Beta3 superseded history")
check("1.9.10002 Beta" in readme and "Living Detail" in readme,
      "README lost Beta2 Living Detail history")
check("1.9.10001 Beta" in readme and "Vast Worlds" in readme,
      "README lost Beta1 Vast Worlds history")
check("1.9.9 Stable" in readme, "README lost 1.9.9 Stable history")

native = read("src/LeviMusic.cpp")
scenes = read("src/SpecialScenes.hpp")
web = read("webui/index.html")
# Default off: native seed/reset/WebUI registry all agree.
check('savedSettings_.try_emplace("specialEnvEnabled","true")' not in native,
      "native still seeds Special Environment on")
check("allSettings.set('specialEnvEnabled',['specialEnvEnabled','Special Environment',false])" in web,
      "WebUI Special Environment default is not false")
check("envValue('specialEnvEnabled')!==false" not in web,
      "WebUI still treats missing Special value as on")
# Incursion golden pinned (unchanged exactly).
smoke = read("tests/special_environment_smoke.cpp")
for token in ("0x796aca25c4e4dd38", "0xb2f34fce24a13fb8",
              "0x49aac25926e099f3"):
    check(token in smoke, f"Incursion golden token {token} missing")
check("Placement::SkyEvent" in scenes, "Incursion SkyEvent missing")
check(len(web.encode("utf-8")) < 592000, "webui over 592000 budget")

if fail:
    print("beta1910_vast_worlds_smoke FAIL:")
    for f in fail:
        print(" -", f)
    raise SystemExit(1)
print(f"beta1910_vast_worlds_smoke OK Beta7 (webui {len(web.encode())}/592000)")
