// Aurelis Lyra 1.9.9 Beta9 "Incursion Impact" — Special Environment WebUI smoke.
// Beta9: Incursion card/banner say SKY EVENT / two planets (no domain
// radius), diag carries planet separation/impact/quad split.
// Beta5: stable render signature (volatile diagnostics excluded, no
// 650ms rebuild), in-place banner/diag text, scroll/focus/slider-drag
// preservation, and Cosmetic Studio session persistence. The 233-key
// contract is unchanged; webui is 303834 bytes, over the old 302000
// budget (guard here raised to 316000 in Beta11 (was 308000); other guards are the parent's).
// Keys contract (native must register the same):
//   specialEnvEnabled  bool, default false (1.9.10 Beta1: master off by default)
//   specialEnvPreview  int via command('setting'): 0=stop, 1..31=preview index+1
//   Beta2 globals (LUXURY STAGE): specialAnchorMode 0 [World,Follow,Orbit],
//     specialFollowDistance 18 [8,32] (native clamp 6..48),
//     specialFestivity 100 [0,200], specialGlowLuxury 100 [0,200],
//     specialIntro/specialChorusMoment/specialFloorReflection/
//     specialCoverColor bool true (stored native as 1),
//     specialAnimSpeed 100 [25,200]
//   Beta3 domain globals: specialDomain bool true (stored native as 1),
//     specialDomainRadius 100 [50,300], specialHeroDistance 100 [50,300]
//     (Beta6: untouched follows per-quality default 100/150/200/250
//     via native effective display value; spec default stays 100),
//     specialPerimeterWave/specialFootsteps bool true (stored native as 1)
//   per env i=0..29: sp{i}Int 100 [0,200], sp{i}Col 0 [Theme,Warm,Cool,Vivid,Pastel,Mono],
//     sp{i}Spd 100 [0,200], sp{i}Beat 100 [0,200], sp{i}Size 100 [25,250],
//     sp{i}Dist 100 [50,200], sp{i}Part 100 [0,200]
//   state.specialEnv (native, optional): {active,envName,song,held}
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(__dirname + '/../webui/index.html', 'utf8');
new vm.Script(html.match(/<script>([\s\S]+)<\/script>/)[1]); // syntax
assert(Buffer.byteLength(html, 'utf8') < 612000, 'webui over 612000 budget');
console.log('webui bytes:', Buffer.byteLength(html, 'utf8'), '(budget 612000, raised 584000->612000 in 1.9.10 Beta5)');

const lines = html.split('\n');
const pick = (prefix) => {
  const line = lines.find((l) => l.startsWith(prefix));
  assert(line, 'missing line: ' + prefix);
  return line;
};

// --- Evaluate the packed data + helpers exactly as shipped ---
const commands = [];
const ctx = {
  state: {},
  command: (action, value) => commands.push([action, value]),
  render: () => {},
  allSettings: new Map(),
  root: null,
  main: null,
  studioScroll: {}, studioCategory: 'all', studioRenderedCategory: '', studioScrollHold: '',
  envValue: (k) => (ctx.state.settings || {})[k],
};
vm.createContext(ctx);
vm.runInContext([
  pick('var spSel=0,spPreview=-1,spPreviewVerse=false,spPreviewPct=50,spScrubAt=0;'),
  pick('var spData='),
  pick('var spSuffix='),
  pick('function spKey('),
  pick('function spMatch('),
  pick('function spLive('),
  pick('function spStopPreview('),
  pick('function spTogglePreview('),
  pick('function spAnchor('),
  pick('function spDiag('),
  pick('function spSig('),
  pick('function spBannerText('),
  pick('function spLiveUpdate('),
  pick('var studioCategory='), // carries studioScrollFor helper
  pick('function studioCapture('),
].join('\n'), ctx);

