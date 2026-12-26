"""Beta10 boundaries: new environments + auto-theme choices, Context Mix,
Moments, recap, download queue reorder, sleep end-of-playlist.

Wiring-string smoke in the Beta9 style; behaviour is covered by the C++
smokes (beta10_environments, context_mix, moments).
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
assert (root / "VERSION").read_text().strip() != "1.9.8" or int((root / "BETA_ITERATION").read_text().strip()) in (0,) or int((root / "BETA_ITERATION").read_text().strip()) >= 10  # 1.9.9+ inherits

native = (root / "src/LeviMusic.cpp").read_text()
web = (root / "webui/index.html").read_text()
newenv = (root / "src/NewEnvironments.hpp").read_text()

# Three genuinely new environments, 7 catalog rows each (21 keys),
# present in native catalog, web UI and the env prefix table.
for prefix in ("envSculk", "envVoid", "envFirefly"):
    assert f'"{prefix}"' in newenv, f"{prefix} prefix missing"
    for suffix in ("Enabled", "Density", "Size", "Speed", "Color",
                   "Extra", "Reactive"):
        key = prefix + suffix
        assert f'{{"{key}",' in native, f"catalog row missing: {key}"
        assert key in web, f"web UI missing: {key}"
assert "kCount=9" in newenv

# Auto-theme choices: cave gains Sculk (0-3), night gains Fireflies.
assert '{"ambientCaveEnv","Cave auto environment (0 None, 1 Ember, 2 Crystal, 3 Sculk)",17,0,3,false}' in native
assert "std::clamp(std::stoi(std::string(v)),0,3)" in native
for token in ('{"ambientNightEnv","Night auto environment (0 None, 1 Fireflies)",17,0,1,false}',
              "ambientNightEnv_{0}",
              'savedSettings_.try_emplace("ambientNightEnv","0")',
              'k=="ambientNightEnv"',
              "return ambientNightEnv_.load()",
              "lyra_newenv::autoThemeOn=ambientAutoTheme_.load()",
              "lyra_newenv::autoCaveChoice=ambientCaveEnv_.load()",
              "lyra_newenv::autoNightChoice=ambientNightEnv_.load()"):
    assert token in native, f"ambientNightEnv wiring missing: {token}"
assert 'allSettings.set("ambientNightEnv"' in web
assert '"ambientNightEnv"' in web.split('["Ambient Environment","Local')[1][:600]

# Context Mix + Moments + recap: state keys, commands, per-profile files.
for token in ("contextMixes", "moments", "recap", "activeContext",
              "momentsCount"):
    assert token in native and token in web, f"state key not wired: {token}"
for token in ("contextMix", "contextMixPlay", "momentCapture",
              "momentDelete", "momentPlay", "momentImage",
              "context-v1.dat", "moments-v1.dat"):
    assert token in native, f"native op missing: {token}"
for token in ("ctxCards", "ctxMoments", "cardImg", "recapCard",
              "namedCommand('contextMix'", "command('momentCapture')",
              "command('momentDelete'"):
    assert token in web, f"web UI missing: {token}"
assert (root / "src/ContextMix.hpp").exists()
assert (root / "src/Moments.hpp").exists()

# Download queue reorder + sleep end-of-playlist.
assert "downloadQueueMove" in native and "downloadQueueMove" in web
assert "offlineQueue" in native and "offlineQueue" in web
for token in ("sleepEndOfPlaylist", "sleepTracksLeft"):
    assert token in native and token in web, f"sleep state missing: {token}"
assert "End of playlist" in web

# Web UI budget guard (Beta12: 288000 -> 292000; 1.9.9 Beta1: 292000 -> 308000 for Special Environment studio; 1.9.9 Beta11: 308000 -> 316000 for Liquid Glass (actual ~300027), actual ~290127).
assert len(web.encode("utf-8")) < 324000, "webui over 324000 budget"
assert "<324000" in (root / "tests/SettingsSliderSmoke.js").read_text()

print("Beta10 world/moments boundaries passed")
