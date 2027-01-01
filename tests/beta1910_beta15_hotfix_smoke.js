// 1.9.10 Beta15 hotfix guard: segFp full-row fingerprint, poll salvage,
// anti-boxy duration bloom, native/engine error surfacing, metadata.
// Optional argv[2] = alternate index.html (Beta14 fixture must FAIL).
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(process.argv[2] || 'webui/index.html', 'utf8');
const bytes = Buffer.byteLength(html, 'utf8');
assert(bytes < 612000, 'webui over 612000 budget: ' + bytes);
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
const pick = (a, b) => { const i = script.indexOf(a); assert(i >= 0, 'missing ' + a); return script.slice(i, script.indexOf(b, i)); };

// --- segFp/segSig: middle-only changes move the signature ---
{
  const env = { state: { revs: { tracks: 7, lyrics: 3, playlists: 5 } },
    segCache: {}, snapEpoch: 0, JSON, Math, String, Array };
  vm.createContext(env);
  vm.runInContext(pick('function segFp(v)', 'function renderSide'), env);
  const rows = n => Array.from({ length: n }, (_, i) =>
    ({ id: 'id' + i, title: 'Song ' + i, artist: 'Artist ' + i }));
  const a = rows(50), b = rows(50); b[25] = { id: 'idX', title: 'Song 25', artist: 'Artist 25' };
  assert.notStrictEqual(env.segFp(a), env.segFp(b), 'middle id change must move segFp');
  const c = rows(50); c[25] = { id: 'id25', title: 'Renamed', artist: 'Artist 25' };
  assert.notStrictEqual(env.segFp(a), env.segFp(c), 'middle title change must move segFp');
  const d = rows(50); d[25] = { id: 'id25', title: 'Song 25', artist: 'Other' };
  assert.notStrictEqual(env.segFp(a), env.segFp(d), 'middle artist change must move segFp');
  assert.strictEqual(env.segFp(a), env.segFp(rows(50)), 'identical rows, identical fp');
  // segSig with stuck rev: fp change alone must change signature
  const s1 = env.segSig('tracks', a), s2 = env.segSig('tracks', b);
  assert.notStrictEqual(s1, s2, 'stuck rev + middle change must re-render');
  // lyrics ms+line middle
  const lyr = n => Array.from({ length: n }, (_, i) => ({ ms: i * 1000, line: 'line ' + i }));
  const l2 = lyr(40); l2[20] = { ms: 20000, line: 'changed' };
  assert.notStrictEqual(env.segFp(lyr(40)), env.segFp(l2), 'middle lyric line');
  const l3 = lyr(40); l3[20] = { ms: 20500, line: 'line 20' };
  assert.notStrictEqual(env.segFp(lyr(40)), env.segFp(l3), 'middle lyric ms');
  // playlists nested: names + tracks, middle of either
  const pl = [['A', 'B', 'C'], rows(10)], pl2 = [['A', 'X', 'C'], rows(10)];
  assert.notStrictEqual(env.segFp(pl), env.segFp(pl2), 'middle playlist name');
  const pl3 = [['A', 'B', 'C'], rows(10)]; pl3[1][5] = { id: 'zz', title: 't', artist: 'a' };
  assert.notStrictEqual(env.segFp(pl), env.segFp(pl3), 'middle playlist track');
}

