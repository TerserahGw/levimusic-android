#!/usr/bin/env node
// Beta23 Morph Capsule guards: source capsule, popup morph anchor,
// Modern UI popup/toast styles, cover/title/subtitle cleanup.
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
                 'morphSheet(p,anchor.rect,p.getBoundingClientRect(),true)',
                 'morphSheet(sp,sheetAnchor.rect,sp.getBoundingClientRect(),false)',
                 'dismiss(true)', "if(!motionEnabled()||!p.animate)return 0",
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
                 '.lyric-line.current{transform:scale(1.06)'])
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

check(Buffer.byteLength(web, 'utf8') < 568000, 'webui over 568000 budget');
if (fail) { console.error('beta199_popup_morph_smoke FAIL ' + fail); process.exit(1); }
console.log('beta199_popup_morph_smoke OK Beta23 (webui ' + Buffer.byteLength(web, 'utf8') + '/568000)');
