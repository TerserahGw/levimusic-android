// 1.9.10 Beta12 WebUI smoke (part 1): measured comet tail sprite, lyric
// hierarchy ladder, cover caption contrast, toggle dots, revs.* segment
// signatures with benchmark fixture, FLIP Home/Cosmetic, cover crossfade,
// rail highlight spring.
// Optional argv[2] = alternate index.html path (guard-failure proof).
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(process.argv[2] || 'webui/index.html', 'utf8');
const bytes = Buffer.byteLength(html, 'utf8');
assert(bytes < 610000, 'webui over 610000 budget: ' + bytes);
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
const pick = (a, b) => { const i = script.indexOf(a); assert(i >= 0, 'missing ' + a); return script.slice(i, b ? script.indexOf(b, i) : i + 400); };

// --- 1. Comet tail: extract painter, sample alpha grid vs measured table ---
{
  const env = { window: { devicePixelRatio: 2 }, Math };
  vm.createContext(env);
  vm.runInContext(pick('var cometTab', 'function durPaint'), env);
  const A = env.cometA;
  const core = b => .62 + .38 * A(b, 0); // sprite over .62 core fill
  // [behind px, core alpha, halo alpha beside core (y=2.5)]
  const table = [[0, 1.00, 0], [4, .985, .02], [8, .965, .23], [12, .945, .36],
    [17, .915, .41], [22, .885, .42], [30, .835, .40], [42, .765, .33],
    [55, .705, .24], [68, .655, .14], [78, .625, .02], [88, .62, 0]];
  for (const [b, c, h] of table) {
    assert(Math.abs(core(b) - c) <= .035, `core alpha at ${b}px behind: ${core(b)} vs ${c}`);
    assert(Math.abs(A(b, 2.5) - h) <= .035, `halo alpha at ${b}px behind: ${A(b, 2.5)} vs ${h}`);
  }
  // zero light ahead of the tip, tail zero at/after 88px behind
  for (const y of [0, 1.5, 2.5, 6.5, 12])
    for (const b of [-.5, -2, -8, 88, 96, 140])
      assert.strictEqual(A(b, y), 0, `alpha ahead/past tail b=${b} y=${y}: ${A(b, y)}`);
  // peak halo beside core within 17-27px behind, max ~0.43
  let pk = [0, 0];
  for (let b = 0; b < 88; b += .5) if (A(b, 2.5) > pk[1]) pk = [b, A(b, 2.5)];
  assert(pk[0] >= 17 && pk[0] <= 27, 'halo peak at ' + pk[0] + 'px behind');
  assert(Math.abs(pk[1] - .43) <= .035, 'halo peak alpha ' + pk[1]);
  // vertical falloff beside the peak: 6.5px ~0.18, 10.5px ~0
  assert(Math.abs(A(20, 6.5) - .18) <= .035, 'halo at 6.5px from centre: ' + A(20, 6.5));
  assert(A(20, 10.5) <= .02, 'halo at 10.5px from centre: ' + A(20, 10.5));
  // height profile (alpha > .01): ~13px at 12 behind, ~25px widest at 37-47
  const height = b => { let h = 0; for (let y = 0; y < 14; y += .1) if (A(b, y) > .01) h = y; return 2 * h; };
  assert(Math.abs(height(12) - 13) <= 2.5, 'halo height at 12px: ' + height(12));
  assert(Math.abs(height(42) - 25) <= 3, 'halo height at 42px: ' + height(42));
  let widest = [0, 0];
  for (let b = 0; b < 88; b += 1) if (height(b) > widest[1]) widest = [b, height(b)];
  assert(widest[0] >= 37 && widest[0] <= 47, 'halo widest at ' + widest[0] + 'px behind');
  assert(height(0) <= 2, 'halo must be gone at tip, height ' + height(0));
  // core ramp monotonic, no plateau, pointed tip (no ball)
  let prev = Infinity;
  for (let b = 0; b <= 78; b += 2) {
    assert(core(b) < prev - .0005, `core plateau/rise at ${b}px: ${core(b)} after ${prev}`);
    prev = core(b);
  }
  assert.strictEqual(core(0), 1, 'tip core alpha must be 1.00');
  assert(A(0, 1.5) < .05 && A(2, 4) < .05, 'tip must be pointed, not a ball');
  assert(Math.abs(core(120) - .62) < .001, 'far core alpha must stay .62');
  // sprite painter: 96x28 CSS px, DPR aware, drawn once, not per tick
  assert.strictEqual((html.match(/cometSprite\(/g) || []).length, 2,
    'cometSprite must be defined once and called once (mount)');
  const paint = pick('function durPaint', 'function updateSeek');
  assert(!/cometSprite|createImageData|getContext/.test(paint), 'painter must not run per tick');
  assert(paint.includes("translateX('+(frac*durW-96)+'px)"), 'sprite transform-only movement');
  for (const t of ['Math.min(3,window.devicePixelRatio||1)', 'Math.round(96*d)', 'Math.round(28*d)',
    'px[o]=px[o+1]=px[o+2]=255', "node('canvas','dur-comet')", 'cometSprite(durComet)'])
    assert(html.includes(t), 'sprite token missing ' + t);
  // capsule removed entirely; neutral white; remaining rail .11-.16
  for (const t of ['dur-head', 'dur-pulse', 'dur-shimmer', '.durbar:before'])
    assert(!html.includes(t), 'removed comet piece still present: ' + t);
  const durbar = html.match(/\.durbar\{[^}]*\}/)[0];
  for (const t of ['background:none', 'border:0', 'box-shadow:none', 'border-radius:0'])
    assert(durbar.includes(t), '.durbar must have no capsule: ' + durbar);
  assert(!/\[data-glass[^\]]*\] \.dur-comet/.test(html), 'comet must stay neutral white in every Modern variant');
  assert(html.includes('.dur-track{position:absolute;left:0;right:0;top:50%;height:3px;margin-top:-1.5px;border-radius:99px;background:rgba(255,255,255,.14)'),
    'remaining rail alpha must be .11-.16');
  assert(html.includes('.dur-fill{position:absolute;inset:0;border-radius:99px;background:rgba(255,255,255,.62)'),
    'core fill must be .62 white');
  assert(html.includes('.dur-clip{position:absolute;inset:0;overflow:hidden}'),
    'horizontal clip rail missing (0% spill / 100% tip at rail end)');
  // thumb only while scrubbing, 12px, plus bubble; pause dim, no pulse;
  // buffering = sprite opacity pulse; unknown hides sprite
  for (const t of ['.dur-thumb{position:absolute;left:0;top:50%;width:12px;height:12px',
    '.durbar.scrubbing .dur-thumb{opacity:1}', '.durbar.scrubbing .dur-bubble{opacity:1}',
    '.durbar.paused{opacity:.75}', '.durbar.buffering .dur-comet{animation:dur-buf',
    '@keyframes dur-buf{0%,100%{opacity:.55}50%{opacity:1}}',
    '.durbar.unknown .dur-comet,.durbar.unknown .dur-thumb{opacity:0}',
    '.lm-no-motion .durbar.buffering .dur-comet,.quality-light .durbar.buffering .dur-comet{animation:none!important',
    '@media(prefers-reduced-motion:reduce){.durbar.buffering .dur-comet{animation:none!important}',
    '.durbar .dur-time:first-child{color:#fff;font-weight:650}',
    'font-variant-numeric:tabular-nums',
    // seek semantics unchanged: commit once, cancel restores
    'drag=false;seekTo(seek.value);', "seek.addEventListener('pointercancel'",
    "e.key==='Escape'&&durScrub", 'durCancel(e.clientY-durScrub.y)', 'seek.disabled=dur<=0'])
    assert(html.includes(t), 'duration token missing ' + t);
}

