#!/usr/bin/env python3
"""Beta12 Ultra Mentok + letterbox lyrics smoke."""
import pathlib
root = pathlib.Path(__file__).resolve().parent.parent
web = (root / "webui/index.html").read_text(encoding="utf-8")
assert (root / "VERSION").read_text().strip() != "1.9.8" or int((root / "BETA_ITERATION").read_text().strip()) in (0,) or int((root / "BETA_ITERATION").read_text().strip()) >= 12  # 1.9.9+ inherits
assert "Beta" in (root / "levimod.json").read_text(encoding="utf-8") or "Stable" in (root / "levimod.json").read_text(encoding="utf-8")
# Ultra gating in webui
assert "lm-ultra" in web and "globalVisualQuality" in web
# Letterbox: no solid black bars, bottom subtitle helpers present
cine = (root / "src/LyraCinematic.cpp").read_text(encoding="utf-8")
# Beta13: solid black bars restored (Ana preference), feather removed
assert (root / "src/LetterboxLyrics.hpp").exists()
assert (root / "src/UltraVisuals.hpp").exists()
assert (root / "tests/letterbox_lyrics_smoke.cpp").exists()
assert (root / "tests/ultra_visuals_smoke.cpp").exists()
# Budget guard
assert len(web.encode("utf-8")) < 308000, "webui over 308000 budget"
assert "<308000" in (root / "tests/SettingsSliderSmoke.js").read_text(encoding="utf-8")
print("beta12_ultra_smoke OK")
