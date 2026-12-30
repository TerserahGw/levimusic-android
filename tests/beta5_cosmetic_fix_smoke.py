from pathlib import Path
root = Path(__file__).resolve().parents[1]
web = (root / "webui/index.html").read_text()

# Beta6 superseded Beta5 preset cards: presets are right-panel only now.
assert "type:'presets'" not in web
assert "['presets','sparkle','Presets']" not in web
assert "ambientComposition" in web, "preset dropdown remains"

# Right column scroll: grid row must be constrained, inner preview must not trap scroll.
assert "grid-template-rows:minmax(0,1fr)" in web
assert ".studio-preview-col>.studio-preview{overflow:visible}" in web
assert "touch-action:pan-y" in web
assert "scrollbar-width:thin" in web, "scroll indicator"

# Beta6: glass header, list scrolls in its own area below it (no opaque patch).
assert "rgba(10,15,20,.92)" not in web
assert ".studio-grid" in web and "overflow-y:auto" in web

# Scroll positions remembered per column.
assert "studioScroll={}" in web and "function studioScrollFor(c)" in web
assert "scrollSlot.right=previewCol.scrollTop" in web
assert "previewCol.scrollTop=scrollSlot.right" in web

# Live accent preview + cosmetic reset wiring.
assert "state.settings.accentHue=v;paletteTarget='';applyPalette(state)" in web
assert "function cosmeticReset()" in web and "Reset cosmetic" in web
for key in ["ambientComposition',0", "modernStyle',0", "accentHue',-1"]:
    assert key in web, key

print("Beta5 cosmetic fix smoke passed (updated for Beta6 layout)")