// --- Exactly the 31 fixed pairings, in order ---
const expected = [
  ['Moonlight Sonata', 'Beethoven', 'Moonlight Piano'],
  ['River Flows in You', 'Yiruma', 'Sakura Piano'],
  ['Canon in D', 'Pachelbel', 'Wedding Aisle'],
  ['Interstellar Main Theme', 'Hans Zimmer', 'Event Horizon'],
  ["He's a Pirate", 'Klaus Badelt', 'Storm Deck'],
  ['Experience', 'Ludovico Einaudi', 'Rising Tide'],
  ['Fly Me to the Moon', 'Frank Sinatra', 'Lunar Orbit'],
  ['Space Oddity', 'David Bowie', 'Planet Drift'],
  ['Bohemian Rhapsody', 'Queen', 'Opera Stage'],
  ['Take On Me', 'a-ha', 'Sketch World'],
  ['Blinding Lights', 'The Weeknd', 'Neon Highway'],
  ['Levitating', 'Dua Lipa', 'Disco Orbit'],
  ['As It Was', 'Harry Styles', 'Golden Carousel'],
  ['Anti-Hero', 'Taylor Swift', 'Midnight Mirror'],
  ['Flowers', 'Miley Cyrus', 'Bloom Field'],
  ['Perfect', 'Ed Sheeran', 'Starlight Dance'],
  ['Someone Like You', 'Adele', 'Rainy Piano'],
  ['Viva la Vida', 'Coldplay', 'Fallen Kingdom'],
  ['Counting Stars', 'OneRepublic', 'Star Vault'],
  ['Demons', 'Imagine Dragons', 'Ember Heart'],
  ['Believer', 'Imagine Dragons', 'Pain Forge'],
  ['Happier', 'Marshmello & Bastille', 'Paper Sky'],
  ['Faded', 'Alan Walker', 'Lost City'],
  ['On My Way', 'Alan Walker', 'Desert Road'],
  ['Let It Go', 'Idina Menzel', 'Ice Palace'],
  ['Under the Sea', 'Samuel E. Wright', 'Coral Stage'],
  ['A Whole New World', 'Peabo Bryson & Regina Belle', 'Magic Carpet'],
  ['Remember Me', 'Miguel & Benjamin Bratt', 'Marigold Bridge'],
  ["We Don't Talk About Bruno", 'Encanto Cast', 'Casita Rooms'],
  ['Golden', 'HUNTR/X', 'Golden Stage'],
  ['The End Of The World', 'Sienna Spiro', 'Incursion'],
];
assert.strictEqual(ctx.spData.length, 31, 'must be exactly 31 special environments');
ctx.spData.forEach((e, i) => {
  assert.deepStrictEqual([e[0], e[1], e[2]], expected[i], 'pairing ' + i);
  assert(Number.isInteger(e[3]) && e[3] >= 0 && e[3] < 360, 'hue param ' + i);
});
assert.strictEqual(new Set(ctx.spData.map((e) => e[3])).size, 31, 'distinct hue per card art');

// --- Search filter logic (title / artist / env name) ---
const count = (q) => ctx.spData.filter((e) => ctx.spMatch(e, q)).length;
assert.strictEqual(count(''), 31);
assert.strictEqual(count('moonlight'), 1);
assert.strictEqual(count('yiruma'), 1);
assert.strictEqual(count('sakura piano'), 1);
assert.strictEqual(count('bruno'), 1);
assert.strictEqual(count('imagine dragons'), 2);
assert.strictEqual(count('alan walker'), 2);
assert.strictEqual(count('golden'), 2);
assert.strictEqual(count('zzz-no-match'), 0);

// --- Settings registration: master default on + 7 keys per env ---
const regStart = html.indexOf("allSettings.set('specialEnvEnabled'");
const regEnd = html.indexOf('\nnewEnvs.forEach(function(e){var k=e[5];');
assert(regStart > 0 && regEnd > regStart, 'special settings registration block');
vm.runInContext(html.slice(regStart, regEnd), ctx);
const spec = (k) => ctx.allSettings.get(k);
assert.deepStrictEqual(Array.from(spec('specialEnvEnabled')), ['specialEnvEnabled', 'Special Environment', false],
  'master toggle default off (1.9.10 Beta1)');
assert.deepStrictEqual(Array.from(spec('specialEnvPreview').slice(2)), [0, 31, 0], 'preview spec 0..31');
const suffixes = ['Int', 'Col', 'Spd', 'Beat', 'Size', 'Dist', 'Part'];
assert.deepStrictEqual(Array.from(ctx.spSuffix), suffixes);
const ranges = { Int: [100, 200, 0], Spd: [100, 200, 0], Beat: [100, 200, 0], Size: [100, 250, 25], Dist: [100, 200, 50], Part: [100, 200, 0] };
for (let i = 0; i < 31; i++) {
  suffixes.forEach((suf, j) => {
    const key = 'sp' + i + suf;
    assert.strictEqual(ctx.spKey(i, j), key);
    assert(spec(key), 'missing spec ' + key);
    if (suf === 'Col') {
      assert.strictEqual(spec(key)[2], 0, key + ' default Theme');
      assert.deepStrictEqual(Array.from(spec(key)[3]), ['Theme', 'Warm', 'Cool', 'Vivid', 'Pastel', 'Mono'], key + ' choices');
    } else {
      assert.deepStrictEqual(Array.from(spec(key).slice(2)), ranges[suf], key + ' default/range');
    }
  });
}
assert.strictEqual([...ctx.allSettings.keys()].filter((k) => /^sp\d+(Int|Col|Spd|Beat|Size|Dist|Part)$/.test(k)).length, 217,
  '31 envs x 7 settings');

