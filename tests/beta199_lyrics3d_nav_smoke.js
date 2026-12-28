const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync('webui/index.html', 'utf8');
assert(Buffer.byteLength(html) < 324000, 'webui over 324000 budget');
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
for (const cat of ['Placement', 'Scale & Distance', 'Typography', 'Animation', 'Karaoke & FX'])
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
console.log('beta199_lyrics3d_nav_smoke OK Beta15');
