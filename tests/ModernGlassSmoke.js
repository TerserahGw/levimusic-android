const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8');
const script=html.match(/<script>([\s\S]+)<\/script>/)[1];new vm.Script(script);
const start=script.indexOf('function glassInt('),end=script.indexOf('function syncGlass()',start);
const ctx={qualityFloor:()=>0};vm.createContext(ctx);vm.runInContext(script.slice(start,end),ctx);
const run=(globalVisualQuality,uiQualityMode,q,extra={})=>ctx.glassPolicy({modernStyle:2,globalVisualQuality,uiQualityMode,...extra},q);
assert.equal(run(0,3,0).active,0);assert.equal(run(1,2,0).active,1);
assert.equal(run(2,1,0).active,2);assert.equal(run(4,1,1).active,2);assert.equal(run(4,1,2).active,2);
assert.equal(run(4,1,0).wanted,2);assert.equal(run(4,1,2,{modernAdaptive:0}).active,2);
assert.equal(run(3,2,0).active,1);assert.equal(run(3,3,0).active,0);
assert.equal(run(2,1,2,{performanceMode:false}).active,2);
assert.equal(run(2,1,2,{performanceMode:true,modernAdaptive:1}).active,2,'adaptive pressure must not silently disable Light Glass glow');
ctx.qualityFloor=()=>2;assert.equal(run(3,0,0).active,0);
assert.equal(ctx.glassPolicy({},0).wanted,0);
for(const name of ['ambient','frosted','light'])assert(html.includes('data-glass="'+name+'"'));
assert(html.includes('Modern UI Appearance'));assert(html.includes('resetModernAppearance'));
const frosted=html.match(/\.lm-root\[data-glass="frosted"\] :is\(\.mini,\.capsule,\.pill[^}]+}/)[0];
assert(frosted.includes('border:0'));assert(frosted.includes('box-shadow:none'));assert(frosted.includes('rgba(8,16,26'));
assert(!html.includes('.lm-root.quality-balanced :is(.pill,.circle,.primary,.accent,.current-card){backdrop-filter:none'));
assert(html.includes('var(--liquid-fill)'));assert(!html.includes('url("#lyra-liquid-lens")'));assert(html.includes('Aqua convex water droplets'));assert(html.includes('var(--glass-optic'));assert(html.includes('glassSceneSample'));
console.log('Glass policy, syntax, dark outline-free frosting, and liquid optics style hooks passed');
const light=html.slice(html.indexOf('/* Liquid:'),html.indexOf('.lm-root[data-glass="ambient"] :is(.primary'));
const flat=light.match(/:is\(\.right,\.settings-card,\.current-card,\.library-entry,\.track-row,\.tile,\.choice\)\{([^}]+)\}/)[1];
assert(flat.includes('background:transparent')&&flat.includes('border-radius:0'));
assert(html.includes('--lg-sheet:linear-gradient')&&html.includes('background-image:var(--lg-sheet)')&&html.includes('text-shadow:var(--lg-text-shadow)')&&!html.includes('rgba(13,15,18,.94)'),'Beta11 Liquid Glass sheet uses shared material + scrim/text-shadow, not near-opaque .94');assert(!html.includes('[data-glass="frosted"] :is(.mini,.capsule,.sheet'),'frosted sheet must not use translucent glass fill');
assert(light.includes('.safe-slider-step,.lm-button,.lm-icon'));
assert(!html.includes('glass-flow-drop'));assert(!html.includes('glass-fused'));assert(!html.includes('touch-action:none}')||!html.includes('glass-rich-motion'));
assert(!html.includes('input,textarea,select,.safe-slider,.seek'));
console.log('Light-only volume styles, flat content, popup and stepper coverage verified');

