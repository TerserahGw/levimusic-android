// Aurelis Lyra 1.9.9 Beta4 — Special Environment WebUI smoke.
// Beta4 adds no WebUI/settings (backplate removal, domain floor
// vertical follow, per-tier radius/crowd are native-only), so the
// 226-key contract and the 302000 budget are unchanged from Beta3.
// Keys contract (native must register the same):
//   specialEnvEnabled  bool, default true (master toggle)
//   specialEnvPreview  int via command('setting'): 0=stop, 1..30=preview index+1
//   Beta2 globals (LUXURY STAGE): specialAnchorMode 0 [World,Follow,Orbit],
//     specialFollowDistance 18 [8,32] (native clamp 6..48),
//     specialFestivity 100 [0,200], specialGlowLuxury 100 [0,200],
//     specialIntro/specialChorusMoment/specialFloorReflection/
//     specialCoverColor bool true (stored native as 1),
//     specialAnimSpeed 100 [25,200]
//   Beta3 domain globals: specialDomain bool true (stored native as 1),
//     specialDomainRadius 100 [50,200], specialHeroDistance 100 [50,150],
//     specialPerimeterWave/specialFootsteps bool true (stored native as 1)
//   per env i=0..29: sp{i}Int 100 [0,200], sp{i}Col 0 [Theme,Warm,Cool,Vivid,Pastel,Mono],
//     sp{i}Spd 100 [0,200], sp{i}Beat 100 [0,200], sp{i}Size 100 [25,250],
//     sp{i}Dist 100 [50,200], sp{i}Part 100 [0,200]
//   state.specialEnv (native, optional): {active,envName,song,held}
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(__dirname + '/../webui/index.html', 'utf8');
new vm.Script(html.match(/<script>([\s\S]+)<\/script>/)[1]); // syntax
assert(Buffer.byteLength(html, 'utf8') < 302000, 'webui over 302000 budget');
console.log('webui bytes:', Buffer.byteLength(html, 'utf8'), '(budget 302000, unchanged in Beta4; Beta3 actual 301977)');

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
};
vm.createContext(ctx);
vm.runInContext([
  pick('var spSel=0,spPreview=-1;'),
  pick('var spData='),
  pick('var spSuffix='),
  pick('function spKey('),
  pick('function spMatch('),
  pick('function spLive('),
  pick('function spStopPreview('),
  pick('function spTogglePreview('),
].join('\n'), ctx);

// --- Exactly the 30 fixed pairings, in order ---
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
];
assert.strictEqual(ctx.spData.length, 30, 'must be exactly 30 special environments');
ctx.spData.forEach((e, i) => {
  assert.deepStrictEqual([e[0], e[1], e[2]], expected[i], 'pairing ' + i);
  assert(Number.isInteger(e[3]) && e[3] >= 0 && e[3] < 360, 'hue param ' + i);
});
assert.strictEqual(new Set(ctx.spData.map((e) => e[3])).size, 30, 'distinct hue per card art');

// --- Search filter logic (title / artist / env name) ---
const count = (q) => ctx.spData.filter((e) => ctx.spMatch(e, q)).length;
assert.strictEqual(count(''), 30);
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
assert.deepStrictEqual(Array.from(spec('specialEnvEnabled')), ['specialEnvEnabled', 'Special Environment', true],
  'master toggle default on');
assert.deepStrictEqual(Array.from(spec('specialEnvPreview').slice(2)), [0, 30, 0], 'preview spec 0..30');
const suffixes = ['Int', 'Col', 'Spd', 'Beat', 'Size', 'Dist', 'Part'];
assert.deepStrictEqual(Array.from(ctx.spSuffix), suffixes);
const ranges = { Int: [100, 200, 0], Spd: [100, 200, 0], Beat: [100, 200, 0], Size: [100, 250, 25], Dist: [100, 200, 50], Part: [100, 200, 0] };
for (let i = 0; i < 30; i++) {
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
assert.strictEqual([...ctx.allSettings.keys()].filter((k) => /^sp\d+(Int|Col|Spd|Beat|Size|Dist|Part)$/.test(k)).length, 210,
  '30 envs x 7 settings');

// --- Beta2 + Beta3 global settings: exact specs/defaults (226 keys) ---
assert.deepStrictEqual(JSON.parse(JSON.stringify(spec('specialAnchorMode').slice(2))), [0, ['World', 'Follow', 'Orbit']], 'anchor mode spec');
assert.deepStrictEqual(Array.from(spec('specialFollowDistance').slice(2)), [18, 32, 8], 'follow distance spec');
assert.deepStrictEqual(Array.from(spec('specialFestivity').slice(2)), [100, 200, 0], 'festivity spec');
assert.deepStrictEqual(Array.from(spec('specialGlowLuxury').slice(2)), [100, 200, 0], 'glow luxury spec');
assert.deepStrictEqual(Array.from(spec('specialAnimSpeed').slice(2)), [100, 200, 25], 'anim speed spec');
for (const k of ['specialIntro', 'specialChorusMoment', 'specialFloorReflection', 'specialCoverColor'])
  assert.strictEqual(spec(k)[2], true, k + ' default on');
assert.deepStrictEqual(Array.from(spec('specialDomainRadius').slice(2)), [100, 200, 50], 'domain radius spec');
assert.deepStrictEqual(Array.from(spec('specialHeroDistance').slice(2)), [100, 150, 50], 'hero distance spec');
for (const k of ['specialDomain', 'specialPerimeterWave', 'specialFootsteps'])
  assert.strictEqual(spec(k)[2], true, k + ' default on');
const globalKeys = ['specialAnchorMode', 'specialFollowDistance', 'specialFestivity',
  'specialGlowLuxury', 'specialIntro', 'specialChorusMoment',
  'specialFloorReflection', 'specialCoverColor', 'specialAnimSpeed',
  'specialDomain', 'specialDomainRadius', 'specialHeroDistance',
  'specialPerimeterWave', 'specialFootsteps'];
assert.strictEqual(globalKeys.filter((k) => spec(k)).length, 14, '9 Beta2 + 5 Beta3 globals registered');
assert.strictEqual([...ctx.allSettings.keys()].filter((k) => k.startsWith('special') || /^sp\d/.test(k)).length, 226,
  'master + preview + 14 globals + 210 per-env = 226');

// --- Preview command + stop semantics ---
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
  "studioSwitch('Special Environment',envValue('specialEnvEnabled')!==false",
  'envControl(spKey(spSel,j))',                            // per-env settings in preview panel
  'special?spPreviewPanel():studioPreview(selected)',
  "if(x[0]!=='special')spStopPreview();studioCategory=x[0]", // leaving category stops preview
  "function syncStudio(){if(page!=='cosmetic'||player)spStopPreview();", // leaving page/player stops
  "if(page!=='cosmetic'||studioCategory!=='special')spStopPreview();",   // render hook backstop
  'state.specialEnv||null',                                // render sig tracks active indicator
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

console.log('beta199 Beta4 special environment UI smoke passed (226 keys)');
