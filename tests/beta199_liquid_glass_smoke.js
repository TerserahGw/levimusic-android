const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync('webui/index.html', 'utf8');
const bytes = Buffer.byteLength(html);
assert(bytes < 324000, 'webui budget exceeded: ' + bytes);
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
new vm.Script(script);

// --- material tokens, selectors, consistency, readability ---
const css = html.slice(html.indexOf('/* Liquid Glass */'), html.indexOf("if(document.readyState"));
for (const token of ['--lg-tint:', '--lg-scrim:', '--lg-fill:', '--lg-card:', '--lg-sheet:', '--lg-rim:', '--lg-text:', '--lg-text-shadow:', '--lg-blur:'])
  assert(css.includes(token), 'missing token ' + token);
assert(css.includes('--lg-tint:color-mix(in srgb,var(--lm-a)'), 'adaptive tint must derive from cover palette vars');
assert(css.includes('var(--lm-b)'), 'adaptive tint must use both cover palette vars');
assert(css.includes('--lg-scrim:rgba(7,11,16,calc(.16 + var(--glass-opacity)*.26))'), 'readability scrim token');
assert(css.includes('--lg-text:#f7fbff') && css.includes('--lg-text-shadow:'), 'readable text tokens');
const chrome = css.match(/:is\(\.mini,\.capsule,\.update-toast,\.studio-browser-head,\.transport \.primary,\.sheet \.pill\.accent\)\{([^}]+)\}/)[1];
assert(chrome.includes('var(--lg-fill)') && chrome.includes('var(--lg-rim)') && chrome.includes('var(--lg-scrim)'), 'chrome uses shared material');
const sheet = css.match(/\.lm-root\[data-glass="light"\] \.sheet\{([^}]+)\}/)[1];
assert(sheet.includes('var(--lg-sheet)') && sheet.includes('var(--lg-rim)'), 'sheet uses shared material');
assert(!html.includes('rgba(13,15,18,.94)'), 'sheet must not be .94 opaque');
const sheetAlpha = parseInt(css.match(/--lg-sheet:[^;]*#080c11([0-9a-f]{2})/)[1], 16) / 255;
assert(sheetAlpha > .55 && sheetAlpha < .8, 'sheet translucent but readable alpha ' + sheetAlpha);
const cards = css.match(/:is\(\.studio-env-card,\.current-card,\.library-entry,\.studio-preview-hero\)\{([^}]+)\}/)[1];
assert(cards.includes('var(--lg-card)') && cards.includes('--lg-fill:var(--lg-card)'), 'cards use shared material');
assert(css.includes('.lm-root.cosmetic-open .main{-webkit-mask-image:none!important;mask-image:none!important}'),
  'cosmetic header ancestor mask removed (backdrop root)');
assert(css.includes('.studio-browser-head{flex:none;z-index:3}'), 'studio header stays above scrolling grid');
assert(!/studio-browser-head\{[^}]*background:#000/.test(css), 'studio header must not be opaque black');
// no backdrop-filter on repeated list cards / inner studio controls
const noBackdrop = css.match(/:is\(\.studio-env-card,\.tile,\.track-row,\.library-entry,\.studio-type-tab,\.studio-filter,\.studio-search\)\{([^}]+)\}/)[1];
assert(noBackdrop.includes('backdrop-filter:none!important'), 'list cards must not use backdrop-filter');
assert(css.includes('.lg-light') && css.includes('backdrop-filter:none!important'), 'light tier: CSS rim, no backdrop');
assert(css.includes(':is(.lg-fallback,.sheet){backdrop-filter:blur(var(--lg-blur)) saturate(1.26)'), 'fallback frosted backdrop');
// canvas optic is specular/Fresnel/caustic layer over displacement
assert(html.includes('refrA=amount*(.05+rim*.22)'), 'optic canvas reduced to specular layer');
assert(css.includes('background-blend-mode:screen,normal'), 'optic specular blending');

// --- touch / hover ---
assert(html.includes("setProperty('--lg-fx',(100-ex)") && html.includes("setProperty('--lg-fy',(100-ey)"), 'far-side touch vars');
assert(css.includes('transition:opacity .09s'), 'directional light eases in ~90ms');
assert(css.includes('rgba(255,255,255,.55)'), 'far-side rim at 55%');
assert(css.includes('at var(--gx) var(--gy)'), 'inner glow at touch point');
assert(css.includes('transform:scale(.97,.94)'), 'press squash');
assert(css.includes('cubic-bezier(.34,1.56,.64,1)'), 'spring easing');
assert(css.includes('glass-pressed:before{box-shadow:inset var(--rx) var(--ry) 2px'), 'bevel flatten on press');
assert(css.includes(':hover:not(:active){transform:scale(1.03)'), 'subtle hover grow');
assert(css.includes(':not(.quality-light) button:is(.pill,.circle,.primary):hover'), 'no hover grow in quality-light');
assert(css.includes('.quality-light:not(.lg-no-interact):not(.lm-no-motion) button:is(.pill,.circle,.primary):active{transform:scale(.99)}'), 'quality-light squash reduced');
assert(css.includes('lg-no-interact') && html.includes("classList.toggle('lg-no-interact'"), 'modernInteraction gate');
assert(css.includes('@media(prefers-reduced-motion:reduce)'), 'reduced motion respected');

// --- liquid JS: gate, tiers, map, filter, cache ---
const start = script.indexOf('/* Liquid Glass Beta11'), end = script.indexOf('/* /Liquid Glass Beta11 */');
assert(start > 0 && end > start, 'liquid block markers');
const block = script.slice(start, end);
assert(block.includes("var lgSelector='.mini,.capsule,.update-toast,.studio-browser-head,.transport .primary,.sheet .pill.accent'"),
  'displacement chrome-only selector');
for (const bad of ['.studio-env-card', '.track-row', '.tile', '.sheet{', '.settings-card'])
  assert(!block.match(/lgSelector='([^']+)'/)[1].includes(bad), 'selector must exclude ' + bad);
assert(block.includes('userAgentData') && block.includes('Chrome\\/\\d'), 'Chromium gate via brands + UA');
assert(block.includes('url("#lg-probe")') && block.includes("cs.includes('url(')"), 'backdrop url() probe gate');
assert(block.includes('root.dataset.liquid=mode') && block.includes('root.dataset.liquidTier=tier'), 'diagnostics data attributes');
assert(html.includes("'Liquid Glass: '"), 'diagnostics copy line');
assert(block.includes('new ResizeObserver') && block.includes('liquidSchedule(130)'), 'debounced resize regeneration');
assert(block.includes('.slice(0,12)'), 'chrome element cap');
assert(block.includes("tier===0?'dispersion':'refract'") && block.includes("'fallback'") && block.includes("'light'"), 'quality modes');
assert(block.includes('lgMaps.size>24'), 'map cache cap');

let imageCalls = 0;
const ctx = {
  console, navigator: { userAgent: '' },
  glassInt: (cfg, k, d, lo, hi) => Math.max(lo, Math.min(hi, cfg[k] == null ? d : cfg[k])),
  glassClamp: (v, a, b) => Math.max(a, Math.min(b, v)),
  glassImage: () => { imageCalls++; return 'url("data:image/png;base64,x")'; },
  document: { createElement: () => ({}) },
};
vm.createContext(ctx);
vm.runInContext(block, ctx);

// Chromium gate
assert.equal(ctx.liquidIsChromium({ userAgentData: { brands: [{ brand: 'Chromium' }] }, userAgent: '' }), true);
assert.equal(ctx.liquidIsChromium({ userAgent: 'Mozilla/5.0 Chrome/120.0 Safari/537.36' }), true);
assert.equal(ctx.liquidIsChromium({ userAgent: 'Mozilla/5.0 Safari/605.1' }), false);
assert.equal(ctx.liquidIsChromium({ userAgent: 'Mozilla/5.0 Firefox/121.0' }), false);
assert.equal(ctx.liquidIsChromium({ userAgentData: { brands: [{ brand: 'Not A Brand' }] }, userAgent: 'Chrome/120' }), false,
  'brands present but non-Chromium must not fall through to UA');
// quality tiers: full+dispersion / balanced refract / light
assert.equal(ctx.liquidTier({ globalVisualQuality: 4 }, 0), 0);
assert.equal(ctx.liquidTier({ globalVisualQuality: 3 }, 0), 0);
assert.equal(ctx.liquidTier({ globalVisualQuality: 2 }, 0), 1, 'below top preset: no dispersion');
assert.equal(ctx.liquidTier({ globalVisualQuality: 4 }, 1), 1);
assert.equal(ctx.liquidTier({ globalVisualQuality: 4 }, 2), 2);

// SDF displacement map: neutral centre, inward edge displacement, capped size
const map = ctx.liquidMapPixels(120, 48, 24);
assert.equal(map.data.length, map.width * map.height * 4);
const px = (x, y) => { const i = (y * map.width + x) * 4; return [map.data[i], map.data[i + 1], map.data[i + 3]]; };
assert.deepEqual(px(60, 24).slice(0, 2), [128, 128], 'centre neutral');
assert(px(2, 24)[0] > 140, 'left rim displaces inward (+R)');
assert(px(117, 24)[0] < 116, 'right rim displaces inward (-R)');
assert(px(60, 2)[1] > 140, 'top rim displaces inward (+G)');
assert.deepEqual(px(0, 0).slice(0, 2), [128, 128], 'outside rounded corner neutral');
assert.equal(px(60, 24)[2], 255);
assert.equal(ctx.liquidMapPixels(600, 100, 20).width, 192, 'map resolution capped');

// filter markup: exact px region, sRGB, single pass vs 3-pass dispersion
const single = ctx.liquidFilterMarkup('lgf1', 120, 48, 20, false, 'data:image/png;base64,x');
assert(single.includes('width="120" height="48" filterUnits="userSpaceOnUse" primitiveUnits="userSpaceOnUse" color-interpolation-filters="sRGB"'));
assert(single.includes('<feImage href="data:image/png;base64,x" x="0" y="0" width="120" height="48" preserveAspectRatio="none"'));
assert.equal((single.match(/feDisplacementMap/g) || []).length, 1);
assert(single.includes('xChannelSelector="R" yChannelSelector="G"'));
const disp = ctx.liquidFilterMarkup('lgf2', 120, 48, 20, true, 'data:x');
assert.equal((disp.match(/feDisplacementMap/g) || []).length, 3, 'dispersion is 3-pass');
assert.equal((disp.match(/feColorMatrix/g) || []).length, 3, 'channel isolation');
assert.equal((disp.match(/feComposite[^>]*operator="arithmetic"/g) || []).length, 2, 'channel recombine');
const scales = [...disp.matchAll(/feDisplacementMap[^>]*scale="([\d.]+)"/g)].map(m => Number(m[1]));
assert(scales[0] > scales[1] && scales[1] > scales[2], 'dispersion scales ordered R>G>B: ' + scales);
// Beta12: dispersion alpha carried by one pass only (was summed 3x)
const alphas=[...disp.matchAll(/feColorMatrix[^>]*values="([^"]+)"/g)].map(m=>m[1].split(' ')[18]);
assert.deepEqual(alphas,['1','0','0'],'dispersion alpha single pass: '+alphas);
assert(html.includes(':not(.lg-no-interact) button:is(.circle,.pill,.primary,.accent,.safe-slider-step'),'squash gate normal');
assert(html.includes('.quality-light:not(.lg-no-interact)'),'squash gate quality-light');assert(html.includes('.lg-no-interact button:active{transform:none!important}'),'squash kill-switch covers global .92');

// map cache: same size+radius reused, bounded
assert.equal(ctx.lgMapHref(120, 48, 24), 'data:image/png;base64,x');
assert.equal(ctx.lgMapHref(120, 48, 24), 'data:image/png;base64,x');
assert.equal(imageCalls, 1, 'cached map must not regenerate');
for (let i = 0; i < 40; i++) ctx.lgMapHref(40 + i, 40, 10);
assert(vm.runInContext('lgMaps.size', ctx) <= 24, 'cache bounded at 24');

console.log('Liquid Glass tokens/selectors/gate/displacement/dispersion/cache/touch/budget passed (' + bytes + ' bytes)');
