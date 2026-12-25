#!/usr/bin/env python3
"""Beta13 Letterbox Hidup smoke."""
import pathlib
root = pathlib.Path(__file__).resolve().parent.parent
web = (root / "webui/index.html").read_text(encoding="utf-8")
assert (root / "VERSION").read_text().strip() != "1.9.8" or int((root / "BETA_ITERATION").read_text().strip()) in (0,) or int((root / "BETA_ITERATION").read_text().strip()) >= 13  # 1.9.9+ inherits
# Beta14: levimod label moves on; letterbox rules below still hold
cine = (root / "src/LyraCinematic.cpp").read_text(encoding="utf-8")
layout = (root / "src/LetterboxLayout.hpp").read_text(encoding="utf-8")
assert "0xff000000" in layout, "solid black bars restored"
code = "\n".join(l for l in cine.splitlines() if not l.strip().startswith("//"))
assert "feather" not in code.lower(), "no gradient feather in code"
assert "cineLetterDuration" in web and "cineBarBreath" in web
glow = (root / "src/HudThemeGlow.hpp").read_text(encoding="utf-8")
assert "Minimal" in glow
defaults = (root / "src/DefaultSettings.hpp").read_text(encoding="utf-8")
assert '{"cineLetterDuration","true"}' in defaults
assert (root / "tests/letterbox_dynamic_smoke.cpp").exists()
assert len(web.encode("utf-8")) < 308000, "webui over 308000 budget"
print("beta13_letterbox_smoke OK")