// --- 2. Lyric hierarchy ladder + inline colour clearing ---
{
  const env = { lines: [] };
  vm.createContext(env);
  vm.runInContext(pick('function lyricClear', 'function updateLyrics'), env);
  const mk = () => ({ el: { style: {} }, words: [], romanEl: { style: {} } });
  env.lines = Array.from({ length: 11 }, mk);
  env.lyricLadder(5, 5);
  const v = env.lines.map(l => l.el.style.opacity);
  assert.strictEqual(v[5], 1, 'active ladder');
  assert.strictEqual(v[6], .5, 'next ladder');
  assert.strictEqual(v[4], .38, 'previous ladder');
  assert(v[7] < .5 && v[8] < v[7] && v[10] <= v[8], 'farther next must dim: ' + v);
  assert(v[3] < .38 && v[2] < v[3] && v[0] <= v[2], 'farther previous must dim: ' + v);
  env.lyricLadder(4, -1); // gap: line 5 is next
  assert.strictEqual(env.lines[5].el.style.opacity, .5, 'gap next ladder');
  // clear inline colour/transform/shadow on leave + seek-back repaint
  const letter = () => ({ ck: 'x', el: { style: { color: 'red', transform: 'scale(2)', textShadow: '0 0 9px' } } });
  const L = { words: [{ fill: '50%', el: { style: { filter: 'drop-shadow(0 0 9px)' } }, letters: [letter()] }],
    romanLetters: [letter()], romanEl: { style: { opacity: .6 } } };
  L.words[0].letters._k = 'k'; L.romanLetters._k = 'k';
  env.lyricClear(L);
  assert.strictEqual(L.words[0].letters[0].el.style.color, '');
  assert.strictEqual(L.words[0].letters[0].el.style.transform, '');
  assert.strictEqual(L.words[0].letters[0].el.style.textShadow, '');
  assert.strictEqual(L.words[0].el.style.filter, '');
  assert.strictEqual(L.romanLetters[0].el.style.color, '');
  assert.strictEqual(L.romanEl.style.opacity, '', 'romanization follows the same ladder (inherits line)');
  for (const t of ['lyricLadder(at>=0?at:lo-1,at)', 'lyricClear(lines[active])',
    "bindEdgeMask(lyricsBox,false,'42px','28px')",
    'rgba(255,255,255,.62) var(--fill)', // active-unsung ~.62, sung 1.00
    '.lm-root .lyric-line.current:before{opacity:1;transform:scaleY(1)}'])
    assert(html.includes(t), 'lyric token missing ' + t);
  assert(!html.includes('background:#ffffff14;box-shadow:inset 3px'),
    'full-width active slab must be removed');
  assert(!/lyric-scrim|lyrics-scroll\{[^}]*background/.test(html), 'no lyric scrim');
}