// --- Beta2 + Beta3 global settings: exact specs/defaults (233 keys) ---
assert.deepStrictEqual(JSON.parse(JSON.stringify(spec('specialAnchorMode').slice(2))), [0, ['World', 'Follow', 'Orbit']], 'anchor mode spec');
assert.deepStrictEqual(Array.from(spec('specialFollowDistance').slice(2)), [18, 32, 8], 'follow distance spec');
assert.deepStrictEqual(Array.from(spec('specialFestivity').slice(2)), [100, 200, 0], 'festivity spec');
assert.deepStrictEqual(Array.from(spec('specialGlowLuxury').slice(2)), [100, 200, 0], 'glow luxury spec');
assert.deepStrictEqual(Array.from(spec('specialAnimSpeed').slice(2)), [100, 200, 25], 'anim speed spec');
for (const k of ['specialIntro', 'specialChorusMoment', 'specialFloorReflection', 'specialCoverColor'])
  assert.strictEqual(spec(k)[2], true, k + ' default on');
assert.deepStrictEqual(Array.from(spec('specialDomainRadius').slice(2)), [100, 300, 50], 'domain radius spec');
assert.deepStrictEqual(Array.from(spec('specialHeroDistance').slice(2)), [100, 300, 50], 'hero distance spec');
for (const k of ['specialDomain', 'specialPerimeterWave', 'specialFootsteps'])
  assert.strictEqual(spec(k)[2], true, k + ' default on');
const globalKeys = ['specialAnchorMode', 'specialFollowDistance', 'specialFestivity',
  'specialGlowLuxury', 'specialIntro', 'specialChorusMoment',
  'specialFloorReflection', 'specialCoverColor', 'specialAnimSpeed',
  'specialDomain', 'specialDomainRadius', 'specialHeroDistance',
  'specialPerimeterWave', 'specialFootsteps'];
assert.strictEqual(globalKeys.filter((k) => spec(k)).length, 14, '9 Beta2 + 5 Beta3 globals registered');
assert.strictEqual([...ctx.allSettings.keys()].filter((k) => k.startsWith('special') || /^sp\d/.test(k)).length, 233,
  'master + preview + 14 globals + 217 per-env = 233');

// --- Preview command + stop semantics (master explicitly on) ---
ctx.state = { settings: { specialEnvEnabled: true } };
commands.length = 0;
ctx.spTogglePreview(4);
const norm=(v)=>JSON.parse(JSON.stringify(v));
assert.deepStrictEqual(norm(commands), [['setting', { key: 'specialEnvPreview', value: 5 }]], 'preview sends idx+1');
assert.strictEqual(ctx.spPreview, 4);
assert.strictEqual(ctx.spSel, 4, 'preview also selects the card');
ctx.spTogglePreview(4);
assert.deepStrictEqual(norm(commands[1]), ['setting', { key: 'specialEnvPreview', value: 0 }], 'toggle off sends 0');
assert.strictEqual(ctx.spPreview, -1);
ctx.spTogglePreview(29);
ctx.spStopPreview();
assert.deepStrictEqual(norm(commands[3]), ['setting', { key: 'specialEnvPreview', value: 0 }], 'stop sends 0');
const sent = commands.length;
ctx.spStopPreview();
assert.strictEqual(commands.length, sent, 'stop is idempotent when nothing previewing');

// --- Active indicator from state.specialEnv (defensive when absent) ---
ctx.state = {};
assert.strictEqual(ctx.spLive(0), false, 'absent state.specialEnv is safe');
ctx.state = { specialEnv: { active: true, envName: 'Ice Palace', song: 'Let It Go', held: true } };
assert.strictEqual(ctx.spLive(24), true, 'live by envName/song');
assert.strictEqual(ctx.spLive(0), false);
ctx.state = { specialEnv: { active: false, envName: 'Ice Palace', song: 'Let It Go', held: false } };
assert.strictEqual(ctx.spLive(24), false, 'inactive is not live');

