#!/usr/bin/env node
// Beta23 Morph Capsule + Beta24 Anchored Morph + Beta25 Letter Progress
// + Beta26 True Tempo + Beta27 Progressive Flow + Beta28 Seamless
// Choice + Beta29 Clean Morph + Beta30 True Side: touch-point anchor.
const fs = require('fs');
const path = require('path');
const root = path.join(__dirname, '..');
const web = fs.readFileSync(path.join(root, 'webui/index.html'), 'utf8');
let fail = 0;
function check(cond, msg) { if (!cond) { console.error('FAIL', msg); fail++; } }

// Source capsule far left, icon + active name, no floating diag label.
for (const t of ["'src-capsule'", 'srcLabel()', "icon('search'),node('span','src-name'",
                 "popup('Lyrics source',items)", 'Auto \\u00b7 ', '\\u2192 '])
  check(web.includes(t), 'source capsule missing ' + t);
check(!web.includes("h.appendChild(node('p','muted',state.settings.lyricDiag))"),
  'floating lyricDiag label remains');
check(web.includes("if(diag)items.push(node('p','muted',diag))"),
  'attribution/diag not inside source popup');

// Morph: central anchor capture, popup consumes fresh anchor, nested
// replace is instant, close shrinks back, motion gate inside morphSheet.
for (const t of ['lastAnchor=anchorSnap(t,e)', 'Date.now()-lastAnchor.t<600',
                 'anchorPopover(p,anchor)', 'morphSheet(p,true)',
                 'morphSheet(sp,false)',
                 'dismiss(true)', "if(!motionEnabled()||!p.animate||!sheetMorph)return 0",
                 ".sheet.morphing{animation:none!important}"])
  check(web.includes(t), 'morph missing ' + t);
