#!/usr/bin/env node
// Beta23 Morph Capsule + Beta24 Anchored Morph + Beta25 Letter Progress:
// popover no-jerk/vertical-only/neat items, player per-letter progress.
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
for (const t of ['lastAnchor=anchorSnap(t)', 'Date.now()-lastAnchor.t<600',
                 'anchorPopover(p,anchor)', 'morphSheet(p,true)',
                 'morphSheet(sp,false)', "sp.classList.remove('morphed')",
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
                 'box-shadow:inset 3px 0 0 var(--lm-accent'])
  check(web.includes(t), 'lyric clip fix missing ' + t);
check(!web.includes('.lyric-line.current{transform:scale(1.06)'),
  'active lyric scale clip remains');

// Beta24 anchored popover: corner anchor, spring, stagger, adaptive,
// dots->close icon morph, reverse shrink.
for (const t of ['function anchorPopover(p,anchor)', 'function popClip(p,r,corner)',
                 "corner=(down?'t':'b')+(right?'r':'l')",
                 'below>=above||below>300', 'Math.min(340,vw-24)',
                 "cubic-bezier(.22,1,.36,1)", 'delay:40+Math.min(i,10)*26',
                 "'morph-close'", '.sheet.morphed .morph-close circle{cx:12px;opacity:0}',
                 '.sheet.morphed .morph-close path{stroke-dashoffset:0}',
                 "p.classList.add('morphed')", 'anchor.el.isConnected',
                 "el.classList.contains('morph-close')"])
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
for (const t of ['function lyricLetter(p,f)', 'function splitLine(L)',
                 'function paintLetters(letters,p,amp)', 'lyric-letter',
                 'splitLine(lines[at])', 'paintLetters(w.letters,p,1)',
                 'paintLetters(L.romanLetters', "b.setAttribute('aria-label',l.line||'')"])
  check(web.includes(t), 'Beta25 letter progress missing ' + t);
// lyricLetter behavior: fill monotonic in progress and letter position,
// pulse peaks mid-letter and settles to 0 at both ends.
const li = web.indexOf('function lyricLetter(p,f){');
check(li >= 0, 'lyricLetter not extractable');
if (li >= 0) {
  const lyricLetter = eval('(' + web.slice(li, web.indexOf('function splitInto(', li)) + ')');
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

check(Buffer.byteLength(web, 'utf8') < 572000, 'webui over 572000 budget');
if (fail) { console.error('beta199_popup_morph_smoke FAIL ' + fail); process.exit(1); }
console.log('beta199_popup_morph_smoke OK Beta25 (webui ' + Buffer.byteLength(web, 'utf8') + '/572000)');