// --- 3. Cover caption contrast + toggle indicator dots / badge ---
{
  const cap = html.match(/\.art-caption\{[^}]*\}/)[0];
  assert(cap.includes('rgba(5,8,11,.9)'), 'caption gradient must strengthen bright art: ' + cap);
  assert(!cap.includes('backdrop-filter'), 'no pillars blur on caption');
  assert(html.includes('.picture img{position:absolute;inset:0;width:100%;height:100%;object-fit:cover}'),
    'cover crop must stay');
  for (const t of ['.art-caption h1{font-size:clamp(15px,2.6vw,23px);margin:0 0 4px;color:#fff;text-shadow:',
    '.transport .secondary{background:transparent;color:#d3ded9',
    '.transport .secondary.chosen:before,.lyrics-head .circle.chosen:before{content:',
    'background:var(--lm-accent);box-shadow:0 0 6px var(--lm-accent)}',
    '.lyrics-head .circle{position:relative;color:#d3ded9}',
    '.lyrics-head .circle.chosen{color:var(--lm-accent)}',
    'min-width:13px;height:13px', 'background:var(--lm-accent);color:#0b1116;font-size:9px;font-weight:800'])
    assert(html.includes(t), 'caption/toggle token missing ' + t);
}

// --- 4. revs.* segment signatures + benchmark fixture ---
{
  for (const t of ["segSig('lyrics',state.lyrics||[])", "segSig('queue',state.queue||[])",
    "segSig('tracks',state.tracks||[])", "segSig('playlists',[state.playlists,state.playlistTracks])",
    "return 'set:'+settingsSigId;"])
    assert(html.includes(t), 'revs token missing ' + t);
  let calls = 0, strBytes = 0;
  const counting = { stringify: v => { const s = JSON.stringify(v); calls++; strBytes += s.length; return s; } };
  const track = i => ({ id: 't' + i, title: 'Song ' + i, artist: 'Artist ' + (i % 37), art: 'https://i.ytimg.com/vi/x' + i + '/hqdefault.jpg', duration: 180000 + i });
  const fixture = {
    tracks: Array.from({ length: 120 }, (_, i) => track(i)),
    queue: Array.from({ length: 60 }, (_, i) => track(i)),
    playlists: Array.from({ length: 24 }, (_, i) => ({ id: 'p' + i, name: 'Playlist ' + i, count: i * 3 })),
    playlistTracks: Array.from({ length: 80 }, (_, i) => track(i)),
    lyrics: Array.from({ length: 240 }, (_, i) => ({ ms: i * 2000, endMs: i * 2000 + 1800, line: 'Lyric line number ' + i + ' singing along', romanized: 'roman ' + i, words: [{ text: 'Lyric ', startMs: i * 2000, endMs: i * 2000 + 900 }, { text: 'line', startMs: i * 2000 + 900, endMs: i * 2000 + 1800 }] })),
    settings: Object.fromEntries(Array.from({ length: 140 }, (_, i) => ['setting' + i, i % 100]))
  };
  const env = { state: { revs: { tracks: 7, queue: 3, playlists: 5, lyrics: 9, settings: 11 } }, JSON: counting };
  vm.createContext(env);
  vm.runInContext(pick('var segCache={};', 'function renderSide'), env);
  const segs = () => [env.segSig('tracks', fixture.tracks), env.segSig('queue', fixture.queue),
    env.segSig('playlists', [fixture.playlists, fixture.playlistTracks]),
    env.segSig('lyrics', fixture.lyrics)];
  const first = segs();
  calls = 0; strBytes = 0;
  for (let i = 0; i < 100; i++) assert.deepStrictEqual(segs(), first, 'unchanged revs must give identical sig');
  assert.strictEqual(calls, 0, 'unchanged revs must not stringify, calls=' + calls);
  env.state.revs.queue = 4;
  assert.notStrictEqual(segs()[1], first[1], 'rev bump must change sig');
  assert.strictEqual(segs()[0], first[0], 'other segments unchanged');
  // fallback when revs absent: plain stringify, content-sensitive
  const env2 = { state: {}, JSON: counting };
  vm.createContext(env2);
  vm.runInContext(pick('var segCache={};', 'function renderSide'), env2);
  assert.strictEqual(env2.segSig('queue', fixture.queue), JSON.stringify(fixture.queue));
  assert.notStrictEqual(env2.segSig('queue', fixture.queue.slice(1)), JSON.stringify(fixture.queue));
  // benchmark: old = stringify every segment per 650ms poll; new = revs
  const oldPoll = () => [JSON.stringify(fixture.tracks), JSON.stringify(fixture.queue),
    JSON.stringify([fixture.playlists, fixture.playlistTracks]), JSON.stringify(fixture.lyrics),
    JSON.stringify(fixture.settings)].join('|');
  const newPoll = () => segs().join('|');
  const bench = fn => {
    const runs = [];
    for (let r = 0; r < 5; r++) {
      const t0 = performance.now();
      for (let i = 0; i < 300; i++) fn();
      runs.push((performance.now() - t0) / 300 * 1000); // us per poll
    }
    return runs.sort((a, b) => a - b)[2];
  };
  calls = 0; strBytes = 0; oldPoll();
  const oldCalls = 5, oldBytes = [fixture.tracks, fixture.queue,
    [fixture.playlists, fixture.playlistTracks], fixture.lyrics, fixture.settings]
    .reduce((n, v) => n + JSON.stringify(v).length, 0);
  const oldUs = bench(oldPoll), newUs = bench(newPoll);
  console.log(`revs bench: old ${oldCalls} stringify/poll ${oldBytes} bytes median ${oldUs.toFixed(1)}us/poll; ` +
    `new 0 stringify/poll median ${newUs.toFixed(1)}us/poll`);
  assert(newUs < oldUs, 'revs path must be faster than stringify path');
}

