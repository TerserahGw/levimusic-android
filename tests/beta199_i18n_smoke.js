// Beta19 i18n smoke (Beta18 Language base; Beta19 adds repeated
// immediate switching, guarded by feature tokens once they land):
// 12 languages, dictionary completeness, detection, fallback,
// Advanced > Language wiring, user-content skip.
const fs = require('fs');
const path = require('path');
const root = path.join(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'webui/index.html'), 'utf8');
const native = fs.readFileSync(path.join(root, 'src/LeviMusic.cpp'), 'utf8');
function assert(c, m) { if (!c) { console.error('FAIL', m); process.exit(1); } }

// Extract dictionary literals.
const enMatch = html.match(/var I18N_EN=(\[[\s\S]*?\]);\nvar I18N_DATA=/);
assert(enMatch, 'I18N_EN literal missing');
const EN = JSON.parse(enMatch[1]);
const dataMatch = html.match(/var I18N_DATA=(\{[\s\S]*?\});\nvar i18nLang=/);
assert(dataMatch, 'I18N_DATA literal missing');
const zlib = require('zlib');
const RAW = JSON.parse(dataMatch[1]);
const DATA = {};
for (const c of Object.keys(RAW)) DATA[c] = zlib.gunzipSync(Buffer.from(RAW[c], 'base64')).toString('utf8');
const codes = ['id', 'es', 'pt', 'ja', 'ko', 'ru', 'de', 'fr', 'tr', 'zh', 'hi'];
assert(EN.length >= 1400, 'dictionary too small: ' + EN.length);
for (const c of codes) {
  assert(typeof RAW[c] === 'string' && RAW[c].length > 1000, 'missing language ' + c);
  const parts = DATA[c].split('\u0001');
  assert(parts.length === EN.length, c + ' entries ' + parts.length + ' != ' + EN.length);
  assert(parts.every(p => p === '' || p.trim()), c + ' has blank-but-not-empty entries'); // '' = English fallback (Beta10: saves ~9.5KB, identical output)
  const changed = parts.filter((p, i) => p !== EN[i]).length;
  assert(changed / EN.length > 0.8, c + ' only ' + changed + ' translated');
}
// Core UI strings present and translated in every language.
for (const key of ['Home', 'Search', 'Library', 'Settings', 'Lyrics', 'Up next',
                   '3D Lyrics', 'Language', 'Interface language', 'Auto (system)']) {
  const i = EN.indexOf(key);
  assert(i >= 0, 'core key missing: ' + key);
  for (const c of codes) {
    const v = DATA[c].split('\u0001')[i];
    assert(v && v !== key, c + ' core key untranslated: ' + key);
  }
}
// Wiring tokens.
for (const t of ['I18N_CODES', 'i18nDetect', 'i18nResolve', 'i18nLoad', 'i18nWatch',
                 'i18nSync', "allSettings.set(\"uiLanguage\"",
                 "['Language','Follows your device language when set to Auto.',['uiLanguage']]",
                 "['Advanced',['Language','Account','Discord Rich Presence','Engine & connection','Keybinds']]",
                 'track-row|tile|track-meta|art-caption|lyric-line|lyrics-scroll|sp-card',
                 'navigator.languages']) {
  assert(html.includes(t), 'webui missing ' + t);
}
for (const t of ['{"uiLanguage","Language (0 Auto, 1-12)",6,0,12,false}',
                 'uiLanguage_=std::clamp', 'if(k=="uiLanguage")return uiLanguage_;']) {
  assert(native.includes(t), 'native missing ' + t);
}
// Detection logic replicated: unsupported -> en, in -> id, pt-BR -> pt.
function detect(list) {
  const CODES = ['en','id','es','pt','ja','ko','ru','de','fr','tr','zh','hi'];
  for (const raw of list) {
    let c = String(raw).toLowerCase().split('-')[0];
    if (c === 'in') c = 'id';
    if (c === 'pt') return 'pt';
    if (c === 'zh') return 'zh';
    if (CODES.indexOf(c) >= 0) return c;
  }
  return 'en';
}
assert(detect(['id-ID']) === 'id', 'detect id');
assert(detect(['in']) === 'id', 'detect legacy in');
assert(detect(['pt-BR']) === 'pt', 'detect pt-BR');
assert(detect(['zh-Hans-CN']) === 'zh', 'detect zh');
assert(detect(['ar-EG']) === 'en', 'fallback en');
assert(detect([]) === 'en', 'fallback empty');
console.log('beta199_i18n_smoke OK Beta19 (' + EN.length + ' keys x 12 languages)');

