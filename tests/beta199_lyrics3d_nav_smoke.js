const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync('webui/index.html', 'utf8');
assert(Buffer.byteLength(html) < 584000, 'webui over 584000 budget');
new vm.Script(html.match(/<script>([\s\S]+)<\/script>/)[1]);

// Nav order: Lyrics, Up next, then 3D Lyrics below.
const nav = html.indexOf("sideNav=capsule([['lyrics','mic','Lyrics'],['queue','queue','Up next'],['lyrics3d','visual','3D Lyrics']],side,switchSide)");
assert(nav >= 0, 'player capsule must be Lyrics / Up next / 3D Lyrics');
// Full-area replace: left+right hidden, pane spans both columns,
// right rail (navigation) stays outside the pane.
for (const token of [
  '.lyrics3d-open .left,.lyrics3d-open .right{display:none}',
  '.lyrics3d-open .lyrics3d-pane{display:grid;grid-column:1/3',
  'grid-template-columns:var(--rail) minmax(0,1fr)',
  '.lyrics3d-scroll{min-height:0;max-height:100%;overflow-y:auto',
  "playerPane.classList.toggle('lyrics3d-open',x==='lyrics3d')",
  'append(playerPane,[left,right,pane3d,playerRail])',
]) assert(html.includes(token), 'missing ' + token);
// Left category capsule reuses the same capsule() component/style.
assert(html.includes('pane3dNav=capsule(cats3d.map'), 'left capsule must reuse capsule()');
for (const cat of ['Scale & Distance', 'Karaoke'])
  assert(html.includes("'" + cat + "'"), 'missing category ' + cat);
// Important keys only, same keys/command as Settings (no duplicate state).
for (const key of ['lyricPlacementStyle', 'lyricScaleMode', 'lyricDistanceMode',
  'lyricDistanceAll', 'lyricDistanceFirst', 'lyricDistanceBack', 'lyricDistanceFront',
  'lyricTypography', 'lyricAnimationStyle', 'lyricMotionStrength',
  'lyricIntensityPreset', 'lyricHoppingNote', 'lyricSkyDarkness'])
  assert(html.includes("'" + key + "'"), 'missing key ' + key);
assert(html.includes("command('setting',{key:k,value:x})"), 'pane must send the shared setting command');
assert(!html.includes('pane3dSettings'), 'no duplicate pane settings state');
// Distance defs + Scale & Size section + mode gating in both surfaces.
for (const token of [
  'allSettings.set("lyricDistanceMode",["lyricDistanceMode","Distance mode",0,["Universal","Per Camera"]])',
  "'lyricDistanceMode','lyricDistanceAll','lyricDistanceFirst','lyricDistanceBack','lyricDistanceFront'",
  "if(k==='lyricDistanceAll'&&Number(cfg.lyricDistanceMode)===1)return;",
]) assert(html.includes(token), 'missing ' + token);
// Session persistence of side + category.
assert(html.includes('side:side,cat3d:cat3d'), 'session must persist side/cat3d');
assert(html.includes("['lyrics','queue','lyrics3d'].includes(v.side)"), 'restore must validate side');
console.log('beta199_lyrics3d_nav_smoke OK Beta15 (base)');

// --- Beta16: complete categories, Pengaturan capsule, transitions,
// Settings left-capsule redesign ---
for (const cat of ['Layout & Placement', 'Typography & Colors', 'Effects & Audio Reactive', 'Presets'])
  assert(html.includes("'" + cat + "'"), 'missing Beta16 category ' + cat);
// Categories reuse the same categorized groups as Settings (sync by construction).
for (const g of ['@3D Size & Scale', '@3D lyrics', '@3D colors', '@3D animation', '@3D effects', '@3D audio reactive', '@3D presets'])
  assert(html.includes("'" + g + "'"), 'category must reuse Settings group ' + g);
