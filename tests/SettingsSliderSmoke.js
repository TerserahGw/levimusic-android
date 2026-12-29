const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8');
const setting=(name)=>{const line=html.split('\n').find(v=>v.trimStart().startsWith('allSettings.set("'+name+'",'));assert(line,name);return JSON.parse(line.slice(line.indexOf(',')+1,line.lastIndexOf(')')));};
assert.deepStrictEqual(setting('globalVisualQuality')[3],['Low','Medium','High','Custom','Ultra']);
assert.strictEqual(setting('lyricQualityProfile')[3][4],'Ultra');
assert.strictEqual(setting('lyricFxQuality')[3][3],'Ultra');
assert.deepStrictEqual(setting('ambientAuroraRadius').slice(2),[175,400,25]);
assert.deepStrictEqual(setting('ambientAuroraHeight').slice(2),[50,400,25]);
assert.deepStrictEqual(setting('ambientAuroraAltitude').slice(2),[30,160,-20]);
assert.deepStrictEqual(setting('ambientNebulaDepth').slice(2),[150,300,50]);
const skyLine=html.split('\n').find(v=>v.startsWith('var skyPlacement='));
assert(skyLine);
const allSettings=new Map();
vm.runInNewContext(skyLine,{allSettings});
const skyDefaults={Nebula:[5,125,299],Meteor:[15,58,130],Constellation:[30,48,140],Halo:[25,19,108],Stream:[4,42,140]};
for(const [effect,[height,radius,size]] of Object.entries(skyDefaults)){
  assert.deepStrictEqual(Array.from(allSettings.get('ambient'+effect+'Height')).slice(2),[height,160,-20]);
  assert.deepStrictEqual(Array.from(allSettings.get('ambient'+effect+'Radius')).slice(2),[radius,220,8]);
  assert.deepStrictEqual(Array.from(allSettings.get('ambient'+effect+'Size')).slice(2),[size,400,25]);
}
assert.strictEqual(allSettings.size,15);
assert.deepStrictEqual(setting('ambientGroundOffset').slice(2),[-16,20,-40]);
const src=html.slice(html.indexOf('function slider(label'),html.indexOf('function empty(',html.indexOf('function slider(label')));
let sent=[],nodes=[];
function element(){const el={style:{},events:{},children:[],setAttribute(){},setPointerCapture(){},getBoundingClientRect(){return {left:0,width:100}},addEventListener(k,fn){this.events[k]=fn}};nodes.push(el);return el;}
const env={node:element,button:(label,fn)=>{let e=element();e.click=fn;return e},append:(el,items)=>el.children.push(...items),settingsDragging:false,Math};
vm.createContext(env);vm.runInContext(src,env);const w=env.slider('Test',50,100,0,v=>sent.push(v)),rail=w.children[1].children[1];
const ev=(x,y)=>({clientX:x,clientY:y,pointerId:1,button:0,preventDefault(){}});
rail.events.pointerdown(ev(50,0));rail.events.pointermove(ev(52,30));rail.events.pointerup(ev(52,30));assert.deepStrictEqual(sent,[]);
rail.events.pointerdown(ev(90,0));rail.events.pointerup(ev(90,0));assert.deepStrictEqual(sent,[]);
rail.events.pointerdown(ev(50,0));rail.events.pointermove(ev(80,2));rail.events.pointercancel(ev(80,2));assert.deepStrictEqual(sent,[]);
rail.events.pointerdown(ev(50,0));rail.events.pointermove(ev(80,2));rail.events.pointerup(ev(80,2));assert.deepStrictEqual(sent,[80]);
w.children[1].children[0].click();assert.deepStrictEqual(sent,[80,79]);console.log('Scroll-safe slider gesture smoke passed');

assert.strictEqual(setting('ambientAdaptiveGround')[2],false);
assert.deepStrictEqual(setting('ambientGroundLayers').slice(2),[3,4,1]);
assert.deepStrictEqual(setting('ambientGroundGlow').slice(2),[65,100,0]);
assert.strictEqual(setting('ambientGroundStyle')[3].length,20);
assert.strictEqual(setting('ambientMusicalTrails')[2],false);
assert.deepStrictEqual(setting('ambientMusicStrength').slice(2),[60,200,0]);
assert.deepStrictEqual(setting('ambientTrailCount').slice(2),[3,6,1]);
for(const k of ['Nebula','Meteor','Constellation','Halo','Stream'])assert.deepStrictEqual(setting('ambient'+k+'Mix').slice(2),[100,100,0]);

assert.deepStrictEqual(setting('ambientComposition')[3],['Custom','Aurora Dream','Cosmic Dream','Silent Night','Celestial Symphony','Ethereal Garden','Elysian Night','Astral Symphony','Neon Resonance','Silent Horizon','Grand Symphony','Sakura Drift','Deep Ocean','Volcanic Ember','Golden Hour']);
assert.deepStrictEqual(setting('holoCinematicMode').slice(2),[0,['Adaptive','Intro Only','Hidden']]);
assert.deepStrictEqual(setting('ambientGroundMix').slice(2),[100,100,0]);
for(const k of ['Nebula','Meteor','Constellation','Halo','Stream']){assert.deepStrictEqual(setting('ambient'+k+'Speed').slice(2),[100,200,0]);assert.deepStrictEqual(setting('ambient'+k+'Density').slice(2),[100,100,10]);}


 // Stable: every existing camera control has exactly one corresponding page in both UIs.