// --- Beta21 execution harness: first-open async load regression ---
// Slice the real i18n block into a vm with a deferred decompress:
// i18nSync() starts the load, an intermediate rebuilt render calls
// i18nApply(true) (clearing i18nDirty before the dictionary lands),
// then the load resolves. The completion apply must still translate.
// Also covers switching, English restore and Auto (cached) restore.
(async () => {
  const vm = require('vm');
  const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
  const slice = script.slice(script.indexOf('var I18N_CODES='),
                             script.indexOf('\nfunction node('));
  const deferreds = [];
  const textNode = { nodeType: 3, nodeValue: 'Settings', parentElement: null };
  const body = { nodeType: 1, className: '', parentElement: null };
  const rootEl = { nodeType: 1, className: '', parentElement: body,
                   getAttribute: () => null, querySelectorAll: () => [] };
  textNode.parentElement = rootEl;
  const ctx = {
    console, Promise, Map, WeakMap, Uint8Array, Date, Number, String,
    navigator: { languages: ['id-ID'], language: 'id-ID' },
    state: { settings: { uiLanguage: 2 } }, // 2 = Bahasa Indonesia
    root: rootEl,
    document: { body, documentElement: {},
      createTreeWalker: () => { let done = false;
        return { nextNode: () => { if (done) return null; done = true;
                                  return textNode; },
                 currentNode: textNode }; } },
    NodeFilter: { SHOW_TEXT: 4 },
    stripHlPlace: () => {},
    atob: () => 'x',
    Blob: class { stream() { return { pipeThrough: () => ({}) }; } },
    DecompressionStream: class {},
    Response: class { text() { return new Promise(res => deferreds.push(res)); } },
  };
  vm.createContext(ctx);
  vm.runInContext(slice, ctx);
  const dict = word => ctx.I18N_EN.map(k => k === 'Settings' ? word : k).join('\u0001');
  const tick = async () => { for (let i = 0; i < 5; i++) await Promise.resolve(); };

  // First open: load pending, intermediate rebuilt render, then resolve.
  ctx.i18nSync();
  assert(deferreds.length === 1, 'Beta21 harness: load not started');
  ctx.i18nApply(true); // rebuilt render clears i18nDirty pre-load
  assert(textNode.nodeValue === 'Settings', 'Beta21 harness: premature translate');
  deferreds.shift()(dict('PengaturanX'));
  await tick();
  assert(textNode.nodeValue === 'PengaturanX',
    'Beta21 first-open: UI stayed English after async load, got ' + textNode.nodeValue);
  assert(ctx.document.documentElement.lang === 'id', 'Beta21 first-open: lang not id');

  // Switch to Spanish (3): same deferred path with a live dictionary.
  ctx.state.settings.uiLanguage = 3;
  ctx.i18nSync();
  ctx.i18nApply(true);
  assert(deferreds.length === 1, 'Beta21 harness: es load not started');
  deferreds.shift()(dict('AjustesX'));
  await tick();
  assert(textNode.nodeValue === 'AjustesX',
    'Beta21 switching: es not applied, got ' + textNode.nodeValue);

  // English restore (1): original labels come back.
  ctx.state.settings.uiLanguage = 1;
  ctx.i18nSync();
  await tick();
  assert(textNode.nodeValue === 'Settings',
    'Beta21 English restore failed, got ' + textNode.nodeValue);

  // Auto (0) with id-ID system language: cached id applies again.
  ctx.state.settings.uiLanguage = 0;
  ctx.i18nSync();
  await tick();
  assert(textNode.nodeValue === 'PengaturanX',
    'Beta21 Auto restore failed, got ' + textNode.nodeValue);
  console.log('beta199_i18n_smoke OK Beta21 first-open/switch/Auto/English harness');
})().catch(e => { console.error('FAIL', e && e.message || e); process.exit(1); });