// --- 5. Animation: FLIP Home/Cosmetic, cover crossfade, rail spring ---
{
  for (const t of ["page==='home'||page==='cosmetic'))?flipCapture(main):null",
    "b.dataset.fid='home:now'", "b.dataset.fid='home:'+t.id",
    "card.dataset.fid='env:'+item.id", "card.dataset.fid='sp:'+i",
    'function pictureUpdate(w,url)', 'var pre=new Image();', 'pre.onload=function()',
    'motionEnabled()&&n.animate', "n.animate([{opacity:0},{opacity:1}],{duration:320"])
    assert(html.includes(t), 'animation token missing ' + t);
  assert((html.match(/cubic-bezier\(\.22,1\.36,\.36,1\)/g) || []).length >= 2,
    'rail highlight spring missing');
  assert(/function flipCapture\(scope\)\{if\(!scope\|\|!motionEnabled\(\)\)return null;/.test(html),
    'FLIP must respect motion-off/reduced');
  assert(html.includes('.lm-no-motion *,.lm-no-motion *:before{animation:none!important;transition:none!important'),
    'motion-off must kill animation');
  // no new rAF loop: count must not exceed the Beta11 baseline of 17
  const raf = (html.match(/requestAnimationFrame/g) || []).length;
  assert(raf <= 17, 'new requestAnimationFrame added: ' + raf);
}

console.log('beta1910_beta12_webui_smoke OK (webui ' + bytes + '/610000)');
