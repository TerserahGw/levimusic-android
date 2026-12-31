// 1.9.10 Beta10 WebUI smoke: slider live preview, in-place rows,
// Discord tab, romanization binding, lyric weights/cap, username
// i18n protection, popup direction, session queue scroll, caches.
// Optional argv[2] = alternate index.html path (guard-failure proof).
const fs = require('fs'), vm = require('vm'), assert = require('assert'), zlib = require('zlib');
const html = fs.readFileSync(process.argv[2] || 'webui/index.html', 'utf8');
assert(Buffer.byteLength(html, 'utf8') < 592000, 'webui over 592000 budget');
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
const pick = (a, b) => { const i = script.indexOf(a); assert(i >= 0, 'missing ' + a); return script.slice(i, b ? script.indexOf(b, i) : i + 400); };

// --- i18n: new Discord strings translated in all 11 non-English dicts ---
const EN = JSON.parse(html.match(/var I18N_EN=(\[[\s\S]*?\]);\nvar I18N_DATA=/)[1]);
const RAW = JSON.parse(html.match(/var I18N_DATA=(\{[\s\S]*?\});\nvar i18nLang=/)[1]);
const NEW = ['Retry connection', 'cover rejected', 'sent, unconfirmed', 'echo:',
  'cover stored', 'no cover', 'timestamps stored', 'no timestamps', 'fallback',
  'retrying', 'waiting for activity', 'Discord waiting for stable launch',
  'Discord disabled after a crash in this version', 'toggle off/on to retry',
  'frame rejected', 'Discord unavailable', 'Active (Playing)',
  'Needs the Discord app logged in with activity sharing on. Listening = music, Playing = game.'];
for (const k of NEW) assert(EN.includes(k), 'EN missing ' + k);
for (const c of Object.keys(RAW)) {
  const parts = zlib.gunzipSync(Buffer.from(RAW[c], 'base64')).toString('utf8').split('\u0001');
  assert.strictEqual(parts.length, EN.length, c + ' count');
  for (const k of NEW) { const v = parts[EN.indexOf(k)]; assert(v && v !== k, c + ' untranslated ' + k); }
}

// --- username never translated (dictionary-word username "Music") ---
{
  const slice = script.slice(script.indexOf('var I18N_CODES='), script.indexOf('\nfunction node('));
  const ctx = { console, Promise, Map, WeakMap, Uint8Array, Date, Number, String,
    navigator: { languages: ['id'], language: 'id' },
    state: { settings: {}, profiles: [{ name: 'Music' }] }, root: null,
    document: { body: {}, documentElement: {} }, NodeFilter: { SHOW_TEXT: 4 },
    stripHlPlace: () => {}, atob: () => 'x', Blob: class {}, DecompressionStream: class {}, Response: class {} };
  vm.createContext(ctx); vm.runInContext(slice, ctx);
  ctx.i18nMap = new Map([['Music', 'Musik'], ['Delete', 'Hapus'],
    ['Active profile', 'Profil aktif'], ['Switch profile', 'Ganti profil'],
    ['All profiles:', 'Semua profil:']]);
  ctx.i18nPrefix = [];
  assert.strictEqual(ctx.tr('Music'), 'Music', 'popup title username translated');
  assert.strictEqual(ctx.tr('Delete Music?'), 'Hapus Music?', 'Delete <name> username translated');
  const aria = ctx.tr('Active profile Music. Switch profile');
  assert(aria.includes('Music') && !aria.includes('Musik'), 'aria-label username translated: ' + aria);
  const off = ctx.tr('Music: 12 MB · All profiles: 30 MB');
  assert(off.startsWith('Music:') && !off.includes('Musik'), 'offline line username translated: ' + off);
  // discord suffix translation through the same tr()
  ctx.i18nMap.set('cover rejected', 'sampul ditolak');
  ctx.i18nMap.set('Status: ', 'Status: ');
  assert.strictEqual(ctx.discordText('Active (Listening) (cover rejected)'),
    'Status: Active (Listening) (sampul ditolak)');
}