const cameraNames=['Cinematic AFK','Camera Movement','Music Reactivity','Smart Shot Director','Cinematic Lyrics','Transitions & Bars','Stabilization'];
const native=fs.readFileSync('src/LeviMusic.cpp','utf8');
const cameraRows=Array.from(native.matchAll(/\{"(cine\w+)","[^"]+",(\d+),-?\d+,-?\d+,(?:true|false)\}/g));
assert.strictEqual(cameraRows.length,76); // Beta13: 71->73; 1.9.10 Beta2 gameplay beat: 73->76
assert.strictEqual(new Set(cameraRows.map(m=>m[1])).size,76);
for(const [i,name] of cameraNames.entries()){
  const line=html.split('\n').find(v=>v.startsWith('["'+name+'",'));
  assert(line,name);
  const keys=JSON.parse(line.replace(/,$/,'')).at(2);
  assert.deepStrictEqual(keys,cameraRows.filter(m=>Number(m[2])===20+i).map(m=>m[1]));
  for(const k of keys)assert.strictEqual(setting(k)[0],k);
}
assert.strictEqual(setting('cineEnabled')[2],true); // Beta8: AFK on by default
assert.strictEqual(setting('cineDelay')[2],60);
assert.strictEqual(setting('cineGameplayBeat')[2],true); // 1.9.10 Beta2: gameplay beat on by default, soft
assert.deepStrictEqual(setting('cineGameplayBeatStrength').slice(2),[25,100,0]);
assert.strictEqual(setting('cineGameplayBeatReduced')[2],false);
assert.deepStrictEqual(setting('ambientAuroraMode').slice(2),[0,['Realistic','Classic']]);
assert.deepStrictEqual(setting('ambientRealAuroraIntensity').slice(2),[100,200,0]);
assert.deepStrictEqual(setting('ambientMeteorMode').slice(2),[0,['Infinite','Classic']]);
assert.deepStrictEqual(setting('ambientAstronomyMode').slice(2),[0,['Astronomical','Classic']]);
assert.strictEqual(setting('ambientAstronomyLines')[2],true);
assert.deepStrictEqual(setting('ambientAstronomyLineThickness').slice(2),[100,300,25]);
assert.deepStrictEqual(setting('ambientAstronomyLineOpacity').slice(2),[62,100,0]);
assert.deepStrictEqual(setting('ambientRealAuroraDistance').slice(2),[384,768,128]);
assert(html.includes("i!==6||(state.settings||{}).cineCompatible"));
assert(native.includes('cameraSettingsPage(p)&&!lyra_camera::compatible()'));
assert(native.includes('settingsVisibleRows(settingsPage)'));
// WebUI budget guard (Beta12: 288000 -> 292000; 1.9.9 Beta1: 292000 -> 308000 for Special Environment studio; 1.9.9 Beta11: 308000 -> 316000 for Liquid Glass; Beta2 unchanged (actual 301949) for Ultra animation tier + ColorReact sliders/preview; actual ~290127).
assert(Buffer.byteLength(html,'utf8')<580000);
console.log('Stable camera settings coverage and Classic/Modern parity passed');
assert.deepStrictEqual(setting('modernBackgroundTransparency').slice(2),[100,100,0]);
const live=[],saved=[];const bg=env.slider('Background transparency',35,100,0,v=>saved.push(v),v=>live.push(v)),bgRail=bg.children[1].children[1];
bgRail.events.pointerdown(ev(35,0));bgRail.events.pointermove(ev(70,1));assert.deepStrictEqual(live,[70]);assert.deepStrictEqual(saved,[]);
bgRail.events.pointercancel(ev(70,1));assert.deepStrictEqual(live,[70,35]);assert.deepStrictEqual(saved,[]);
bgRail.events.pointerdown(ev(35,0));bgRail.events.pointermove(ev(100,1));bgRail.events.pointerup(ev(100,1));assert.deepStrictEqual(saved,[100]);assert.deepStrictEqual(live,[70,35,100]);
console.log('Live transparency previews without writing during drag; cancel restores');

assert(!html.includes('studio-mannequin'),'legacy player cosmetic preview CSS/markup must stay removed');

assert(html.includes("try{NativePanel.ready();}catch(e){}setTimeout(function(){try{NativePanel.ready();}"),'Modern UI ready handshake must fire immediately and retry');
assert(!html.includes("getBoundingClientRect().width>0){try{NativePanel.ready()"),'Modern UI ready handshake must not depend on layout width');

assert(html.includes('var updateToast=null,updateTimer=0,updateRequested=false;'),'update checker runtime state must be declared before use');