// --- Studio wiring: category tab, search, cards, preview panel, stop hooks ---
for (const token of [
  "['special','sparkle','Special Environment']",           // category tab in studio types
  "special?'Search song, artist or environment'",          // searchable
  'spMatch(item,q)',                                       // search uses spMatch
  "'studio-env-card sp-card'",                             // cards
  "'sp-preview-btn'",                                      // preview button per card
  'spTogglePreview(i)',
  'SPECIAL ENVIRONMENT PREVIEW',
  'FIXED PAIRING',
  "studioSwitch('Special Environment',envValue('specialEnvEnabled')===true",
  'envControl(spKey(spSel,j))',                            // per-env settings in preview panel
  'special?spPreviewPanel():studioPreview(selected)',
  "if(x[0]!=='special')spStopPreview();studioCategory=x[0]", // leaving category stops preview
  "function syncStudio(){if(page!=='cosmetic'||player)spStopPreview();", // leaving page/player stops
  "if(page!=='cosmetic'||studioCategory!=='special')spStopPreview();",   // render hook backstop
  'spSig()',                                               // render sig tracks stable fields only
  "'Active: '+(se.envName||'Special Environment')",        // active banner
  "se.held?'Held':'Active'",
  'linear-gradient(145deg,hsl(',                           // gradient card art from hue
  '.sp-preview-btn{flex:none;width:78px;height:30px',      // fixed-size preview button
  '.sp-card .studio-env-meta strong,.sp-card .studio-env-meta small{max-width:100%;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}',
  '.studio-browser-head{position:relative;flex:none;',     // glass header stays above scrolling list
  '.studio-grid{flex:1;min-height:0;',                     // list scrolls below header
  "'LUXURY STAGE'",                                        // Beta2 global controls section
  "['World','Follow','Orbit'].forEach",                    // anchor mode buttons
  "envSet('specialAnchorMode',j)",                         // anchor mode sends setting
  "['specialFollowDistance','specialFestivity','specialGlowLuxury','specialIntro','specialChorusMoment','specialFloorReflection','specialCoverColor','specialAnimSpeed']",
  'function spAnchor(',                                    // anchor label helper
  'function spDiag(',                                      // diagnostics line (defensive)
  "spAnchor(se.anchorMode!=null?se.anchorMode:envValue('specialAnchorMode'))",
  // Beta3 domain controls: keys wired into the studio panel.
  "'specialDomain'", "'specialDomainRadius'", "'specialHeroDistance'",
  "'specialPerimeterWave'", "'specialFootsteps'",
]) assert(html.includes(token), 'missing token: ' + token);
assert(/DOMAIN/.test(html), 'missing DOMAIN section label');

// Fixed pairing: no add/edit/remove UI for special envs.
for (const bad of ['spAdd', 'spRemove', 'spEdit', 'specialEnvAdd', 'specialEnvRemove'])
  assert(!html.includes(bad), 'fixed pairing must not expose ' + bad);


// --- Beta5: stable signature excludes volatile diagnostics ---
const baseEnv = { active: true, envName: 'Ice Palace', song: 'Let It Go', artist: 'Idina Menzel',
  held: false, preview: false, master: true, index: 24, anchorMode: 0,
  phase: 1, quads: 100, anchorDistance: 12.5, chorus: 40, material: 'ice',
  domainCenter: [1, 2, 3], domainRadius: 18, heroQuads: 10, domainQuads: 20,
  particleQuads: 30, toastSeq: 7, toastTitle: 'T', toastSub: 'S' };
ctx.state = { specialEnv: { ...baseEnv } };
const sig0 = JSON.stringify(ctx.spSig());
for (const vol of [{ phase: 2 }, { quads: 999 }, { anchorDistance: 99 }, { chorus: 100 },
                   { material: 'snow' }, { domainCenter: [9, 9, 9] }, { domainRadius: 42 },
                   { heroQuads: 1 }, { domainQuads: 2 }, { particleQuads: 3 }]) {
  ctx.state = { specialEnv: { ...baseEnv, ...vol } };
  assert.strictEqual(JSON.stringify(ctx.spSig()), sig0,
    'volatile ' + Object.keys(vol)[0] + ' must not change the render signature');
}
for (const stable of [{ active: false }, { envName: 'Other' }, { song: 'Other' }, { held: true },
                      { preview: true }, { master: false }, { index: 3 }, { anchorMode: 2 },
                      { toastSeq: 8 }]) {
  ctx.state = { specialEnv: { ...baseEnv, ...stable } };
  assert.notStrictEqual(JSON.stringify(ctx.spSig()), sig0,
    'stable ' + Object.keys(stable)[0] + ' must change the render signature');
}
ctx.state = {};
assert.strictEqual(JSON.stringify(ctx.spSig()), JSON.stringify([undefined, undefined, undefined,
  undefined, undefined, undefined, undefined, undefined, undefined, undefined, undefined, undefined,
  undefined, undefined, undefined, undefined, undefined])
  .replace(/undefined/g, 'null'), 'absent specialEnv is a stable empty signature');
