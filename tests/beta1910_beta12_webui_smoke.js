// 1.9.10 Beta12 WebUI smoke (part 1, Beta14 bloom supersedes comet), lyric
// hierarchy ladder, cover caption contrast, toggle dots, revs.* segment
// signatures with benchmark fixture, FLIP Home/Cosmetic, cover crossfade,
// rail highlight spring.
// Optional argv[2] = alternate index.html path (guard-failure proof).
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(process.argv[2] || 'webui/index.html', 'utf8');
const bytes = Buffer.byteLength(html, 'utf8');
assert(bytes < 612000, 'webui over 612000 budget: ' + bytes);
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
const pick = (a, b) => { const i = script.indexOf(a); assert(i >= 0, 'missing ' + a); return script.slice(i, b ? script.indexOf(b, i) : i + 400); };

// --- 1. Beta14 bloom (supersedes Beta12 comet): uniform glow on fill ---
{
  for (const t of ['cometTab','cometA','cometSprite','dur-comet','dur-clip','dur-head','dur-pulse','.durbar:before'])
    assert(!html.includes(t), 'removed comet/clip piece still present: ' + t);
  const bloom = html.match(/\.dur-bloom\{[^}]*\}/)[0];
  const stops = [...bloom.matchAll(/rgba\(255,255,255,([0-9.]+)\) ([0-9]+)%/g)]
    .map(m => [Number(m[2]), Number(m[1])]);
  assert.strictEqual(stops.length, 21, 'bloom gradient must have 21 stops');
  const A = y => 0.85 * (0.48 * Math.exp(-((y / 3.4) ** 2)) + 0.20 * Math.exp(-((y / 8.5) ** 2)));
  for (const [pct, a] of stops) {
    const y = -18 + 36 * pct / 100;
    assert(Math.abs(a - A(y)) <= .02, `bloom alpha at y=${y}: ${a} vs ${A(y)}`);
  }
  for (let i = 1; i <= 10; i++) assert(stops[i][1] >= stops[i-1][1], 'bloom profile monotonic to centre');
  assert(Math.abs(stops[10][1] - .58) <= .02, 'bloom centre alpha .58');
  assert(stops[0][1] <= .012 && stops[20][1] <= .012, 'bloom edge alpha near zero (anti-clip)');
  for (const t of ['.dur-glow{position:absolute;left:0;right:0;top:50%;height:36px;margin-top:-18px;opacity:.92',
    '.dur-cap{position:absolute;top:0;width:8px;height:36px',
    'radial-gradient(ellipse 8px 18px at 100% 50%','radial-gradient(ellipse 8px 18px at 0 50%',
    '.dur-fill{position:absolute;inset:0;border-radius:99px;background:linear-gradient(180deg,rgba(255,255,255,.86),rgba(255,255,255,.74))',
    'background:rgba(255,255,255,.14);box-shadow:0 1px 2px',
    '.durbar.scrubbing .dur-glow{opacity:1}',
    '.dur-thumb{position:absolute;left:0;top:50%;width:12px;height:12px',
    '.durbar.scrubbing .dur-thumb{opacity:1}', '.durbar.scrubbing .dur-bubble{opacity:1}',
    '.durbar.paused{opacity:.75}', '.durbar.buffering .dur-glow{animation:dur-buf',
    '@keyframes dur-buf{0%,100%{opacity:.58}50%{opacity:1}}',
    '.durbar.unknown .dur-glow,.durbar.unknown .dur-thumb{opacity:0}',
    '.lm-no-motion .durbar.buffering .dur-glow,.quality-light .durbar.buffering .dur-glow{animation:none!important;opacity:.92}',
    '@media(prefers-reduced-motion:reduce){.durbar.buffering .dur-glow{animation:none!important}',
    '.durbar .dur-time:first-child{color:#fff;font-weight:650}',
    'font-variant-numeric:tabular-nums',
    'drag=false;seekTo(seek.value);', "seek.addEventListener('pointercancel'",
    "e.key==='Escape'&&durScrub", 'durCancel(e.clientY-durScrub.y)', 'seek.disabled=dur<=0',
    "append(durRail,[durGlow,durTrack,durThumb,durBubble,seek])"])
    assert(html.includes(t), 'bloom token missing ' + t);
  const durbar = html.match(/\.durbar\{[^}]*\}/)[0];
  for (const t of ['background:none', 'border:0', 'box-shadow:none', 'border-radius:0'])
    assert(durbar.includes(t), '.durbar must have no capsule: ' + durbar);
  assert(!/\[data-glass[^\]]*\] \.dur-(glow|bloom|cap)/.test(html), 'bloom neutral white all variants');
  assert(!/\.dur-rail\{[^}]*overflow:hidden/.test(html), 'rail must not clip bloom');
  const paint = pick('function durPaint', 'function updateSeek');
  assert(paint.includes("durBloom.style.transform='scaleX('+frac+')'"), 'bloom scaleX fill');
  assert(paint.includes('capK=Math.min(1,frac*durW/5)'), 'frac0 no glow dot cap ramp');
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

console.log('beta1910_beta12_webui_smoke OK (webui ' + bytes + '/612000)');