check((web.match(/\bpopup\(/g) || []).length >= 60, 'popup call sites shrank');

// Styles: Ambient + Frosted sheet/toast rules, seasonal toast tokenized.
for (const t of ['[data-glass="frosted"] :is(.sheet,.update-toast,.seasonal-toast)',
                 '[data-glass="ambient"] :is(.sheet,.update-toast,.seasonal-toast)',
                 "node('div','seasonal-toast'"])
  check(web.includes(t), 'style rule missing ' + t);
check(!web.includes('#141820e8'), 'seasonal toast hardcoded bg remains');

// Cleanup: cover upgrade + fallback, feat dedupe, subtitle, active lyric.
for (const t of ["/maxresdefault.jpg", "/mqdefault.jpg", 'function cleanTitle(',
                 'cleanTitle(state.title,state.artist)',
                 '.lm-root .lyric-line.current'])
  check(web.includes(t), 'cleanup missing ' + t);
check(!web.includes("state.engine?' · '+state.engine"), 'duplicate embedded subtitle remains');

// cleanTitle behavior (extract and run).
const ci = web.indexOf('function cleanTitle(t,a){');
const m = ci >= 0 ? [web.slice(ci, web.indexOf('function art(', ci))] : null;
check(!!m, 'cleanTitle not extractable');
if (m) {
  const cleanTitle = eval('(' + m[0] + ')');
  check(cleanTitle('Broken Angel - Feat. Helena (feat. Helena)', 'Arash, Helena') === 'Broken Angel',
    'duplicate feat not collapsed: ' + cleanTitle('Broken Angel - Feat. Helena (feat. Helena)', 'Arash, Helena'));
  check(cleanTitle('Song (feat. X)', 'A, X') === 'Song', 'feat already in artist not stripped');
  check(cleanTitle('Song (feat. X)', 'A') === 'Song (feat. X)', 'feat wrongly stripped');
  check(cleanTitle('Plain Song', 'A') === 'Plain Song', 'plain title changed');
}

// Beta24 lyric clip: no scale overflow on active/neighbour lines,
// whole-word wrap, right gutter.
for (const t of ['.lm-root.lm-ultra .lyric-line.current{transform:none',
                 '.lyrics-scroll{padding-right:12px}',
                 '.lyric-text{max-width:100%;overflow-wrap:break-word',
                 '.lm-root .lyric-line.current:before{opacity:1;transform:scaleY(1)}'] /* Beta12 marker replaces slab */)
  check(web.includes(t), 'lyric clip fix missing ' + t);
check(!web.includes('.lyric-line.current{transform:scale(1.06)'),
  'active lyric scale clip remains');

// Beta24 anchored popover: corner anchor, spring, stagger, adaptive,
// dots->close icon morph, reverse shrink.
for (const t of ['function anchorPopover(p,anchor)', 'function popClip(p,r,corner)',
                 "corner=(down?'t':'b')+(right?'r':'l')",
                 'need<=below?true:need<=above?false:below>=above', 'Math.min(340,vw-24)',
                 "cubic-bezier(.22,1,.36,1)", '16+Math.min(i,10)*16',
                 'place=popPlace(r,anchor.x,vw)'])
  check(web.includes(t), 'anchored popover missing ' + t);

// popClip geometry (extract and run): initial clip is the trigger
// rect capped to the popover, anchored at the named corner.
const pi = web.indexOf('function popClip(p,r,corner){');
check(pi >= 0, 'popClip not extractable');
if (pi >= 0) {
  const popClip = eval('(' + web.slice(pi, web.indexOf('function morphSheet(', pi)) + ')');
  const pop = { offsetWidth: 340, offsetHeight: 400 };
  check(popClip(pop, { width: 46, height: 46 }, 'tr') ===
        'inset(0px 0px 354px 294px round 22px)', 'tr clip wrong: ' + popClip(pop, { width: 46, height: 46 }, 'tr'));
  check(popClip(pop, { width: 300, height: 40 }, 'tl') ===
        'inset(0px 40px 360px 0px round 22px)', 'tl clip wrong');
  check(popClip(pop, { width: 46, height: 46 }, 'br') ===
        'inset(354px 0px 0px 294px round 22px)', 'br clip wrong');
  check(popClip(pop, { width: 900, height: 52 }, 'tl') ===
        'inset(0px 0px 348px 0px round 22px)', 'wide row clip wrong');
}

// Beta25 popover: stable first frame, no overshoot jerk, vertical-only
// scroll, neat aligned items, long text wraps.
for (const t of ["p.classList.add('popover','morphing');p.style.visibility='hidden'",
                 'p.scrollLeft=0', 'overflow-x:hidden', 'touch-action:pan-y',
                 'overscroll-behavior:contain', '.sheet .choice>small:empty{display:none}',
                 '.sheet .choice>span{flex:1;min-width:0;overflow-wrap:anywhere',
                 'position:sticky'])
  check(web.includes(t), 'Beta25 popover missing ' + t);
check(!web.includes('cubic-bezier(.34,1.32,.64,1)'), 'overshoot clip easing (upward jerk) remains');
check(!web.includes("transform:open?'scale(.985)'"), 'morph scale transform remains');

// Beta25 player letter progress: helpers wired, 3D untouched by tokens.
for (const t of ['function lyricLetter(p,f,w)', 'function splitLine(L)',
                 'function paintLetters(letters,p,amp,dur,wordEl)', 'lyric-letter',
                 'splitLine(lines[at])', 'paintLetters(w.letters,p,1,Math.max(120',
                 'paintLetters(L.romanLetters', "b.setAttribute('aria-label',l.line||'')"])
  check(web.includes(t), 'Beta25 letter progress missing ' + t);
// lyricLetter behavior: fill monotonic in progress and letter position,
// pulse peaks mid-letter and settles to 0 at both ends.
const li = web.indexOf('function lyricLetter(p,f,w){');
check(li >= 0, 'lyricLetter not extractable');
if (li >= 0) {
  const lyricLetter = eval('(' + web.slice(li, web.indexOf('function graphemeClusters(', li)) + ')'); // Beta4 grapheme helpers sit before splitInto
  check(lyricLetter(0, .1).fill === 0 && lyricLetter(0, .1).pulse === 0, 'letter start not pending');
  check(lyricLetter(1, .9).fill === 1 && lyricLetter(1, .9).pulse < .01, 'letter end not settled bright');
  let prev = -1, mono = true;
  for (let p = 0; p <= 1.001; p += .05) { const f = lyricLetter(p, .5).fill; if (f < prev) mono = false; prev = f; }
  check(mono, 'letter fill not monotonic');
  check(lyricLetter(.5, .2).fill > lyricLetter(.5, .8).fill, 'earlier letter not ahead');
  check(lyricLetter(.487, .5).pulse > .8, 'active letter pulse weak: ' + lyricLetter(.487, .5).pulse);
  check(lyricLetter(-1, .5).fill === 0 && lyricLetter(2, .5).fill === 1, 'letter progress not clamped');
  check(lyricLetter(.36, .5).pre > .2 && lyricLetter(.36, .5).fill === 0, 'letter anticipation missing');
  check(lyricLetter(1, .5).pre === 0, 'letter anticipation does not settle');
}

// Beta27 plain title + progressive blur: no capsule pill header,
// three gradient-masked backdrop layers (blur grows upward), tint
// gradient, neat top corners, first item clear at rest, all styles.
for (const t of ['--pop-head', 'top:0;z-index:4',
                 '.sheet.popover .sheet-head{position:sticky;top:0;z-index:4;min-height:48px;padding:17px 14px 8px;margin:0 0 10px;background:none;border:0;border-radius:0;box-shadow:none',
                 'padding:0 8px 8px',
                 "node('span','pop-fade')", '.pop-fade{display:none}',
                 '.sheet.popover .pop-fade,.sheet.popover .sheet-head::before,.sheet.popover .sheet-head::after',
                 'left:-8px;right:-8px;top:-2px;bottom:-10px;border-radius:22px 22px 0 0;pointer-events:none',
                 'backdrop-filter:blur(2px)', 'backdrop-filter:blur(6px);-webkit-backdrop-filter:blur(6px)',
                 'backdrop-filter:blur(16px) saturate(1.15)',
                 '-webkit-mask-image:linear-gradient(180deg,#000 60%,transparent 100%)',
                 'mask-image:linear-gradient(180deg,#000 32%,transparent 76%)',
                 'mask-image:linear-gradient(180deg,#000 0%,#000 16%,transparent 50%)',
                 'background:linear-gradient(180deg,var(--pop-head) 0%',
                 '.lm-root[data-glass="light"] .sheet.popover{--pop-head:#0a1016d9;border-radius:22px}',
                 '[data-glass="frosted"] .sheet.popover{--pop-head:#141c24e0}',
                 '[data-glass="ambient"] .sheet.popover .pop-fade{background:linear-gradient(180deg'])
  check(web.includes(t), 'Beta27 progressive blur missing ' + t);
check(!web.includes('box-shadow:0 -12px 0 2px var(--pop-head)'),
  'Beta26 capsule pill header shadow remains');
check(!web.includes('min-height:44px;padding-top:10px'),
  'Beta26 capsule pill header sizing remains');
check(!web.includes('[data-glass="ambient"] .sheet.popover .sheet-head{background:linear-gradient'),
  'Beta26 ambient pill header background remains');
check(!web.includes('top:-8px;z-index:3'), 'negative-margin header blur remains');
// Beta26 reverse close + Beta27 spring/optimization: visible-only
// stagger with overshoot, reverse shrink, icon rotation morph.
for (const t of ['function morphItems(p,open)', 'morphItems(sp,false)',
                 'morphItems(p,true)', 'items.length-1-i',
                 "backgroundColor:'rgba(0,0,0,0)'",                  'top=p.scrollTop-40,bot=p.scrollTop+p.clientHeight+60',
                 'x.offsetTop+x.offsetHeight>top&&x.offsetTop<bot',
                 "scale(1.01)',offset:.66", "cubic-bezier(.34,1.35,.64,1)",
                 'if(open)an.onfinish=function(){an.cancel();};',
                 'dur=open?500:440'])
  check(web.includes(t), 'Beta27 morph missing ' + t);
check(!web.includes('old.animate([{opacity:1},{opacity:0}]'),
  'close still fades whole popover instead of reversing');
// Beta26 tempo: word progress + clock slew execution.
for (const t of ['function lyricWordP(t,start,end,next,n)',
                 'function lyricClock(prevPos,prevAt,rate,reported,now,playing,same)',
                 'lyricWordP(t,w.start,wEnd,next,w.n)', 'sung+=p*w.n',
                 'clockRate=cc.rate'])
  check(web.includes(t), 'Beta26 tempo missing ' + t);
const wi = web.indexOf('function lyricWordP(');
check(wi >= 0, 'lyricWordP not extractable');
if (wi >= 0) {
  const lyricWordP = eval('(' + web.slice(wi, web.indexOf('function lyricClock(', wi)) + ')');
  check(lyricWordP(900, 1000, 1400, 1400, 4) === 0, 'word before start not 0');
  check(lyricWordP(1400, 1000, 1400, 1400, 4) === 1, 'word at end not 1');
  check(lyricWordP(1100, 1000, 1200, 1200, 4) > lyricWordP(1100, 1000, 3000, 3000, 4),
    'fast word not ahead of held word at same instant');
  let prev = -1, mono = true;
  for (let t = 1000; t <= 3000; t += 50) { const v = lyricWordP(t, 1000, 3000, 3000, 4); if (v < prev) mono = false; prev = v; }
  check(mono, 'held word progress not monotonic');
  check(lyricWordP(2400, 1000, 4000, 4000, 4) > .9,
    'long marker gap still crawling flat: ' + lyricWordP(2400, 1000, 4000, 4000, 4));
  check(lyricWordP(2000, 1000, 3000, 3600, 4) < .6,
    'true held word (end before next) wrongly capped');
}
const ki = web.indexOf('function lyricClock(');
check(ki >= 0, 'lyricClock not extractable');
if (ki >= 0) {
  const lyricClock = eval('(' + web.slice(ki, web.indexOf('var seekHoldUntil=0;', ki)) + ')');
  const ahead = lyricClock(10000, 1000, 1, 10910, 1650, true, true);
  check(ahead.pos === 10650 && ahead.rate > 1 && ahead.rate <= 1.18,
    'clock ahead correction jumps or rate unbounded: ' + JSON.stringify(ahead));
  const behind = lyricClock(10000, 1000, 1, 10390, 1650, true, true);
  check(behind.pos === 10650 && behind.rate < 1 && behind.rate >= .82,
    'clock behind correction jumps or rate unbounded');
  check(lyricClock(10000, 1000, 1, 20000, 1650, true, true).pos === 20000,
    'seek does not snap');
  check(lyricClock(10000, 1000, 1, 5000, 1650, false, true).pos === 5000,
    'paused does not snap');
  check(lyricClock(10000, 1000, 1, 5000, 1650, true, false).pos === 5000,
    'track change does not snap');
}
// Beta27 flowing lyric wave: wide overlapping fill (not typed),
// gaussian glow travelling with the wavefront, soft word halo.
for (const t of ['function paintLetters(letters,p,amp,dur,wordEl)',
                 'Math.max(.24,Math.min(.6,280/dur))',
                 'glow=Math.exp(-d*d)*edge', 'x=x*x*x*(x*(x*6-15)+10)',
                 'drop-shadow(0 0 ', 'wordEl._gq', "root.classList.contains('quality-light')",
                 'lyricClear(lines[active])'] /* Beta12: clear inline colour on leave */)
  check(web.includes(t), 'Beta27 flowing lyric missing ' + t);
if (li >= 0) {
  const lyricLetter = eval('(' + web.slice(li, web.indexOf('function graphemeClusters(', li)) + ')'); // Beta4 grapheme helpers sit before splitInto
  // Overlap: at mid-word three letters are all partly filled at once.
  const a = lyricLetter(.5, .3, .45).fill, b = lyricLetter(.5, .5, .45).fill,
        c = lyricLetter(.5, .7, .45).fill;
  check(a > .5 && a < 1 && b > .05 && b < .95 && c > 0 && c < .5,
    'letters not blended/overlapping mid-word: ' + [a, b, c]);
  // No typed jump: fill moves in small steps as progress advances.
  let maxStep = 0, prevF = lyricLetter(0, .5, .45).fill;
  for (let p = .01; p <= 1.001; p += .01) {
    const f = lyricLetter(p, .5, .45).fill;
    maxStep = Math.max(maxStep, f - prevF); prevF = f;
  }
  check(maxStep < .08, 'letter fill jumps like typing: ' + maxStep);
  // Glow wave: peaks at the wavefront, neighbours partial, ends calm.
  check(lyricLetter(.5, .5, .45).glow > .9, 'wavefront glow weak');
  const nb = lyricLetter(.5, .65, .45).glow;
  check(nb > .15 && nb < lyricLetter(.5, .5, .45).glow, 'neighbour glow not partial: ' + nb);
  check(lyricLetter(0, .1, .45).glow === 0 && lyricLetter(1, .9, .45).glow === 0,
    'glow not calm at word ends');
  check(lyricLetter(.3, .3, .45).glow > lyricLetter(.3, .8, .45).glow,
    'glow does not travel with sung position');
}

// Beta28 Seamless Choice: blur reaches the top edge (no sharp strip
// above the title on scroll), clear selected indicator, paint cache.
for (const t of ['padding:0 8px 8px', 'var(--pop-head) 24%',
                 '.lm-root .sheet .choice.chosen{background:linear-gradient(90deg',
                 'inset 0 0 0 1px color-mix(in srgb,var(--lm-accent) 48%,transparent),inset 4px 0 0 var(--lm-accent)',
                 '.sheet .choice.chosen>span{color:#fff;font-weight:650}',
                 '.sheet .choice.chosen .lm-glyph{width:22px;height:22px;padding:4px;box-sizing:border-box;border-radius:50%;background:var(--lm-accent);color:#0b1116',
                 "b.setAttribute('aria-current','true')",
                 'letters._k===pk2', 'duration:open?360:280'])
  check(web.includes(t), 'Beta28 seamless choice missing ' + t);
check(!web.includes('position:sticky;top:8px'),
  'Beta27 sticky offset sharp strip above title remains');
check(!web.includes('.sheet .choice.chosen{box-shadow:inset 3px 0 0'),
  'weak Beta27 selected indicator remains');
check(Buffer.byteLength(web, 'utf8') < 612000, 'webui over 612000 budget');

// Beta29 Clean Morph: no popup X anywhere, stable left title in
// every corner, audit fixes, richer close, light optimization.
check(!web.includes('morph-close'), 'popup morph-close X remains');
check(!web.includes("iconButton('close','Close',dismiss,'circle')"),
  'popup header close X remains');
check(!web.includes('pop-tl .sheet-head{padding-left:50px}'),
  'corner title padding-left shift remains');
check(!web.includes('pop-tr .sheet-head{padding-right:50px}'),
  'corner title padding-right shift remains');
for (const t of ['.sheet.popover .sheet-head{justify-content:flex-start;text-align:left}',
                 'flex:1;text-align:left}',
                 "append(h,[node('span','pop-fade'),node('strong','',title)]);",
                 "if(e.target===sheet)dismiss();",
                 "if(e.key==='Escape'){if(sheet){dismiss();}",
                 'all=Array.prototype.slice.call(p.children)',
                 '.sheet.popover .choice{animation:none}',
                 '.sheet.popover.morphing{will-change:clip-path,transform}',
                 "p.style.top=Math.max(12,r.top)+'px'",
                 "p.style.bottom=Math.max(12,vh-r.bottom)+'px'",
                 "if(p.scrollLeft)p.scrollLeft=0;",
                 'dur=open?500:440',
                 "scale(.985)'", "scale(1.004)'",
                 'Math.min(items.length-1-i,10)*14',
                 'duration:open?360:280'])
  check(web.includes(t), 'Beta29 clean morph missing ' + t);
check(!web.includes('p.children,0,-1'),
  'last popup item still excluded from stagger');
check(!web.includes('animation:none;will-change:clip-path,transform}'),
  'permanent popover will-change remains');

// Beta30 True Side: a wide Settings row tapped on its right-side
// value opens on the right (touch point decides the side, not the
// row centre); left tap stays left; small triggers unchanged;
// placement always on screen.
for (const t of ['function popPlace(r,x,vw)', 'anchorSnap(t,e)',
                 'place=popPlace(r,anchor.x,vw)',
                 'e.clientX>=r.left&&e.clientX<=r.right?e.clientX:null'])
  check(web.includes(t), 'Beta30 true side missing ' + t);
check(!web.includes('right=r.left+r.width/2>vw/2'),
  'wide-row centre side classification remains');
const ppi = web.indexOf('function popPlace(r,x,vw){');
check(ppi >= 0, 'popPlace not extractable');
if (ppi >= 0) {
  const popPlace = eval('(' + web.slice(ppi, web.indexOf('function popClip(', ppi)) + ')');
  const row = { left: 130, right: 1050, width: 920 }; // Settings choice row
  let pl = popPlace(row, 950, 1200); // tapped Album Color value, right
  check(pl.right && pl.left === 710, 'right value tap not right: ' + JSON.stringify(pl));
  pl = popPlace(row, 200, 1200); // tapped label, left
  check(!pl.right && pl.left === 130, 'left label tap not left: ' + JSON.stringify(pl));
  pl = popPlace({ left: 1100, right: 1146, width: 46 }, 1123, 1200); // dots
  check(pl.right && pl.left === 806, 'right dots placement wrong: ' + JSON.stringify(pl));
  pl = popPlace({ left: 20, right: 66, width: 46 }, 43, 1200);
  check(!pl.right && pl.left === 20, 'left button placement wrong');
  pl = popPlace(row, null, 1200); // keyboard/no touch: centre fallback
  check(!pl.right && pl.left === 130, 'no-touch centre fallback wrong');
  pl = popPlace({ left: 300, right: 700, width: 400 }, 690, 720); // narrow
  check(pl.left >= 12 && pl.left + pl.w <= 708, 'narrow placement off screen');
}

// 1.9.10 Beta1 popup tidy/smooth: header title never staggered,
// open animations cancelled before reverse close, values right-aligned.
for (const t of ["!x.classList.contains('sheet-head')",
                 'sp.getAnimations({subtree:true})',
                 '.sheet .choice>small{flex:0 1 auto;max-width:42%;overflow-wrap:anywhere;line-height:1.3;text-align:right}'])
  check(web.includes(t), 'Beta1 popup tidy missing ' + t);

// 1.9.10 Beta1 seek: snap + immediate repaint + native-lag hold.
const vm = require('vm');
const si = web.indexOf('var seekHoldUntil=0;');
check(si >= 0, 'seekTo not extractable');
if (si >= 0) {
  const calls = [], fills = [];
  const mkWord = () => ({ fill: 'stale', letters: [], el: { style: { setProperty: (k, v) => fills.push(v) } } });
  const sctx = {
    state: { duration: 100000, elapsed: 5000 }, basePos: 5000, baseAt: 0,
    clockRate: 1.1, drag: false, seek: {}, performance,
    lines: [
      { start: 0, end: 4000, words: [mkWord()], romanLetters: [] },
      { start: 4000, end: 8000, words: [mkWord()], romanLetters: [] },
      { start: 8000, end: 12000, words: [mkWord()], romanLetters: [] },
    ],
    paintLetters: (l, f) => calls.push(['paint', f]),
    lyricClear: (L) => L.words.forEach((w) => { w.fill = null; }),  // Beta12 seek-back repaint
    updateSeek: () => calls.push(['seekbar']),
    updateLyrics: (f) => calls.push(['lyrics', f]),
    command: (a, v) => calls.push([a, v]),
  };
  vm.createContext(sctx);
  vm.runInContext(web.slice(si, web.indexOf('function lyricLetter(', si)), sctx);
  sctx.seekTo(6000);
  check(sctx.state.elapsed === 6000 && sctx.basePos === 6000 && sctx.clockRate === 1,
    'seek does not snap local clock: ' + sctx.state.elapsed + '/' + sctx.basePos);
  check(JSON.stringify(calls.filter((c) => c[0] === 'lyrics')) === '[["lyrics",true]]',
    'seek does not force immediate lyric repaint');
  check(JSON.stringify(calls[calls.length - 1]) === '["seek",6000]', 'seek command not sent');
  check(fills.join(',') === '100%,0%', 'lines before/after seek not repainted: ' + fills);
  check(sctx.lines[0].words[0].fill === null && sctx.lines[2].words[0].fill === null,
    'stale word fill cache not cleared on seek');
  // Native lag: pre-seek report held to predicted, close/expired pass.
  check(sctx.seekHold(1000, 6100, 2000, 1000) === 6100, 'lagging native report not held');
  check(sctx.seekHold(6050, 6100, 2000, 1000) === 6050, 'close native report wrongly held');
  check(sctx.seekHold(1000, 6100, 2000, 3000) === 1000, 'expired seek hold still active');
  sctx.seekTo(999999);
  check(sctx.state.elapsed === 100000, 'seek not clamped to duration');
  sctx.seekTo(-5);
  check(sctx.state.elapsed === 0, 'seek not clamped to zero');
}
for (const t of ['seekTo(l.ms);', 'drag=false;seekTo(seek.value);',
                 'state.elapsed=Number(seek.value)||0;updateLyrics(true);',
                 'seekHold(Number(d.elapsed)||0,pred,seekHoldUntil,Date.now())',
                 'if(drag&&seek)d.elapsed=Number(seek.value)||0'])
  check(web.includes(t), 'Beta1 seek wiring missing ' + t);
check(!web.includes("command('seek',Math.max(0,Number(l.ms)||0))"),
  'lyric click still seeks without local snap');

// 1.9.10 Beta1 search load-more: failed/empty page retries on
// scroll/re-entry/tap with backoff + cap, never permanently stuck.
const mi = web.indexOf('var batchObservers=[],lastMoreSize=-1,morePending=-1');
check(mi >= 0, 'moreGate not extractable');
if (mi >= 0) {
  const mctx = {};
  vm.createContext(mctx);
  vm.runInContext(web.slice(mi, web.indexOf('function rows(', mi)), mctx);
  const g = mctx.moreGate;
  check(g(20, false, 0, false) === true, 'first load-more not requested');
  check(g(20, true, 100, false) === false, 'duplicate while loading');
  check(g(20, false, 200, false) === false, 'empty page retries instantly (loop)');
  check(g(20, false, 4000, false) === true, 'empty page never retries on scroll');
  check(g(20, false, 11999, false) === false, 'backoff not applied');
  check(g(20, false, 12000, false) === true, 'second retry blocked');
  check(g(20, false, 28000, false) === true, 'third retry blocked');
  check(g(20, false, 100000, false) === false, 'auto retry not capped');
  check(g(20, false, 100000, true) === true, 'tap-to-retry blocked after cap');
  check(g(40, false, 100100, false) === true, 'grown list does not chain load-more');
  mctx.lastMoreSize = -1; // re-entry / new search reset
  check(g(40, false, 100200, false) === true, 're-entry does not reset load-more');
}
for (const t of ['moreGate(list.length,!!state.searchLoadingMore,Date.now(),false)',
                 'moreGate(list.length,false,Date.now(),true)',
                 "moreTries?'Retry':''",
                 "if(x==='search'&&page!==x)lastMoreSize=-1;",
                 'while(at<list.length)next();next(true);'])
  check(web.includes(t), 'Beta1 load-more wiring missing ' + t);
check(!web.includes('lastMoreSize!==list.length&&sentinel.isConnected'),
  'permanent lastMoreSize lock remains');

if (fail) { console.error('beta199_popup_morph_smoke FAIL ' + fail); process.exit(1); }
for (const t of ['var anchor=(lastAnchor&&(Date.now()-lastAnchor.t<600||(sheet&&lastAnchor.el&&sheet.contains(lastAnchor.el))))?lastAnchor:(sheet?sheetAnchor:null);lastAnchor=null;glassClear(true);dismiss(true);',
                 "p.querySelector('.choice.chosen')",
                 "root.addEventListener('pointerup',function(){settingsDragging=false;}",
                 'discoveryTabScroll'])
  check(web.includes(t), 'Beta30 audit fix missing ' + t);
check(!web.includes('anchor.el.isConnected'), 'nested popup anchor still requires connected trigger');
console.log('beta199_popup_morph_smoke OK Beta30+1.9.10Beta5 (webui ' + Buffer.byteLength(web, 'utf8') + '/612000)');
