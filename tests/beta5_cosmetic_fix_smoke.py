from pathlib import Path
root = Path(__file__).resolve().parents[1]
web = (root / "webui/index.html").read_text()

# Preset environment cards for every composition id, incl. Beta4 additions.
for name in ["Sakura Drift", "Deep Ocean", "Volcanic Ember", "Golden Hour"]:
    assert name in web, name
assert "presetNames.forEach" in web and "type:'presets'" in web
assert "['presets','sparkle','Presets']" in web, "Presets filter tab"
assert "item.preset!=null)envSet('ambientComposition',item.preset)" in web
assert "Tap to apply" in web and "PRESET PREVIEW" in web

# Right column scroll: grid row must be constrained, inner preview must not trap scroll.
assert "grid-template-rows:minmax(0,1fr)" in web
assert ".studio-preview-col>.studio-preview{overflow:visible}" in web
assert "touch-action:pan-y" in web
assert "scrollbar-width:thin" in web, "scroll indicator"

# Sticky header opaque in every glass style, list starts below it.
assert ".studio-browser-head{background:rgba(10,15,20,.92)" in web
assert 'data-glass="light"] .studio-browser-head' in web
assert "-webkit-mask-image:none" in web

# Scroll positions remembered per column.
assert "studioScroll={left:0,right:0}" in web
assert "studioScroll.right=previewCol.scrollTop" in web
assert "previewCol.scrollTop=studioScroll.right" in web

# Live accent preview + cosmetic reset wiring.
assert "state.settings.accentHue=v;paletteTarget='';applyPalette(state)" in web
assert "function cosmeticReset()" in web and "Reset cosmetic" in web
for key in ["ambientComposition',0", "modernStyle',0", "accentHue',-1"]:
    assert key in web, key

print("Beta5 cosmetic fix smoke passed")
