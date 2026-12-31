// 1.9.10 Beta11 WebUI smoke: keybind Last-key card/toggles/typing,
// native-authoritative dispatch, comet duration bar, Beta10 webui
// fixes (slider revert, depSig gates, optimistic revert, paintLetters
// exact cache), list FLIP, Special preview scrub.
// Optional argv[2] = alternate index.html path (guard-failure proof).
const fs = require('fs'), vm = require('vm'), assert = require('assert'), zlib = require('zlib');
const html = fs.readFileSync(process.argv[2] || 'webui/index.html', 'utf8');
assert(Buffer.byteLength(html, 'utf8') < 610000, 'webui over 610000 budget');
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
const pick = (a, b) => { const i = script.indexOf(a); assert(i >= 0, 'missing ' + a); return script.slice(i, b ? script.indexOf(b, i) : i + 400); };

// --- i18n: 1600 -> 1618, new strings '' English fallback in all dicts ---
const EN = JSON.parse(html.match(/var I18N_EN=(\[[\s\S]*?\]);\nvar I18N_DATA=/)[1]);
const RAW = JSON.parse(html.match(/var I18N_DATA=(\{[\s\S]*?\});\nvar i18nLang=/)[1]);
assert.strictEqual(EN.length, 1618, 'EN count ' + EN.length);
const NEW = ['Last key', 'No key yet. Press a physical key.', 'No action',
  'Keybind toast', 'Keybind test mode', 'Preview progress', 'Verse', 'Chorus'];
for (const k of NEW) assert(EN.includes(k), 'EN missing ' + k);
for (const c of Object.keys(RAW)) {
  const parts = zlib.gunzipSync(Buffer.from(RAW[c], 'base64')).toString('utf8').split('\u0001');
  assert.strictEqual(parts.length, EN.length, c + ' count');
  for (const k of NEW) assert.strictEqual(parts[EN.indexOf(k)], '', c + ' fallback not empty: ' + k);
}

// --- keybinds: no WebUI dispatch, no simulated panel, contract wiring ---
assert(!html.includes("match[0]==='keySearch'"), 'WebUI local bind dispatch still present');
assert(html.includes("namedCommand('keybindInvoke','',code)"), 'raw key forward to native missing');
assert(!html.includes('keybindSimulate'), 'simulated panel must not ship (Ana correction)');
for (const t of ["['keybindToast','Keybind toast',false]", "['keybindTestMode','Keybind test mode',false]",
  'function keybindPanel(card)', 'function syncKeyLast()', 'state.keyLast',
  "namedCommand('keybindTyping','',on?1:0)", "document.addEventListener('focusin'",
  "document.addEventListener('focusout'", 'keyCapture(code)', 'sheet.focus({preventScroll:true})',
  'default binds are O, U, J, K, L and H', 'Media Play/Pause, Next and Previous',
  "groups[settingsTab][0]==='Keybinds'&&!settingsSearch)keybindPanel(card)"])
  assert(html.includes(t), 'missing token ' + t);
{
  const env = { state: { keyLast: { code: 39, name: 'K', action: 'keyPlay', time: 1767225600000, source: 'physical' } },
    keybindCatalog: [['keyPlay', 'Play / Pause', 39, 'Music']], keyName: c => 'Key ' + c, tr: s => s };
  vm.createContext(env); vm.runInContext(pick('function keyLastText()', 'function keybindPanel'), env);
  let v = env.keyLastText();
  assert.strictEqual(v.name, 'K');
  assert(v.meta.includes('Action: Play / Pause') && v.meta.includes('Code: 39') &&
    v.meta.includes('Source: physical'), 'meta: ' + v.meta);
  env.state.keyLast = { code: 85, name: '', action: '', time: '', source: 'simulated' };
  v = env.keyLastText();
  assert(v.meta.includes('No action') && v.meta.includes('Source: simulated'), 'no-action meta: ' + v.meta);
  env.state.keyLast = null;
  assert.strictEqual(env.keyLastText(), null);
}

