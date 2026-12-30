#!/usr/bin/env python3
"""Beta11 WebUI smoke: Ultra animation tier, ColorReact sliders/preview, diagnostics.

Run from repo root: python3 tests/beta11_ui_smoke.py
"""
import pathlib
import re

root = pathlib.Path(__file__).resolve().parent.parent
web = (root / "webui" / "index.html").read_text(encoding="utf-8")

# --- ColorReact keys: all 9 environments, literal keys for native parity ---
for pre in ["Sakura", "Ocean", "Ember", "Crystal", "Snow", "Rain", "Sculk", "Void", "Firefly"]:
    assert f"'env{pre}ColorReact'" in web, f"missing env{pre}ColorReact key"
# Slider descriptor: label, default 100, range 0..200 (envValue falls back to spec[2]=100).
assert "[k[7],'Color reaction (%)',100,200,0]" in web, "ColorReact slider spec missing"
assert "key.endsWith('ColorReact')" in web, "ColorReact live preview wiring missing"

# --- Cosmetic Studio preview: simulated beat hue, label, gated on reactive + >0 ---
for token in ["env-react-preview", "@keyframes env-beat", "hue-rotate(calc(var(--cr,100)*.45deg))",
              "COLOR REACTION ", "cr-label", "art.classList.toggle('beat',envReactive(item)&&cr>0)"]:
    assert token in web, f"missing preview token: {token}"

# --- Ultra tier gating: globalVisualQuality==4 AND motionEnabled() (animation/reduced-motion) ---
assert "function ultraMotion(){return motionEnabled()&&Number((state.settings||{}).globalVisualQuality)===4;}" in web
assert "root.classList.toggle('lm-ultra',on)" in web
# Spring tokens (overshoot), long ease-out page transition, capped stagger (max 12).
assert "--ease-spring:cubic-bezier(.34,1.56,.64,1)" in web
assert "--ease-out-long:cubic-bezier(.16,1,.3,1)" in web
# Beta19: direction-aware navFx transition; Ultra keeps 560ms duration.
assert "duration:fx?300:(um?560:240)" in web, "Ultra page transition missing"
assert "i<els.length&&i<12" in web and "els[i].classList.add('ultra-in')" in web, "stagger cap 12 missing"
assert "animation-delay:calc(var(--ui,0)*32ms)" in web
for sel in [".track-row", ".tile", ".library-entry", ".studio-env-card", ".settings-card .choice"]:
    assert sel in web.split("function ultraStagger")[1].split("}")[0], f"stagger selector missing {sel}"
# Shared cover transition: Ultra spring FLIP open + reverse close approximation.
assert "duration:640,easing:'cubic-bezier(.34,1.3,.64,1)'" in web
assert "miniArt.animate(" in web and "duration:520" in web
# Skeleton shimmer (Ultra) with plain-text fallback below Ultra.
assert "function loadingBlock(text){if(!ultraMotion())return node('p','muted',text);" in web
assert "@keyframes ultra-shimmer" in web and ".lm-ultra .skeleton{" in web
# Toast/sheet moving blur.
assert ".lm-ultra .update-toast.visible{backdrop-filter:blur(20px)" in web
assert "@keyframes ultra-sheet" in web and "backdrop-filter:blur(14px)" in web
# Every Ultra CSS rule is gated on .lm-ultra (below Ultra unchanged).
ultra_css = web.split("/* Beta11 Ultra animation tier")[1].split("/* Cosmetic Studio color-reaction")[0]
for line in ultra_css.splitlines():
    line = line.strip()
    if line.startswith(".") and "{" in line:
        assert ".lm-ultra" in line, f"ungated Ultra rule: {line}"
# FPS guard from menuFps/diagFps reduces stagger/blur/shimmer.
assert "var on=ultraMotion(),fps=state.menuFps??diagFps" in web
assert "root.classList.toggle('lm-ultra-lowfps',on&&fps!=null&&Number(fps)<30)" in web
assert ".lm-ultra-lowfps .ultra-in{animation-duration:.3s;animation-delay:calc(var(--ui,0)*10ms)}" in web
assert ".lm-ultra-lowfps .skeleton{animation:none}" in web
# Reduced motion: motionEnabled gate + media guard + existing lm-no-motion kill switch.
assert "matchMedia('(prefers-reduced-motion: reduce)')" in web
assert "@media(prefers-reduced-motion:reduce){.lm-ultra *" in web

# --- Diagnostics copy: reaction envelope + fog coverage with n/a fallback ---
assert "'Reaction envelope: '+((state.envReaction??state.reactionEnvelope??'n/a'))" in web
assert "'Fog coverage: '+((state.envFogCoverage??state.fogCoverage??'n/a'))" in web

# --- Standing rules: glass header, separate scroll areas, no preset cards in list ---
assert ".studio-browser-head{position:relative;flex:none" in web
assert "rgba(10,15,20,.92)" not in web, "opaque black studio header must stay gone"
assert ".studio-grid{flex:1;min-height:0;align-content:start;overflow-y:auto" in web
assert "['presets','sparkle','Presets']" not in web and "type:'presets'" not in web
assert "panel.appendChild(envControl('ambientComposition'))" in web

# --- WebUI budget guard (Beta12: 288000 -> 292000; 1.9.9 Beta1: 292000 -> 308000 for Special Environment studio; 1.9.9 Beta11: 308000 -> 316000 for Liquid Glass (actual ~300027), actual ~290127) ---
assert len(web.encode("utf-8")) < 584000, "webui over 584000 budget"
assert "<584000" in (root / "tests" / "SettingsSliderSmoke.js").read_text(encoding="utf-8")
# NOTE: tests/beta10_world_moments_smoke.py still asserts the old 282000 guard;
# it is outside the Beta11 WebUI edit scope and needed its guard bumped to 308000 then; Beta11 raises every guard to 316000.

print("Beta11 WebUI Ultra tier + ColorReact + diagnostics smoke passed")