// Cosmetic sig segment: no whole specialEnv, no studioQuery (typing filters in place).
const renderLine = pick('function render(force)');
assert(!renderLine.includes('state.specialEnv||null'), 'whole specialEnv must leave the render sig');
assert(renderLine.includes("page==='cosmetic'?[studioCategory,studioStatus,studioSelected,stableSettings(),spSel,spPreview,spSig()]"),
  'cosmetic sig uses spSig() and excludes studioQuery');
assert(renderLine.includes('spLiveUpdate();'), 'poll updates banner/diag in place');
assert(renderLine.includes("if(!force&&(page==='settings'||page==='cosmetic')&&(settingsDragging||main.querySelector('input:active')))return;"),
  'cosmetic slider drag guards rebuild like settings');
assert(renderLine.includes("page==='search'||page==='library'||page==='cosmetic'"),
  'cosmetic search focus is restored after a rebuild');
assert(renderLine.includes("studioCapture();glassPrune(main);var flipOld=staySet?rowTops(main):null,listFlip="),
  'studio scroll is captured before a rebuild replaces the DOM');

// --- Beta5: banner/diag text updates in place (same nodes) ---
const dot = { className: '' }, bannerSpan = { className: '', textContent: '' };
const banner = { children: [dot, bannerSpan] };
const diag = { textContent: '' };
ctx.root = { querySelector: (q) => (q === '.sp-banner' ? banner : q === '.sp-diag' ? diag : null) };
ctx.state = { settings: {}, specialEnv: { ...baseEnv } };
ctx.spLiveUpdate();
assert.strictEqual(dot.className, 'state-dot on');
assert.strictEqual(bannerSpan.className, 'sp-live');
assert(bannerSpan.textContent.includes('Active: Ice Palace'), bannerSpan.textContent);
assert(diag.textContent.includes('chorus=40') && diag.textContent.includes('hq=10'), diag.textContent);
ctx.state = { settings: {}, specialEnv: { ...baseEnv, chorus: 88, heroQuads: 77, anchorDistance: 3 } };
ctx.spLiveUpdate();
assert(diag.textContent.includes('chorus=88') && diag.textContent.includes('hq=77'),
  'diag text follows volatile values in place: ' + diag.textContent);
ctx.state = { settings: { specialEnvEnabled: false }, specialEnv: { active: false, anchorMode: 1 } };
ctx.spLiveUpdate();
assert.strictEqual(dot.className, 'state-dot ');
assert.strictEqual(bannerSpan.className, 'muted');
assert(bannerSpan.textContent.includes('Special Environment is off'), bannerSpan.textContent);
assert(bannerSpan.textContent.includes('Anchor: Follow'), bannerSpan.textContent);
// Beta6: banner shows effective domain/hero %; diag carries tier,
// effective percents and composition diagnostics when native sends them.
ctx.state = { settings: { specialDomainRadius: 250, specialHeroDistance: 250 },
  specialEnv: { ...baseEnv, qualityTier: 3, effDomainRadius: 250,
    effHeroDistance: 250, compClusters: 10, compBackShare: 0.5, compFocus: 1.4 } };
assert(ctx.spBannerText().includes('Domain: 250%'), ctx.spBannerText());
assert(ctx.spBannerText().includes('Hero: 250%'), ctx.spBannerText());
for (const tok of ['q=3', 'er=250', 'eh=250', 'comp=10', 'back=0.5', 'focus=1.4'])
  assert(ctx.spDiag().includes(tok), 'diag missing ' + tok + ': ' + ctx.spDiag());
ctx.root = null; ctx.spLiveUpdate(); // no root is safe
assert(html.includes("node('p','muted sp-diag',spDiag())"), 'diagnostics popup line is sp-diag');
assert(html.includes("banner.appendChild(node('span',se.active?'sp-live':'muted',spBannerText()))"),
  'banner built from the same text helper the in-place updater uses');