// --- slider revert leak: drag away and back to start sends final ---
{
  const src = pick('function slider(label', 'function liveKey(');
  let nodes = [];
  const element = () => { const el = { style: {}, events: {}, children: [], classList: { add() {}, remove() {} },
    setAttribute() {}, setPointerCapture() {}, getBoundingClientRect: () => ({ left: 0, width: 100 }),
    addEventListener(k, fn) { this.events[k] = fn; } }; nodes.push(el); return el; };
  const env = { node: element, button: l => { const e = element(); return e; },
    append: (el, items) => el.children.push(...items), settingsDragging: false, Math, setTimeout, clearTimeout };
  vm.createContext(env); vm.runInContext(src, env);
  const sent = [], send = v => sent.push(v);
  const w = env.slider('Size', 50, 200, 0, send, send), rail = w.children[1].children[1];
  const ev = x => ({ clientX: x, clientY: 0, pointerId: 1, button: 0, preventDefault() {} });
  rail.events.pointerdown(ev(25)); rail.events.pointermove(ev(40)); // 80 live
  rail.events.pointermove(ev(25)); // back to 50, throttled
  rail.events.pointerup(ev(25)); // final must be sent despite == start
  assert.deepStrictEqual(sent, [80, 50], 'revert final not sent: ' + sent);
}

// --- optimistic setting revert on native reject, keep on success ---
async function optimistic() {
  const src = pick('var optPending={};', 'var CSS=');
  let reject = true, synced = 0;
  const env = { preview: false, connected: true, state: { settings: { hudSize: 100 } },
    safe: v => String(v == null ? '' : v), showStatus() {}, syncRows() { synced++; },
    main: {}, saveSession() {}, NativePanel: { close() {} }, render() {},
    call: () => reject ? Promise.reject(new Error('no')) : Promise.resolve(true),
    i18nPend: null, i18nPendAt: 0, i18nSync() {}, setTimeout, Promise };
  vm.createContext(env); vm.runInContext(src, env);
  env.command('setting', { key: 'hudSize', value: 140 });
  assert.strictEqual(env.state.settings.hudSize, 140, 'optimistic value not applied');
  await new Promise(r => setTimeout(r, 10));
  assert.strictEqual(env.state.settings.hudSize, 100, 'reject did not revert');
  assert(synced > 0, 'revert did not sync rows');
  reject = false;
  env.command('setting', { key: 'hudSize', value: 120 });
  await new Promise(r => setTimeout(r, 10));
  assert.strictEqual(env.state.settings.hudSize, 120, 'success must keep value');
}

// --- depSig completeness: gate keys extracted from row builders ---
{
  const lists = [...script.matchAll(/depSig\('([^']+)'\)/g)].map(m => m[1].split(','));
  assert(lists.length >= 2, 'depSig lists missing');
  const gateKeys = seg => {
    const keys = new Set();
    for (const st of seg.split(';')) {
      if (!/return/.test(st)) continue;
      for (const m of st.matchAll(/cfg\.([A-Za-z]\w*)/g)) keys.add(m[1]);
      for (const m of st.matchAll(/state\.settings\.([A-Za-z]\w*)/g)) keys.add(m[1]);
      for (const m of st.matchAll(/settings\|\|\{\}\)\.([A-Za-z]\w*)/g)) keys.add(m[1]);
    }
    return keys;
  };
  const page = pick('function settingsPage()', 'function ambient()');
  const rowSeg = page.slice(page.indexOf('settingRows.forEach'));
  for (const k of gateKeys(rowSeg))
    assert(lists[0].includes(k), 'settings depSig missing gate key ' + k);
  const row3d = pick('function row3d(', 'function renderLyrics3d');
  for (const k of gateKeys(row3d))
    assert(lists[1].includes(k), '3D depSig missing gate key ' + k);
}

// --- paintLetters: exact-output cache from quantized values + quality ---
{
  const env = { motionEnabled: () => true, root: { classList: { contains: () => false } },
    paintCache: new Map(), quality: 0,
    lyricLetter: p => ({ fill: p, glow: p, pulse: p, pre: 0 }) };
  vm.createContext(env);
  vm.runInContext(pick('function paintLetters(', 'function updateLyrics'), env);
  const mk = () => [{ frac: 0, el: { style: {} } }];
  const a = mk(), b = mk();
  env.paintLetters(a, 0.500, 1, 500, null);
  env.paintLetters(b, 0.501, 1, 500, null); // same quantized bucket
  assert.strictEqual(a[0].el.style.color, b[0].el.style.color, 'quantized color differs');
  assert.strictEqual(a[0].el.style.transform, b[0].el.style.transform, 'quantized transform differs');
  const before = a[0].el.style.transform;
  env.paintLetters(a, 0.500, 2, 500, null); // amp change must repaint
  assert.notStrictEqual(a[0].el.style.transform, before, 'amp change skipped by cache');
  const ck0 = a[0].ck;
  env.quality = 2;
  env.paintLetters(a, 0.500, 2, 500, null);
  assert.notStrictEqual(a[0].ck, ck0, 'quality not in cache key');
  assert(a[0].ck.endsWith('|2|0'), 'cache key lacks quality: ' + a[0].ck);
}