// --- poll salvage: partial snapshot repaired, only shape/version reject ---
{
  const salvage = pick("if(!d||typeof d!=='object'", '{if(prevRevs');
  const run = d => { const env = { d }; vm.createContext(env);
    vm.runInContext(salvage, env); return env.d; };
  const partial = run({ version: 1, tracks: [{ id: 'a' }], settings: { x: 1 } });
  assert.strictEqual(JSON.stringify(partial.queue), '[]'); assert.strictEqual(JSON.stringify(partial.lyrics), '[]');
  assert.strictEqual(JSON.stringify(partial.playlists), '[]'); assert.strictEqual(JSON.stringify(partial.playlistTracks), '[]');
  assert.strictEqual(JSON.stringify(partial.cosmetics), '{}');
  assert.strictEqual(partial.tracks.length, 1, 'good field kept');
  assert(/Music data repaired:.*queue/.test(partial.info), 'cause named: ' + partial.info);
  const wrong = run({ version: 1, tracks: 'nope', queue: {}, settings: [], cosmetics: null,
    playlists: [], playlistTracks: [], lyrics: [] });
  assert.strictEqual(JSON.stringify(wrong.tracks), '[]'); assert.strictEqual(JSON.stringify(wrong.settings), '{}');
  assert.throws(() => run({ version: 2 }), /snapshot shape/);
  assert.throws(() => run(null), /snapshot shape/);
  assert.throws(() => run([1, 2]), /snapshot shape/);
  // hasGoodSnap only after render success
  assert(script.includes('render(false);hasGoodSnap=true;'), 'hasGoodSnap after render');
  assert(!script.includes('hasGoodSnap=true;state=d;'), 'hasGoodSnap not before render');
  assert(script.includes("Music data paused ('+((e&&e.message)"), 'status names cause');
  assert(html.includes('No results from provider. Retry search.'), 'empty search retry');
}

// --- Duration bloom anti-boxy exact spec ---
{
  for (const t of ['.dur-glow{position:absolute;left:0;right:0;top:50%;height:44px;margin-top:-22px;opacity:.88;isolation:isolate',
    '.dur-cap{position:absolute;left:0;top:0;width:38px;height:44px;margin-left:-19px;mix-blend-mode:lighten',
    'radial-gradient(circle 19px at 50% 50%'])
    assert(html.includes(t), 'bloom token missing ' + t);
  assert(!html.includes('.dur-cap-l{') && !html.includes('.dur-cap-r{'), 'single cap rule');
  assert(!html.includes('ellipse 8px 18px'), 'old ellipse caps gone');
  const bloom = html.match(/\.dur-bloom\{[^}]*\}/)[0];
  const stops = [...bloom.matchAll(/rgba\(255,255,255,([0-9.]+)\) ([0-9.]+)%/g)]
    .map(m => [Number(m[2]), Number(m[1])]);
  assert.strictEqual(stops.length, 27, '27-stop bloom, got ' + stops.length);
  assert.strictEqual(stops[0][1], 0); assert.strictEqual(stops[26][1], 0);
  assert(stops[1][0] === 9.1 && stops[1][1] === 0, 'alpha0 at 9.1%');
  assert(stops[25][0] === 90.9 && stops[25][1] === 0, 'alpha0 at 90.9%');
  assert.strictEqual(stops[13][0], 50); assert.strictEqual(stops[13][1], .43, 'peak .430');
  for (let i = 1; i < 27; i++) {
    assert(stops[i][0] > stops[i - 1][0], 'stops ordered');
    const slope = Math.abs(stops[i][1] - stops[i - 1][1]) /
      ((stops[i][0] - stops[i - 1][0]) / 100 * 44); // alpha per px
    assert(slope < .09, `no hard stop / Mach band slope ${slope} at ${stops[i][0]}%`);
    if (i <= 13) assert(stops[i][1] >= stops[i - 1][1], 'monotonic to centre');
    else assert(stops[i][1] <= stops[i - 1][1], 'monotonic from centre');
  }
  const cap = html.match(/\.dur-cap\{[^}]*\}/)[0];
  const capStops = [...cap.matchAll(/rgba\(255,255,255,([0-9.]+)\) ([0-9.]+)px/g)]
    .map(m => [Number(m[2]), Number(m[1])]);
  assert.strictEqual(capStops.length, 13, '13 cap stops');
  assert.strictEqual(capStops[0][1], .43); assert.strictEqual(capStops[12][1], 0);
  assert.strictEqual(capStops[12][0], 17, 'cap feathered to 0 at 17px');
  for (let i = 1; i < 13; i++) {
    assert(capStops[i][1] < capStops[i - 1][1], 'cap F(d) strictly falling');
    const slope = (capStops[i - 1][1] - capStops[i][1]) / (capStops[i][0] - capStops[i - 1][0]);
    assert(slope < .09, 'cap slope ' + slope);
  }
  // composite max: bloom peak + cap peak under lighten, wrapper .88
  const a = .43 * .88, composite = 1 - (1 - a) * (1 - a);
  assert(composite < .65, 'composite max bounded: ' + composite);
  const paint = pick('function durPaint', 'function updateSeek');
  assert(paint.includes('capO=Math.min(1,frac*durW/12)'), 'capO ramp /12');
  assert(paint.includes("durCapL.style.transform='translateX(0)'"), 'capL at 0');
  assert(paint.includes("durCapR.style.transform='translateX('+(frac*durW)+'px)'"), 'capR at fill end');
  assert(!/durCap[LR]\.style\.transform=[^;]*scaleX/.test(paint), 'no scaleX cap');
  assert(paint.includes('durCapL.style.opacity=capO') &&
         paint.includes('durCapR.style.opacity=capO'), 'caps opacity capO (frac0 no dot)');
}