// --- Beta5: scroll listeners on the actual containers + sync restore ---
for (const token of [
  "grid.addEventListener('scroll',function(){scrollSlot.left=grid.scrollTop;saveSession(false);}",
  "left.addEventListener('scroll',function(){scrollSlot.left=grid.scrollTop;saveSession(false);}",
  "previewCol.addEventListener('scroll',function(){scrollSlot.right=previewCol.scrollTop;saveSession(false);}",
  'var putScroll=function(){grid.scrollTop=scrollSlot.left;previewCol.scrollTop=scrollSlot.right;};putScroll();requestAnimationFrame(putScroll);',
  'function studioScrollFor(c)', // Beta5 1.9.10: per-category scroll slots
  "scrollSlot.right=0;studioScrollHold='right'", // new card preview at top
  "scrollSlot.left=0;grid.scrollTop=0", // search resets grid
  'studioQuery=input.value;saveSession(false);', // typing persists the query (debounced)
  "page==='cosmetic'?'cosmetic:'+studioCategory", // viewKey distinguishes category
]) assert(html.includes(token), 'missing Beta5 token: ' + token);

// --- Beta5: session payload + validated restore (evaluated as shipped) ---
const sessionSent = [];
const sctx = {
  preview: false, connected: true, sessionRestored: true, sessionRestoring: false,
  main: { scrollTop: 0, querySelector: () => null },
  sessionTimer: 0, lastSession: '', sessionScroll: {}, renderedKey: '', homeSig: '',
  page: 'cosmetic', settingsSection: 0, settingsTab: 0, settingsSearch: '',
  settingsTabScroll: 0, libraryTabScroll: 0, expandedPlaylist: '', localFolder: '',
  librarySearchName: '', query: '', settingsAdvanced: false, forceSearchOnStart: false,
  studioCategory: 'special', studioStatus: 'active', studioSelected: 'aurora',
  studioQuery: 'moon', spSel: 24, spPreview: 24, studioScroll: { special: { left: 321, right: 45 }, sky: { left: 10, right: 2 } },
  side: 'lyrics3d', cat3d: 'scale', sideScroll: { queue: 123 }, cats3d: [['layout'], ['scale'], ['type'], ['motion'], ['karaoke']],
  studioTypes: [['all'], ['sky'], ['atmosphere'], ['ground'], ['world'], ['special']],
  environmentCatalog: [{ id: 'aurora' }, { id: 'nebula' }],
  groups: [['Audio']], settingsSections: [['Audio', ['Audio']], ['x', []], ['x', []],
    ['x', []], ['x', []], ['x', []], ['x', []], ['x', []]],
  discoveryCats: [], discoveryCategory: 0,
  rail: { querySelector: () => ({}) },
  root: { classList: { toggle: () => {} } },
  mark: () => {}, syncStudio: () => {}, ensureEnvironmentStudio: () => {},
  studioCapture: () => {},
  clearTimeout, setTimeout,
  NativePanel: { command: (a, k, v) => { sessionSent.push([a, k, v]); return true; } },
};
vm.createContext(sctx);
vm.runInContext([pick('function viewKey('), pick('function saveSession('),
                 pick('function restoreSession(')].join('\n'), sctx);
assert.strictEqual(sctx.viewKey(), 'cosmetic:special');
sctx.studioCategory = 'sky';
assert.strictEqual(sctx.viewKey(), 'cosmetic:sky', 'viewKey distinguishes cosmetic category');
sctx.studioCategory = 'special';
sctx.saveSession(true);
assert.strictEqual(sessionSent.length, 1);
assert.strictEqual(sessionSent[0][0], 'uiSession');
const payload = JSON.parse(sessionSent[0][2]);
assert(sessionSent[0][2].length <= 2048, 'payload within 2048');
assert.strictEqual(payload.studioCategory, 'special');
assert.strictEqual(payload.studioStatus, 'active');
assert.strictEqual(payload.studioSelected, 'aurora');
assert.strictEqual(payload.studioQuery, 'moon');
assert.strictEqual(payload.spSel, 24);
assert.deepStrictEqual(payload.studioScroll, { special: { left: 321, right: 45 }, sky: { left: 10, right: 2 } });
assert(!('spPreview' in payload), 'preview must not be persisted');
assert.strictEqual(payload.side, 'lyrics3d', 'Beta15 player side persisted');
assert.strictEqual(payload.cat3d, 'scale', 'Beta15 3D category persisted');
// Oversized state still fits 2048 and keeps the studio fields.
sctx.sessionScroll = {}; for (let i = 0; i < 200; i++) sctx.sessionScroll['k' + i] = i;
sctx.query = 'q'.repeat(500); sctx.expandedPlaylist = 'e'.repeat(500);
sctx.studioQuery = 'm'.repeat(200); sctx.lastSession = '';
sctx.saveSession(true);
const big = sessionSent[sessionSent.length - 1][2];
assert(big.length <= 2048, 'fallback payload within 2048: ' + big.length);
const bigPayload = JSON.parse(big);
assert.strictEqual(bigPayload.studioCategory, 'special', 'fallback keeps studio category');
assert.strictEqual(bigPayload.spSel, 24, 'fallback keeps spSel');
assert.strictEqual(bigPayload.studioQuery.length, 80, 'studioQuery sliced to 80');
// Restore: valid values land, invalid ones are rejected/clamped.
const restore = (v) => {
  Object.assign(sctx, { sessionRestored: false, page: 'home', studioCategory: 'all',
    studioStatus: 'all', studioSelected: 'aurora', studioQuery: '', spSel: 0,
    studioScroll: {} });
  sctx.restoreSession({ settings: {}, uiSession: JSON.stringify(v) });
};
restore({ page: 'cosmetic', studioCategory: 'special', studioStatus: 'reactive',
          studioSelected: 'nebula', studioQuery: 'sakura', spSel: 29,
          studioScroll: { left: 500, right: 60 }, spPreview: 5 });
