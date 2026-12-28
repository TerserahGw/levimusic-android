from pathlib import Path
root = Path(__file__).resolve().parents[1]
native = (root / "src/LeviMusic.cpp").read_text()
world = (root / "src/WorldLyrics3D.hpp").read_text()
header = (root / "src/NewEnvironments.hpp").read_text()
html = (root / "webui/index.html").read_text()

for prefix in ["Sakura", "Ocean", "Ember", "Crystal", "Snow", "Rain"]:
    for field in ["Enabled", "Density", "Size", "Speed", "Color", "Extra", "Reactive"]:
        key = f"env{prefix}{field}"
        assert key in native, f"native setting row missing {key}"
        assert key in html, f"webui setting missing {key}"
for name in ["Sakura Grove", "Ocean Depths", "Ember Volcano", "Crystal Cave", "Snowfall", "Rainstorm"]:
    assert name in html, f"catalog card missing {name}"
assert "lyra_newenv::anyVisible()" in world, "render pass missing"
assert "ambientCaveEnv" in native and "ambientWaterEnv" in native, "auto environment settings missing"
assert "autoActive" in header, "auto-theme environment override missing"
# Presets must not be cards in the list anymore.
assert "type:'presets'" not in html, "preset cards still in catalog"
_studio_types = html.split("studioTypes=[['all'", 1)[1].split("];", 1)[0]
assert "presets" not in _studio_types, "Presets filter tab still present in Cosmetic Studio"
# Header must not be the opaque black patch.
assert "rgba(10,15,20,.92)" not in html, "opaque black header still present"
print("Beta6 new environments + Cosmetic layout smoke passed")
