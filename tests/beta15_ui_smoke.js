const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(__dirname + '/../webui/index.html', 'utf8');
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
new vm.Script(script); // syntax
assert(Buffer.byteLength(html, 'utf8') < 610000, 'webui over 610000 budget: ' + Buffer.byteLength(html, 'utf8'));

// --- Avatar: root cause was .choice span:first-child{flex:1} beating .avatar{flex:none}
assert(html.includes('.choice span:first-child:not(.avatar),.switch-row span:not(.avatar){flex:1;min-width:0}'),
  'choice/switch flex:1 must exclude avatar');
assert(!/\.choice span:first-child[,{]/.test(html), 'bare choice span:first-child flex rule must be gone');
for (const rule of [
  '.avatar{display:inline-flex;width:34px;height:34px;aspect-ratio:1;border-radius:50%',
  'justify-content:center;flex:none;align-self:center',
  '.avatar.small{width:26px;height:26px;aspect-ratio:1}',
  '.avatar.cover{width:42px;height:42px;aspect-ratio:1;border-radius:12px}',
  '.recap-head{display:flex;align-items:center;gap:8px}',
]) assert(html.includes(rule), 'missing avatar rule: ' + rule);
// Avatar used fixed-size in Switch profile, Account, Library chip and recap.
assert(html.includes("append(b,[avatar(pr),m,icon(pr.id===state.activeProfile?'check':'chevron')])"), 'profileRow avatar');
assert(html.includes("popup('Switch profile',items)"), 'switch profile sheet');
assert(html.includes('accountPanel(card)') && html.includes('profileRow(pr,pr.id===state.activeProfile'), 'account rows');
assert(html.includes("append(b,[avatar(pr,'small')"), 'library profile chip avatar');
assert(html.includes("append(hd,[avatar(activeProfile(),'small')"), 'recap avatar');

// --- Sheet/shade: solid enough, no page text bleed in any glass mode
assert(html.includes('.shade{position:absolute;inset:0;background:#000a;'), 'shade must be dark enough');
assert(html.includes('@keyframes ultra-shade{from{background:#0000;backdrop-filter:blur(0)}to{background:#000a;'),
  'ultra shade must end dark enough');
assert(html.includes('.sheet{width:min(440px,94%);max-height:90%;overflow:auto;border-radius:24px 24px 0 0;background:#202b30;'),
  'base sheet solid');
assert(!html.includes('[data-glass="frosted"] :is(.mini,.capsule,.sheet'),
  'frosted sheet must not use translucent glass fill');
// Beta11 Liquid Glass: sheet is shared --lg-sheet material over the dark
// shade (#000a above) with scrim + text-shadow, no longer near-opaque .94.
assert(html.includes('--lg-sheet:linear-gradient(180deg,color-mix(in srgb,var(--lg-tint) 30%,#0a0f1494),#080c11b3)'), 'liquid sheet token');
assert(html.includes('background-image:var(--lg-sheet)') && html.includes('text-shadow:var(--lg-text-shadow)'), 'sheet material/readability');
assert(!html.includes('rgba(13,15,18,.94)'), 'near-opaque sheet fill must be gone');

// --- Footer version not clipped/overlapped by status line or edge fade
assert(html.includes('.main{padding-top:15px;padding-bottom:40px}'), 'main bottom padding reserves status space');
assert(html.includes("node('p','muted lm-footer'"), 'footer version class');
assert(html.includes('.lm-footer{margin:16px 3px 8px}'), 'footer margin');
assert(html.includes('.sheet-head>strong{min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}'),
  'sheet title must not push close button out');

// --- Same-pattern audit: flex children images/icons stay fixed, text shrinks
for (const rule of [
  '.lm-glyph{display:inline-flex;width:20px;height:20px;flex:none}',
  '.picture{position:relative;isolation:isolate;overflow:hidden',
  'justify-content:center;flex:none}.picture img{position:absolute;inset:0;width:100%;height:100%;object-fit:cover}',
  '.thumb{width:42px;height:42px;border-radius:10px}',
  '.tile-art{width:100%;aspect-ratio:1;border-radius:16px}',
  '.env-art{position:relative;width:76px;height:58px',
  '.cover-collage{display:grid;grid-template-columns:1fr 1fr;width:42px;height:42px;border-radius:12px;overflow:hidden;flex:none}',
  '.track-meta{display:flex;flex-direction:column;gap:3px;min-width:0;flex:1}',
  '.searchbar input{min-width:0;flex:1;',
  '.circle{width:46px;height:46px;border-radius:50%',
]) assert(html.includes(rule), 'audit rule missing: ' + rule);

// --- Aurelis API UI removed, brand stays
for (const gone of ['aurelisFallback', 'chruServer', 'Aurelis API', 'Aurelis fallback', 'aurelis-symphony'])
  assert(!html.includes(gone), 'Aurelis API UI remains: ' + gone);
assert(html.includes('Aurelis Lyra'), 'brand must stay');

// --- Offline / network error states (Search, Library, player)
for (const token of [
  'function netOff(){return navigator.onLine===false}',
  "function errBox(d,fn){var e=empty('search','Unavailable',d);e.appendChild(button('Retry',fn,'pill accent'));return e}",
  "state.discoveryError||(!(state.tracks||[]).length&&(netOff()",
  "'Offline. Check your connection and retry.'",
  "if(!se||(state.tracks||[]).length)rows(main,state.tracks,'search')",
  "'Offline. Downloaded and local music still works.'",
  "'Offline — downloaded and local music only.'",
  "' · Offline — check connection'",
  "(page==='settings'||page==='cosmetic')?'':state.info", // Beta17 stable sig
  "(page==='settings'||page==='cosmetic')?true:navigator.onLine,(page==='settings'||page==='cosmetic')?null:state.savedCollections", // Beta17 stable sig
]) assert(html.includes(token), 'error-state token missing: ' + token);

// --- Stream status/retry toast + diagnostics fields (consumed only if present)
for (const token of ['state.streamStatus', 'state.streamRetries', 'state.streamResolveMs',
  'state.streamFirstSoundMs', 'state.streamPath', 'streamToast();specialToast();syncQuality()' /* 1.9.9 special toast, same popup */,
  "'Retrying stream'", "showToast('stream'"])
  assert(html.includes(token), 'stream token missing: ' + token);

// Execute helpers in isolation.
const helpers = script.slice(script.indexOf('function netOff()'), script.indexOf('function empty('));
let toasts = [], hidden = 0;
const ctx = {
  state: {}, navigator: { onLine: true }, toastKind: '',
  empty: (g, t, d) => ({ g, t, d, kids: [], appendChild(x) { this.kids.push(x); } }),
  button: (label, fn, cls) => ({ label, fn, cls }),
  showToast: (...a) => { toasts.push(a); ctx.toastKind = a[0]; },
  hideToast: () => { hidden++; ctx.toastKind = ''; },
};
vm.createContext(ctx); vm.runInContext(helpers, ctx);
assert.equal(ctx.netOff(), false);
ctx.navigator.onLine = false; assert.equal(ctx.netOff(), true);
ctx.navigator.onLine = undefined; assert.equal(ctx.netOff(), false, 'unknown onLine is not offline');
const box = ctx.errBox('Offline.', () => {});
assert.equal(box.t, 'Unavailable'); assert.equal(box.kids[0].label, 'Retry');
ctx.state = { streamStatus: 'Retrying connection', streamRetries: 2, loading: true };
ctx.streamToast();
assert.equal(toasts.length, 1); assert.equal(toasts[0][0], 'stream');
assert.equal(toasts[0][1], 'Retrying stream (2)');
ctx.streamToast(); assert.equal(toasts.length, 1, 'same retry state must not re-toast');
ctx.state = { streamStatus: 'Resolved', streamRetries: 0, loading: false };
ctx.streamToast(); assert.equal(hidden, 1, 'resolved stream hides retry toast');
ctx.state = { streamStatus: 'Stream failed: network unavailable', streamRetries: 3, loading: false };
ctx.streamToast(); assert.equal(toasts[1][1], 'Stream failed: network unavailable');
ctx.state = { loading: true, streamRetries: 1 };
ctx.toastKind = ''; ctx.streamToast();
assert.equal(toasts[2][1], 'Retrying stream (1)', 'retries+loading alone shows retrying');

// Diagnostics copy includes stream fields only when present.
const diagFn = script.slice(script.indexOf('function copyDiagnostics()'), script.indexOf('var badgeQueueKey'));
let copied = '';
const dctx = {
  state: { settings: {}, streamResolveMs: 812, streamFirstSoundMs: 1400, streamRetries: 2, streamPath: 'yt-direct', streamStatus: 'Retrying' },
  diagFps: 60, diagOpenMs: 10, diagLibMs: 5, diagCoverHit: 1, diagCoverMiss: 0, diagIndexBuilds: 1,
  navigator: { clipboard: { writeText: t => { copied = t; return Promise.resolve(); } } },
  showStatus: () => {}, node: () => ({}), document: { body: { appendChild() {} } },
};
vm.createContext(dctx); vm.runInContext(diagFn, dctx); dctx.copyDiagnostics();
for (const line of ['Stream resolve ms: 812', 'Stream first sound ms: 1400', 'Stream retries: 2', 'Stream path: yt-direct'])
  assert(copied.includes(line), 'diagnostics missing: ' + line);
dctx.state = { settings: {} }; copied = ''; dctx.copyDiagnostics();
assert(!copied.includes('Stream resolve'), 'absent stream fields must be omitted');


// 1.9.10 Beta1: toast lives above Player, below popup menu. It was
// inside .app-layer (opacity 0 + visibility hidden when player-open).
assert(html.includes('append(app,[main,rail,mini,status]);root.appendChild(app);'),
  'toast must not be appended inside app-layer');
assert(!html.includes('append(app,[main,rail,mini,status,updateToast])'),
  'toast still inside app-layer');
const iPlayer = html.indexOf('root.appendChild(playerPane);root.appendChild(updateToast);');
const iMenu = html.indexOf("menuHost=node('div','menu-host');root.appendChild(menuHost);");
assert(iPlayer > 0 && iMenu > iPlayer, 'toast must be reparented after player, before menu host');
assert(html.includes('.update-toast{position:absolute;z-index:80;'), 'toast z-index 80');
assert(html.includes('.menu-host{position:absolute;inset:0;z-index:90;pointer-events:none}'),
  'menu host must stack above toast');
assert(html.includes('.player-open .app-layer{opacity:0;'), 'app-layer fade premise');

console.log('Beta15 UI smoke passed (avatar, sheet/shade, footer, Aurelis API removal, offline/stream states, diagnostics, budget ' +
  Buffer.byteLength(html, 'utf8') + '/610000)');