assert.strictEqual(sctx.page, 'cosmetic');
assert.strictEqual(sctx.studioCategory, 'special');
assert.strictEqual(sctx.studioStatus, 'reactive');
assert.strictEqual(sctx.studioSelected, 'nebula');
assert.strictEqual(sctx.studioQuery, 'sakura');
assert.strictEqual(sctx.spSel, 29);
assert.deepStrictEqual(JSON.parse(JSON.stringify(sctx.studioScroll)), { special: { left: 500, right: 60 } }); // legacy slot restores into its category
restore({ studioCategory: 'bogus', studioStatus: 'bogus', studioSelected: 'bogus',
          studioQuery: 'x'.repeat(200), spSel: 999, studioScroll: { left: -5, right: 'zz' } });
assert.strictEqual(sctx.studioCategory, 'all', 'unknown category rejected (not in studioTypes)');
assert.strictEqual(sctx.studioStatus, 'all', 'unknown status rejected');
assert.strictEqual(sctx.studioSelected, 'aurora', 'unknown selection rejected');
assert.strictEqual(sctx.studioQuery.length, 80);
assert.strictEqual(sctx.spSel, 30, 'spSel clamped to 30');
assert.deepStrictEqual(JSON.parse(JSON.stringify(sctx.studioScroll)), { all: { left: 0, right: 0 } });
restore({ spSel: -4 });
assert.strictEqual(sctx.spSel, 0, 'spSel clamped to 0');
restore({ spSel: 3.7 });
assert.strictEqual(sctx.spSel, 3, 'spSel floored');
// Category/selection changes save via render(true) -> saveSession(false).
assert(renderLine.includes('sessionRestoring=false;saveSession(false);'),
  'every rebuild (category/selection/status/spSel click) saves the session');

// --- Beta9: Incursion sky-event card/banner/diag text ---
assert(html.includes("'SKY EVENT'"), 'Incursion card badge must say SKY EVENT');
assert(html.includes('SKY EVENT \\u00b7 TWO PLANETS'), 'preview badge two planets');
assert(html.includes('two planets colliding'), 'banner two planets');
assert(!html.includes('ULTRA LOCKED'), 'Beta7 ULTRA LOCKED text must be gone');
assert(!html.includes('effRadius'), 'banner must not show domain radius');
ctx.state = { settings: {}, specialEnv: { ...baseEnv, active: true, index: 30,
  envName: 'Incursion', song: 'The End Of The World', skyEvent: true,
  incursionUltraLocked: true, planetRadius: 28, planetSeparation: 47,
  impact: 0.9, angularDiameter: 51, approach: 1, ending: 0, flash: 0,
  planetQuads: 1800, skyQuads: 600, impactQuads: 500,
  surroundingsQuads: 400 } };