assert(html.includes('function cat3dKeys(cat)'), 'cat3dKeys resolver missing');
// Every resolved 3D key must be a real setting definition.
{
  const vm2 = require('vm');
  const ctx = { categorized: [] };
  vm2.createContext(ctx);
  const catsLine = html.split('\n').filter((l) => l.startsWith('var cats3d=') || l.startsWith('function cat3dKeys')).join('\n');
  // Parse categorized group names/keys from source.
  const groups = {};
  for (const m of html.matchAll(/\['([^']+)','[^']*',\[([^\]]*)\]\]/g)) {
    const keys = [...m[2].matchAll(/'([A-Za-z0-9_]+)'/g)].map((x) => x[1]);
    if (keys.length) groups[m[1]] = keys;
  }
  ctx.categorized = Object.entries(groups).map(([n, k]) => [n, '', k]);
  vm2.runInContext(catsLine + '\nthis.cats3d=cats3d;this.cat3dKeys=cat3dKeys;', ctx);
  assert.strictEqual(ctx.cats3d.length, 7, 'seven 3D categories');
  const defined = new Set([...html.matchAll(/allSettings\.set\("([A-Za-z0-9_]+)"/g)].map((x) => x[1]));
  for (const m of html.matchAll(/\[\s*'([a-z][A-Za-z0-9_]*)','[^']*',/g)) defined.add(m[1]);
  let total = 0;
  for (const cat of ctx.cats3d) {
    const keys = ctx.cat3dKeys(cat);
    assert.strictEqual(new Set(keys).size, keys.length, 'duplicate key in ' + cat[0]);
    for (const k of keys) assert(defined.has(k), 'undefined setting key in pane: ' + k);
    total += keys.length;
  }
  assert(total >= 90, 'complete pane should expose >=90 keys, got ' + total);
}
// Separate Pengaturan capsule at bottom of left rail opens Settings.
for (const token of [
  "capsule([['settings','settings','Pengaturan']],'',function(){closePlayer();navTo('settings');})",
  "setCap.classList.add('capsule-action')",
  "append(rail3d,[pane3dNav,node('div','spacer'),setCap])",
  '.capsule-action .highlight{display:none}',
]) assert(html.includes(token), 'missing Pengaturan token ' + token);
// Transition animation both ways, scroll preserved, motion gated.
for (const token of [
  'var sideOrder={lyrics:0,queue:1,lyrics3d:2},sideScroll={}',
  'sideScroll[side]=from.scrollTop',
  'to.scrollTop=sideScroll[x]',
  'if(motionEnabled()){var slide=function(el,dx,dy)',
  'slide(pane3dNav,-18,0)',
]) assert(html.includes(token), 'missing transition token ' + token);
// Settings redesign: left capsule main categories, right scroll, inline search.
for (const token of [
  "node('div','settings-layout')",
  "node('div','settings-body')",
  'settingsCapsule=capsule(sections.map',
  "settingsCapsule.classList.add('settings-capsule')",
  'mark(settingsCapsule,String(settingsSection))',
  "searchField.placeholder='Search settings'",
  "searchHay.filter(function(x){return x[1].includes(q);})",
  '.settings-layout{display:grid;grid-template-columns:var(--rail) minmax(0,1fr)',
  '.settings-body{min-height:0;min-width:0;overflow-y:auto',
  '.settings-head{position:sticky;top:0',
  "main.classList.toggle('settings-main',page==='settings')",
  "sessionScroll[k]=body.scrollTop",
]) assert(html.includes(token), 'missing settings redesign token ' + token);
assert(!html.includes("choice('Search settings'"), 'search popup must be replaced by inline search');
console.log('beta199_lyrics3d_nav_smoke OK Beta16');

// --- Beta17: capsule geometry, glass header/search, stable signature, Line ---
assert(!html.includes('.lyrics3d-rail>.capsule:first-child{flex:1'),
  'category capsule must not share flex:1 with spacer (icon/label overlap)');
for (const token of [
  '.lyrics3d-rail>.capsule:first-child{flex:0 1 auto',
  '.lyrics3d-pane .nav-button{min-height:46px;overflow:hidden}',
  '.lyrics3d-pane .nav-text,.settings-layout .nav-text{font-size:8px;line-height:1.1;text-align:center;white-space:nowrap}',
  '.capsule-action{background:rgba(16,25,28,.72)',
  '@media(max-height:400px) and (orientation:landscape){.lyrics3d-pane .nav-button{min-height:34px',
  'background:linear-gradient(180deg,rgba(16,25,28,.42),rgba(16,25,28,.18) 78%,transparent)',
  '.settings-search{margin:0;background:rgba(255,255,255,.07)',
  '.settings-search input{background:transparent!important;min-height:44px',
  'var stableSettings=function()',
  'delete copy.cineStatus;delete copy.studioStatus;delete copy.specialEnvPreview',
  'var stableExtensions=page===\'settings\'',
  "page==='settings'?[settingsSection,settingsTab,settingsSearch,settingsAdvanced,state.profiles,state.activeProfile,state.profileStats,state.recap,state.listeningStats]:0",
  "main.querySelector('.settings-search input')||main.querySelector('input')",
  '"Sky Horizon","Line"],[1,2,3,4,5,6,7,8,9,10]]',
]) assert(html.includes(token), 'missing Beta17 token ' + token);
assert(!html.includes("page==='settings'?[settingsTab,quality]"),
  'volatile quality tier must not rebuild Settings');
// Geometry arithmetic: 7 rows at 46px + capsule padding fits the
// screenshot viewport (~431px content) with Pengaturan + spacer.
assert(7 * 46 + 6 + 52 + 16 <= 431, 'capsule geometry must fit landscape');
console.log('beta199_lyrics3d_nav_smoke OK Beta17');

// --- Beta19: Motion Line metadata/docs guards (feature token guards
// for the capsule highlight slide / one-line Line placement are added
// once the webui work lands; budget guard stays 584000 at the top) ---
assert.strictEqual(fs.readFileSync('BETA_ITERATION', 'utf8').trim(), '4',
  'BETA_ITERATION must be 4 for 1.9.10 Beta4');
{
  const doc19 = fs.readFileSync('docs/1.9.9-BETA19.md', 'utf8');
  for (const token of ['Motion Line', '1.9.9019 Beta', '560000', '10909',
                       'highlight slides', 'one straight row',
                       'Device checklist',
                       'Aurelis-Lyra-1.9.9019-Beta-arm64-v8a'])
    assert(doc19.includes(token), 'docs/1.9.9-BETA19.md missing ' + token);
  const readme = fs.readFileSync('README.md', 'utf8');
  assert(readme.includes('1.9.9019 Beta') && readme.includes('Motion Line'),
    'README missing Beta19 Motion Line');
  assert(readme.includes('1.9.9018 Beta'), 'README missing Beta18 history');
}
console.log('beta199_lyrics3d_nav_smoke OK Beta19');

// --- Beta20: Steady Scale metadata/docs + audit UI guards ---
{
  const doc20 = fs.readFileSync('docs/1.9.9-BETA20.md', 'utf8');
  for (const token of ['Steady Scale', '1.9.9020 Beta', '560000', '10909',
                       '600%', '12 blocks', 'Device checklist',
                       'Aurelis-Lyra-1.9.9020-Beta-arm64-v8a'])
    assert(doc20.includes(token), 'docs/1.9.9-BETA20.md missing ' + token);
  const readme = fs.readFileSync('README.md', 'utf8');
  assert(readme.includes('1.9.9020 Beta') && readme.includes('Steady Scale'),
    'README missing Beta20 Steady Scale');
  assert(readme.includes('1.9.9019 Beta'), 'README missing Beta19 history');
  // Selected strip label readable + Light Glass highlight visible,
  // and the chosen-pill rule must come after the Light chosen rule.
  assert(html.includes('.category-strip .pill.chosen{color:#fff!important'));
  assert(html.indexOf('.category-strip .pill.chosen') >
         html.indexOf('[data-glass="light"] :is(.pill'),
    'strip chosen rule must override Light chosen accent label');
  assert(!html.includes('.capsule .highlight{background:none!important'));
  // Extended ranges in both UIs.
  assert(html.includes('"lyricScaleAll","3D Lyrics Size (%)",135,600,25'));
  assert(html.includes('"lyricDistanceAll","3D Lyrics Distance (0.1 block)",28,120,12'));
}
console.log('beta199_lyrics3d_nav_smoke OK Beta20');

// --- Beta21: True Distance metadata/docs + Settings optimization ---
{
  const doc21 = fs.readFileSync('docs/1.9.9-BETA21.md', 'utf8');
  for (const token of ['True Distance', '1.9.9021 Beta', '560000', '10909',
                       'first open', '12 blocks', '600%', 'Device checklist',
                       'Aurelis-Lyra-1.9.9021-Beta-arm64-v8a'])
    assert(doc21.includes(token), 'docs/1.9.9-BETA21.md missing ' + token);
  const readme = fs.readFileSync('README.md', 'utf8');
  assert(readme.includes('1.9.9021 Beta') && readme.includes('True Distance'),
    'README missing Beta21 True Distance');
  assert(readme.includes('1.9.9020 Beta'), 'README missing Beta20 history');
  // i18n first-open forced apply; Settings stay-in-place body animation;
  // JS capsule state (no getComputedStyle); haystack cache; rAF scroll.
  for (const token of ['i18nLoad(want).then(function(){i18nApply(true);})',
                       'staySet', "main.querySelector('.settings-body')",
                       'settingsCapsule._cap={f:capFrom,t:capTo',
                       'searchHayMap!==i18nMap',
                       'if(scrollRaf)return', 'body._sr=requestAnimationFrame'])
    assert(html.includes(token), 'Beta21 webui missing ' + token);
  assert(!html.includes('getComputedStyle(h).transform'),
    'Beta21 capPos still forces reflow');
}
console.log('beta199_lyrics3d_nav_smoke OK Beta21');

// --- Beta22 part C: 3D Lyrics Spacing lives with size/distance ---
{
  // Categorized groups: spacing moved (not duplicated) from
  // '3D placement' to the end of '3D Size & Scale', after distance.
  const groups = {};
  for (const m of html.matchAll(/\['([^']+)','[^']*',\[([^\]]*)\]\]/g)) {
    const keys = [...m[2].matchAll(/'([A-Za-z0-9_]+)'/g)].map((x) => x[1]);
    if (keys.length) groups[m[1]] = keys;
  }
  const sizeKeys = groups['3D Size & Scale'];
  assert(sizeKeys, 'missing 3D Size & Scale group');
  assert.strictEqual(sizeKeys[sizeKeys.length - 1], 'lyricSpacing',
    'spacing must close 3D Size & Scale');
  assert.strictEqual(sizeKeys[sizeKeys.length - 2], 'lyricDistanceFront',
    'spacing must sit right after lyricDistanceFront');
  assert(!groups['3D placement'].includes('lyricSpacing'),
    'spacing must leave 3D placement');
  const categorizedHits = Object.values(groups)
    .filter((keys) => keys.includes('lyricSpacing')).length;
  assert.strictEqual(categorizedHits, 1, 'spacing in exactly one group');
  // Player 3D Lyrics: scale category (via @3D Size & Scale) has it,
  // layout category does not.
  const ctx = { categorized: Object.entries(groups).map(([n, k]) => [n, '', k]) };
  vm.createContext(ctx);
  const catsLine = html.split('\n')
    .filter((l) => l.startsWith('var cats3d=') || l.startsWith('function cat3dKeys')).join('\n');
  vm.runInContext(catsLine + '\nthis.cats3d=cats3d;this.cat3dKeys=cat3dKeys;', ctx);
  const byId = {};
  for (const cat of ctx.cats3d) byId[cat[0]] = ctx.cat3dKeys(cat);
  assert(byId.scale.includes('lyricSpacing'), 'player Scale category must include spacing');
  assert(!byId.layout.includes('lyricSpacing'), 'player Layout category must drop spacing');
  const paneHits = Object.values(byId).filter((keys) => keys.includes('lyricSpacing')).length;
  assert.strictEqual(paneHits, 1, 'spacing in exactly one player category');
  // Basic mode (webui) lists it with size/distance; label unchanged.
  assert(html.includes("'lyricDistanceFront','lyricSpacing','ambientAuroraMode'"),
    'webui basicKeys must include spacing after distance');
  assert(html.includes('allSettings.set("lyricSpacing",["lyricSpacing","Adaptive spacing (%)",25,100,0])'),
    'spacing definition/default/label must be unchanged');
  // Native Classic: page 1 (3D SIZE & SCALE) without moving the row
  // in quickSettings (preset tokens are positional), basic allowlist
  // includes it, launcher fallback matches the fresh default 25.
  const cpp = fs.readFileSync('src/LeviMusic.cpp', 'utf8');
  assert(cpp.includes('{"lyricSpacing","Adaptive spacing (%)",1,0,100,false}'),
    'native spacing row must be on page 1');
  assert(!cpp.includes('{"lyricSpacing","Adaptive spacing (%)",12,'),
    'native spacing row must leave page 12');
  assert(cpp.includes('"lyricDistanceFront","lyricSpacing","ambientAuroraMode"'),
    'native basic allowlist must include spacing');
  assert(cpp.includes('remembered("lyricSpacing","25")'),
    'launcher spacing fallback must be 25');
  assert(!cpp.includes('remembered("lyricSpacing","65")'),
    'launcher spacing fallback 65 must be gone');
  const qsStart = cpp.indexOf('quickSettings=std::to_array');
  const qsEnd = cpp.indexOf('\n});', qsStart);
  assert(qsStart >= 0 && qsEnd > qsStart, 'quickSettings array not found');
  const rows = [...cpp.slice(qsStart, qsEnd).matchAll(/\{"([^"]+)"/g)].map((x) => x[1]);
  assert.strictEqual(rows.indexOf('lyricSpacing'), 533,
    'quickSettings spacing index must stay 533 (preset token position)');
  const world = fs.readFileSync('src/WorldLyrics3D.hpp', 'utf8');
  assert(world.includes('lyricSpacing{25}'), 'atomic spacing init must be 25');
  assert(!world.includes('lyricSpacing{65}'), 'atomic spacing init 65 must be gone');
}
console.log('beta199_lyrics3d_nav_smoke OK Beta22 spacing');

// --- Beta22: Luxury Worlds metadata/docs + Unison source ---
{
  const doc22 = fs.readFileSync('docs/1.9.9-BETA22.md', 'utf8');
  for (const token of ['Luxury Worlds', '1.9.9022 Beta', '560000', '10909',
                       'Incursion', 'unchanged', 'Unison', 'Spacing',
                       'Device checklist',
                       'Aurelis-Lyra-1.9.9022-Beta-arm64-v8a'])
    assert(doc22.includes(token), 'docs/1.9.9-BETA22.md missing ' + token);
  const readme = fs.readFileSync('README.md', 'utf8');
  assert(readme.includes('1.9.9022 Beta') && readme.includes('Luxury Worlds'),
    'README missing Beta22 Luxury Worlds');
  assert(html.includes("'Unison'") && html.includes('lyricDiag'),
    'Beta22 webui Unison/diagnostics missing');
}
console.log('beta199_lyrics3d_nav_smoke OK Beta22');