assert(light.includes('border-radius:49% 51% 50% 50%'));assert(light.includes('.aqua-optic-ready'));assert(!light.includes('inset 0 -2px 3px'));assert(html.includes('transform:scale(.985)'));
// A chosen control must never tile a raster lens via the old shorthand background reset.
const active=html.match(/\.lm-root\[data-glass="light"\] :is\(\.pill,\.circle,\.primary,\.accent,\.lm-button,\.secondary\)\.chosen\{([^}]+)\}/)[1];
for(const fixed of ['background-size:100% 100%,100% 100%!important','background-repeat:no-repeat!important','background-position:center!important'])assert(active.includes(fixed));
// Beta20: Light Glass capsule highlight must stay visible (the old
// opacity:0!important rule hid it, incl. the Settings capsule slide).
assert(html.includes('.lm-root[data-glass="light"] .capsule .highlight{background:var(--lm-accent);box-shadow:inset 0 1px #ffffff33;border:0;opacity:.42}'));
assert(!html.includes('.capsule .highlight{background:none!important'));
assert(html.includes('.lm-root[data-glass="light"] .capsule .nav-button.selected{color:#fff;text-shadow:none}'));
assert(html.includes('.lm-root[data-glass="light"]{background:transparent;--glass-backdrop-opacity:0}'));
assert(html.includes('.lm-root[data-glass="light"] .ambient{backdrop-filter:blur(var(--glass-blur));-webkit-backdrop-filter:blur(var(--glass-blur));opacity:var(--glass-backdrop-opacity,0)'));
assert(html.includes("['modernRefraction','modernInteraction','modernBackgroundTransparency'].includes(k)&&Number(cfg.modernStyle)!==2"));
const props={};
const syncCtx={root:{dataset:{},classList:{toggle(){}},style:{setProperty(k,v){props[k]=v;} }},state:{settings:{modernStyle:2,globalVisualQuality:2,performanceMode:false}},quality:0,qualityFloor:()=>0,glassSignature:'',glassInteractive:()=>true,glassLensSchedule:()=>{},glassRefreshArtwork:()=>{},glassClear:()=>{},glassClamp:(v,a,b)=>Math.max(a,Math.min(b,v))};
vm.createContext(syncCtx);vm.runInContext(script.slice(start,script.indexOf('// Light optical surfaces',start)),syncCtx);
syncCtx.syncGlass();assert.equal(props['--glass-backdrop-opacity'],0);
syncCtx.glassPreviewBackdrop(90);assert(Math.abs(props['--glass-backdrop-opacity']-.1)<.0001);
syncCtx.state.settings.modernBackgroundTransparency=100;syncCtx.syncGlass();assert.equal(props['--glass-backdrop-opacity'],0);
syncCtx.state.settings.modernBackgroundTransparency=0;syncCtx.syncGlass();assert.equal(props['--glass-backdrop-opacity'],1);
syncCtx.state.settings.modernStyle=1;syncCtx.syncGlass();assert.equal(props['--glass-backdrop-opacity'],.75);syncCtx.state.settings.modernStyle=0;syncCtx.syncGlass();assert.equal(syncCtx.root.dataset.glass,'ambient');syncCtx.glassPreviewBackdrop(100);assert.equal(props['--glass-backdrop-opacity'],1);
console.log('Single non-repeating selected lens and Light-only background transparency verified');

assert(html.includes('function ensureEnvironmentStudio(){'),'Environment Studio must lazy-init');
assert(html.includes('function studioPage(){\n ensureEnvironmentStudio();'),'Environment Studio must not initialize during Modern UI startup');

assert(html.includes('.studio-env-card,.studio-type-tab,.studio-filter,.studio-search'),'Cosmetic interactive surfaces must participate in Light Glass');
assert(html.includes('.lm-root[data-glass="light"] :is(.studio-env-card,.studio-type-tab,.studio-filter,.studio-search'),'Cosmetic Light Glass style integration missing');
assert(html.includes('.lm-root[data-glass="frosted"] :is(.studio-browser-head,.studio-search,.studio-env-card'),'Cosmetic Frosted integration missing');