const skyBanner = ctx.spBannerText();
assert(skyBanner.includes('SKY EVENT') && skyBanner.includes('two planets'), skyBanner);
assert(skyBanner.includes('51') && skyBanner.includes('impact 0.9'), skyBanner);
ctx.state.specialEnv = { ...ctx.state.specialEnv, flash: 0.9 };
assert(ctx.spBannerText().includes('FLASH'), 'ending flash in banner');
ctx.state.specialEnv = { ...ctx.state.specialEnv, flash: 0 };
assert(!/radius/i.test(skyBanner), 'sky banner shows no radius: ' + skyBanner);
for (const tok of ['sky=1', 'pr=28', 'sep=47', 'imp=0.9', 'ang=51',
                   'appr=1', 'plq=1800', 'skyq=600', 'impq=500',
                   'surq=400'])
  assert(ctx.spDiag().includes(tok), 'sky diag missing ' + tok + ': ' + ctx.spDiag());
// Sky fields are volatile diagnostics: they must not rebuild the studio.
const skySig = JSON.stringify(ctx.spSig());
ctx.state.specialEnv = { ...ctx.state.specialEnv, planetSeparation: 12, impact: 1 };
assert.strictEqual(JSON.stringify(ctx.spSig()), skySig, 'sky diag stays out of spSig');

// --- Beta10: stale Incursion banner/diag clear after the scene ends ---
// Native may still carry the last skyEvent/flash values in a poll
// after Incursion finished; with no shown/preview/leaving scene the
// banner must fall back and the diag line must empty, instead of
// keeping "Incursion ... FLASH" until the next special scene.
ctx.state = { settings: { specialEnvEnabled: true }, specialEnv: { ...ctx.state.specialEnv,
  active: false, leaving: false, preview: false, flash: 0.9 } };
const staleBanner = ctx.spBannerText();
assert(!staleBanner.includes('Incursion') && !staleBanner.includes('FLASH'),
  'stale Incursion banner must clear: ' + staleBanner);
assert(staleBanner.includes('Plays automatically'), staleBanner);
assert.strictEqual(ctx.spDiag(), '', 'stale diag must clear when idle');
// During the 0.6s fade-out (leaving, not active) banner/diag stay.
ctx.state.specialEnv = { ...ctx.state.specialEnv, leaving: true };
assert(ctx.spBannerText().includes('SKY EVENT'), 'leaving banner kept');
assert(ctx.spBannerText().includes('FLASH'), 'leaving flash kept');
assert(ctx.spDiag().includes('sky=1'), 'leaving diag kept');
// In-place updater clears both nodes on the idle poll (no rebuild).
ctx.root = { querySelector: (q) => (q === '.sp-banner' ? banner : q === '.sp-diag' ? diag : null) };
ctx.spLiveUpdate();
assert.strictEqual(dot.className, 'state-dot on', 'leaving dot on');
assert(bannerSpan.textContent.includes('Incursion'), bannerSpan.textContent);
assert(diag.textContent.includes('sky=1'), diag.textContent);
ctx.state.specialEnv = { ...ctx.state.specialEnv, leaving: false };
ctx.spLiveUpdate();
assert.strictEqual(dot.className, 'state-dot ');
assert.strictEqual(bannerSpan.className, 'muted');
assert(!bannerSpan.textContent.includes('Incursion'), bannerSpan.textContent);
assert.strictEqual(diag.textContent, '', 'diag node cleared in place');
ctx.root = null;


// --- 1.9.10 Beta1: Special Environment default off, coherent UI ---
assert.strictEqual((html.match(/studioSwitch\('Special Environment',envValue\('specialEnvEnabled'\)===true/g) || []).length, 2,
  'both studio switches must use ===true');
assert(!html.includes("envValue('specialEnvEnabled')!==false"),
  'switch must not treat missing value as on');
assert(!html.includes("envValue('specialEnvEnabled')===false"),
  'banner/preview must not treat missing value as on');
// Missing setting (fresh install): banner says off; Beta10 preview allowed before master on.
ctx.state = { settings: {}, specialEnv: { active: false } };
assert(ctx.spBannerText().includes('Special Environment is off'),
  'missing setting banner must say off: ' + ctx.spBannerText());
commands.length = 0; ctx.spPreview = -1;
ctx.spTogglePreview(3);
assert.strictEqual(commands.length, 1, 'Beta10 preview allowed when master off/missing');
assert.strictEqual(ctx.spPreview, 3);
// Explicit on: banner invites, preview allowed (already covered above).
ctx.state = { settings: { specialEnvEnabled: true }, specialEnv: { active: false } };
assert(ctx.spBannerText().includes('Plays automatically'),
  'explicit on banner: ' + ctx.spBannerText());
assert(!html.includes('pv.disabled=true'),
  'Beta10 preview button not disabled when off/missing');

console.log('beta199 Beta9+1.9.10Beta5 special environment UI smoke passed (233 keys)');