// --- Native + engine tokens ---
{
  const src = fs.readFileSync('src/LeviMusic.cpp', 'utf8');
  for (const t of ['std::to_string(std::stoi(value))', // cosmetics normalized
    'prune.empty()?"[]"', 'toJava(e,instance().oreSnapshot(true),4000000)',
    'catalogBusySince_', 'std::chrono::seconds(45)', 'Search timed out - retrying',
    'Track no longer in list - search again', 'Busy - try again in a moment',
    'hintJson_=safe', 'player.resolveError()',
    'std::min<size_t>(tracks.size(),1200)', 'std::min<size_t>(cues.size(),1000)'])
    assert(src.includes(t), 'native token missing ' + t);
  assert(!src.includes('prune.empty()?"{}"'), 'prunePreview {} gone');
  // max fixture estimate < 4MB snapshot limit
  const fixture = 3 * 1200 * 280 + 1000 * (120 + 40 * 55) + 200000;
  assert(fixture < 4000000, 'max snapshot fixture ' + fixture);
  const eng = fs.readFileSync(
    'embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/LocalEngine.java', 'utf8');
  for (const t of ['resolveError(SearchFallback.describe("Audio",e))',
    'no streams returned by provider', 'put("error"'])
    assert(eng.includes(t), 'engine token missing ' + t);
  const async_ = fs.readFileSync(
    'embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/AsyncPlayback.java', 'utf8');
  assert(async_.includes('.put("error",diagError)'), 'diagError published');
}

// --- Metadata Stable candidate ---
{
  assert.strictEqual(fs.readFileSync('BETA_ITERATION', 'utf8').trim(), '0');
  const manifest = JSON.parse(fs.readFileSync('manifest.json', 'utf8'));
  const levimod = JSON.parse(fs.readFileSync('levimod.json', 'utf8'));
  assert.strictEqual(manifest.version, '1.9.10');
  assert.strictEqual(levimod.version, '1.9.10');
  assert('Aurelis-Lyra-1.9.10-arm64-v8a.levipack' in levimod.release_assets.labels);
  assert(fs.readFileSync('src/DiscordPresence.hpp', 'utf8').includes('kMarkerVersion = "1.9.10"'));
  assert(fs.readFileSync('metadata/levimc.toml', 'utf8').includes('1.9.10 Stable candidate'));
  assert(fs.existsSync('docs/1.9.10-BETA15.md'), 'beta15 doc');
}
console.log('beta1910_beta15_hotfix_smoke OK (webui ' + bytes + '/612000)');