// --- duration bar helpers + tokens ---
{
  const env = { Math, Number, isFinite };
  vm.createContext(env);
  vm.runInContext(pick('function durFmt(', 'function durPaint('), env);
  assert.strictEqual(env.durFmt(0, true), '0:00');
  assert.strictEqual(env.durFmt(65000, true), '1:05');
  assert.strictEqual(env.durFmt(3723000, true), '1:02:03');
  assert.strictEqual(env.durFmt(65000, false), '--:--');
  assert.strictEqual(env.durFrac(150, 100), 1);
  assert.strictEqual(env.durFrac(-5, 100), 0);
  assert.strictEqual(env.durFrac(5, 0), 0);
  assert.strictEqual(env.durCancel(56), false);
  assert.strictEqual(env.durCancel(57), true);
  assert.deepStrictEqual({ ...env.durEnd(true, 10, 90) }, { commit: false, value: 10 });
  assert.deepStrictEqual({ ...env.durEnd(false, 10, 90) }, { commit: true, value: 90 });
  // Beta12: measured comet sprite replaces gradient comet/head/shimmer.
  for (const t of ['.durbar{', 'height:32px', 'rgba(255,255,255,.14)', 'font-variant-numeric:tabular-nums',
    'transform:scaleX(', 'cometSprite(durComet)', '.durbar.paused{opacity:.75}',
    '.durbar.buffering .dur-comet', 'new ResizeObserver', 'durW=',
    '.dur-clip{position:absolute;inset:0;overflow:hidden}', '@media(max-height:480px) and (orientation:landscape)',
    '.dur-rail{height:28px}', '.lm-no-motion .durbar.buffering .dur-comet', '.quality-light .durbar.buffering .dur-comet',
    'drag=false;seekTo(seek.value);', "seek.addEventListener('pointercancel'",
    "e.key==='Escape'&&durScrub", 'durCancel(e.clientY-durScrub.y)', 'seek.disabled=dur<=0',
    "append(left,[largeArt,durBar,controls])"])
    assert(html.includes(t), 'duration token missing ' + t);
  const fill = html.match(/\.dur-fill\{[^}]*\}/)[0];
  assert(!/lm-accent|lm-a|lm-b/.test(fill), 'elapsed fill must be white, not album colour: ' + fill);
}

// --- list FLIP Queue/Library/Search ---
for (const t of ['function flipCapture(scope)', 'function flipPlay(scope,old)',
  'Math.min(idx,12)*24', 'duration:280', 'scaleY(.55)', 'flipCapture(main)',
  'flipPlay(main,listFlip)', 'flipCapture(oldQ)', 'flipPlay(q,qFlip)',
  'flipCapture(host)', 'flipPlay(host,libFlip)', "bar.dataset.fid='lib:'+name",
  'w.dataset.fid=mode+\':\'+t.id'])
  assert(html.includes(t), 'FLIP token missing ' + t);
assert(/function flipCapture\(scope\)\{if\(!scope\|\|!motionEnabled\(\)\)return null;/.test(html),
  'FLIP must respect reduced motion');

// --- Special preview scrub command format ---
for (const t of ["namedCommand('specialPreviewProgress',String(spSel),pct)",
  "command('setting',{key:'specialEnvPreview',value:spSel+1})",
  "scrubIn.setAttribute('aria-label','Preview progress')", 'spPreviewPct'])
  assert(html.includes(t), 'preview scrub token missing ' + t);

optimistic().then(() => {
  console.log('beta1910_beta11_webui_smoke OK (webui ' + Buffer.byteLength(html, 'utf8') + '/610000, i18n ' + EN.length + ')');
}).catch(e => { console.error(e); process.exit(1); });