// --- slider: throttled live (same fn), exact final, cancel restores ---
{
  const src = pick('function slider(label', 'function liveKey(');
  let nodes = [];
  const element = () => { const el = { style: {}, events: {}, children: [], classList: { add() {}, remove() {} },
    setAttribute() {}, setPointerCapture() {}, getBoundingClientRect: () => ({ left: 0, width: 100 }),
    addEventListener(k, fn) { this.events[k] = fn; } }; nodes.push(el); return el; };
  const env = { node: element, button: (l, fn) => { const e = element(); e.click = fn; return e; },
    append: (el, items) => el.children.push(...items), settingsDragging: false, Math, setTimeout, clearTimeout };
  vm.createContext(env); vm.runInContext(src, env);
  const sent = [], send = v => sent.push(v);
  const w = env.slider('Size', 50, 200, 0, send, send), rail = w.children[1].children[1];
  const ev = x => ({ clientX: x, clientY: 0, pointerId: 1, button: 0, preventDefault() {} });
  rail.events.pointerdown(ev(25)); rail.events.pointermove(ev(40)); // 80 live immediately
  rail.events.pointermove(ev(45)); // 90 throttled (<50ms)
  assert.deepStrictEqual(sent, [80], 'live not throttled/changed-only: ' + sent);
  rail.events.pointerup(ev(45)); // exact final commit once
  assert.deepStrictEqual(sent, [80, 90], 'final commit not exact: ' + sent);
  const sent2 = [], send2 = v => sent2.push(v);
  const w2 = env.slider('Size', 90, 200, 0, send2, send2), rail2 = w2.children[1].children[1];
  rail2.events.pointerdown(ev(45)); rail2.events.pointermove(ev(60)); // 120 live
  rail2.events.pointercancel(ev(60)); // restore start 90
  assert.deepStrictEqual(sent2, [120, 90], 'cancel did not restore: ' + sent2);
  assert.strictEqual(typeof w._set, 'function', 'slider _set for in-place sync missing');
}
for (const t of ['liveKey(k)?send:null', "command('discordRetry','')", 'discord-status i18n-skip',
  'row-disabled', "key:'romanizeLyrics'", 'queueScroll:Math.round(sideScroll.queue||0)',
  'state.profiles,state.activeProfile]', 'e.effDomainRadius,e.effHeroDistance',
  'paintCache', 'trCache', 'settingsRevCache', 'syncRows(main)', 'flipRows(main,flipOld)',
  "'hud','hudTheme','hudCardShape','hudSize'", 'Music reactive 120%+',
  'need<=below?true:need<=above?false:below>=above', 'sheet.contains(lastAnchor.el)'])
  assert(html.includes(t), 'missing token ' + t);
assert(!/roman=!roman;rb\.classList/.test(html) || html.includes("key:'romanizeLyrics'"),
  'roman toggle not bound to romanizeLyrics');

// --- lyric weights + last-word cap + reactive threshold (evaluated) ---
{
  const ctx = { Math, Array, String, Number };
  vm.createContext(ctx);
  vm.runInContext([pick('function lyricW(', 'function splitInto('),
    pick('function lyricWordP(', 'function lyricClock(')].join('\n'), ctx);
  assert(ctx.lyricWeight('aeiou') > ctx.lyricWeight('bcdfg'), 'vowel weight not above consonant');
  assert(ctx.lyricWeight('あいうえお') > ctx.lyricWeight('bcdfg'), 'CJK weight not above consonant');
  assert(html.includes('Math.min(wEnd,w.start+Math.max(1400,w.n*260+600))'), 'last-word cap missing');
  assert(html.includes('total*115'), 'line-only sung cap missing');
  const capEnd = Math.min(20000, 1000 + Math.max(1400, ctx.lyricWeight('home') * 260 + 600));
  assert.strictEqual(ctx.lyricWordP(capEnd, 1000, capEnd, capEnd, ctx.lyricWeight('home')), 1,
    'capped last word does not finish at cap');
  const env = { envValue: () => 100, spKey: () => 'k' };
  vm.createContext(env); vm.runInContext(pick('function spReactive(', 'function spLive('), env);
  assert.strictEqual(env.spReactive(0), false, 'default 100% must not pass reactive filter');
  env.envValue = () => 150;
  assert.strictEqual(env.spReactive(0), true, '150% must pass reactive filter');
}
console.log('beta1910_webui_beta10_smoke OK (webui ' + Buffer.byteLength(html, 'utf8') + '/592000)');
