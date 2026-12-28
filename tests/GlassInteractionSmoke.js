const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8'),script=html.match(/<script>([\s\S]+)<\/script>/)[1];new vm.Script(script);
const handlers={},callbacks=new Map();let serial=0,clock=0;
function make(rect={left:10,top:20,right:110,bottom:60,width:100,height:40},kind='volume'){
 const classes=new Set();
 return {kind,style:{setProperty(k,v){this[k]=v;}},attrs:{},classList:{add(...k){k.forEach(x=>classes.add(x));},remove(...k){k.forEach(x=>classes.delete(x));},contains(k){return classes.has(k);},toggle(k,v){v?classes.add(k):classes.delete(k);}},setAttribute(k,v){this.attrs[k]=v;},children:[],appendChild(t){if(t.parentElement)t.parentElement.children=t.parentElement.children.filter(c=>c!==t);this.children.push(t);t.parentElement=this;},querySelector(sel){if(sel==='img')return kind==='artwork'?{tagName:'IMG'}:null;return this.children[0]||null;},contains(t){return t===this;},matches(s){if(s==='.picture')return kind==='artwork';if(s==='.switch,.field,.searchbar input')return false;if(s.startsWith('.sheet'))return kind==='sheet';return kind==='volume';},getBoundingClientRect(){return rect;}};
}
const target=make(),neighbor=make({left:116,top:20,right:160,bottom:60,width:44,height:40}),above=make({left:15,top:-28,right:105,bottom:12,width:90,height:40}),far=make({left:235,top:20,right:270,bottom:60,width:35,height:40}),blank=make(undefined,'blank');
for(const t of [target,neighbor,above,far,blank])t.closest=function(selector){return selector.includes('input')&&!selector.startsWith('.capsule')||selector==='[hidden]'||selector==='.shade'||selector==='.picture'?null:this===blank?null:this;};
const root={...make(),dataset:{glass:'light'},contains:()=>true,addEventListener(name,fn,options){(handlers[name]??=[]).push(fn);assert.equal(options.passive,true,'all glass event listeners must remain passive');},removeEventListener(name,fn){handlers[name]=(handlers[name]||[]).filter(f=>f!==fn);},getBoundingClientRect(){return {left:0,top:-40,right:320,bottom:300,width:320,height:340};}};root.classList.add('glass-rich-motion');
const ctx={root,target,window:{},quality:0,state:{settings:{}},performance:{now:()=>clock},document:{hidden:false,createElementNS:()=>make(),elementFromPoint(x,y){if(x>=235&&x<=270&&y>=20&&y<=60)return far;if(x>=116&&x<=160&&y>=20&&y<=60)return neighbor;if(x>15&&x<105&&y<12&&y>=-28)return above;if(x>=10&&x<=110&&y>=20&&y<=60)return target;return blank;}},glassInt:(s,k,d)=>s[k]??d,requestAnimationFrame:fn=>{callbacks.set(++serial,fn);return serial;},cancelAnimationFrame:id=>callbacks.delete(id),node:()=>make(),getComputedStyle:()=>({borderRadius:'20px',position:'static'}),motionEnabled:()=>true,setTimeout:()=>1,clearTimeout:()=>{}};
vm.createContext(ctx);vm.runInContext(script.slice(script.indexOf('var glassLayers='),script.indexOf('function qualityMode()')),ctx);
const run=code=>vm.runInContext(code,ctx),emit=(name,e)=>[...(handlers[name]||[])].forEach(f=>f(e));
function flush(){const a=[...callbacks.values()];callbacks.clear();a.forEach(f=>f());clock+=16;}
function evt(x=92,y=40,type='touch',t=target){return {isPrimary:true,pointerId:1,button:0,buttons:0,clientX:x,clientY:y,pointerType:type,target:t};}
function raw(x,y){return {touches:[{clientX:x,clientY:y}],cancelable:true,preventDefault(){this.prevented=true;}};}
run('glassInit()');assert.equal(run('glassLayers.length'),8);assert.equal(handlers.touchmove.length,1);
// Beta23 morph anchor capture: exactly one passive click observer (passivity is
// asserted for every listener above); it must never intercept or suppress clicks.
assert.equal((handlers.click||[]).length,1,'exactly one morph anchor click observer');
assert(!handlers.contextmenu,'no contextmenu interception');
let clickIntercepted=false;emit('click',{target:blank,preventDefault(){clickIntercepted=true;},stopPropagation(){clickIntercepted=true;},stopImmediatePropagation(){clickIntercepted=true;}});
assert(!clickIntercepted,'click observer must not preventDefault or stop propagation');
const r=target.getBoundingClientRect();assert.equal(ctx.glassPoint(r,5,90).x,0);assert.equal(ctx.glassDistance(r,5,30),5);
emit('pointerdown',evt(113,40,'touch',blank));emit('touchstart',raw(113,40));flush();
assert(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));assert(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-secondary')"));
assert(Number(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).style['--reflect']"))>.8,'strong nearby reflection');
assert(Number.parseFloat(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).style['--ex']"))>90,'edge facing gap');
assert(run("glassLayers.filter(l=>l.classList.contains('glass-visible')).length>=2"));
emit('pointercancel',evt(113,40,'touch',blank));let move=raw(159,40);emit('touchmove',move);flush();assert(!move.prevented);assert(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));
emit('scroll',{});flush();assert(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));emit('touchend',{touches:[]});assert(!run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));
emit('pointermove',evt(92,40,'mouse'));flush();assert(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));assert(!run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-secondary')"));
emit('pointermove',evt(60,40,'mouse'));flush();assert(run("parseFloat((glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).style['--ey'])<5"),'touch at centre still lights a perimeter');
assert(run("glassLayers.some(l=>l.classList.contains('glass-visible')&&l.parentElement!==root)"),'glow must be a child of its real control');
assert(run("glassLayers.every(l=>l.style.left===undefined&&l.style.top===undefined)"),'no viewport geometry');
emit('pointerup',evt(92,40,'mouse'));flush();assert(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));
emit('pointerleave',evt(92,40,'mouse'));assert(!run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));
ctx.quality=2;emit('pointerdown',evt());assert.equal(callbacks.size,1);flush();assert(run("glassLayers.some(l=>l.classList.contains('glass-visible'))"),'low runtime quality keeps the inexpensive Light Glass glow');
ctx.quality=1;emit('pointermove',evt(113,30,'mouse',blank));flush();assert(run("(glassLayers.find(l=>l.classList.contains('glass-visible')&&!l.classList.contains('glass-secondary'))||glassLayers.find(l=>l.classList.contains('glass-visible'))||glassLayers[0]).classList.contains('glass-visible')"));
ctx.state.settings.modernInteraction=0;emit('pointerdown',evt());assert.equal(callbacks.size,0);
assert(!html.includes('glass-fused')&&!html.includes('glass-flow-body')&&!html.includes('glassClaim(')&&!html.includes('glassSuppressClick'));
console.log('Passive touch glow, nearby reflections, scroll cancellation, no merge or click interception passed');
// Scroll moves the existing optical layer with its host before a new RAF or probe.
ctx.state.settings.modernInteraction=1;ctx.quality=0;
emit('pointermove',evt(60,40,'mouse'));flush();
const attached=run("glassLayers.find(l=>l.parentElement===target&&l.classList.contains('glass-visible'))") ;
assert(attached,'direct light must belong to its host');
const hostRect=target.getBoundingClientRect(),origin=hostRect.top;
hostRect.top-=70;hostRect.bottom-=70;
assert.equal(attached.parentElement.getBoundingClientRect().top,origin-70);
assert.equal(attached.style.top,undefined);
emit('scroll',{});flush();
hostRect.top+=70;hostRect.bottom+=70;
run('glassClear(true)');
assert(run("glassLayers.every(l=>l.parentElement===root&&!l.classList.contains('glass-visible'))"));
assert(!target.classList.contains('glass-light-anchor'));
assert(!neighbor.classList.contains('glass-light-anchor'));
console.log('Fast scroll ownership and complete layer cleanup verified');
const cover=make({left:20,top:70,right:120,bottom:170,width:100,height:100},'artwork');
cover.closest=selector=>selector==='.picture'?cover:null;
ctx.cover=cover;
assert(run("glassArtwork(cover)"));
assert(run("glassInteractiveTarget(cover)===cover&&!glassVolume(cover)"));
run("glassPaint(glassLayers[0],cover,75,95,true,false,1)");
assert(run("glassLayers[0].parentElement===cover&&glassLayers[0].classList.contains('glass-cover-light')"));
assert.equal(run("Number(glassLayers[0].style['--reflect'])"),.35);
ctx.state.settings.modernCoverGlow=10;
run("glassPaint(glassLayers[0],cover,75,95,true,false,1)");
assert.equal(run("Number(glassLayers[0].style['--reflect'])"),.10);
const coverRect=cover.getBoundingClientRect();
coverRect.top-=110;coverRect.bottom-=110;
assert.equal(run("glassLayers[0].parentElement.getBoundingClientRect().top"),-40);
ctx.state.settings.modernCoverGlow=0;run("glassRefreshArtwork()");
assert(!run("glassLayers[0].classList.contains('glass-visible')"));
assert(run("glassInteractiveTarget(cover)!==cover"));
ctx.state.settings.modernCoverGlow=35;
run("glassPaint(glassLayers[0],target,75,40,true,false,1)");
assert(!run("glassLayers[0].classList.contains('glass-cover-light')"));
assert.equal(run("Number(glassLayers[0].style['--reflect'])"),1);
run('glassClear(true)');
console.log('Cover interaction has independent, bounded, non-glass lighting');
// Pixel refraction uses a palette-aligned scene and actually samples displaced coordinates.
const scene=ctx.glassScenePixels(100,60,['#435372','#39425a','#a7bbef']);
assert.equal(scene.data.length,100*60*4);
assert.notEqual(ctx.glassSceneSample(scene,.1,.1,0),ctx.glassSceneSample(scene,.95,.95,0));
const rect={left:15,top:15,width:100,height:40,radius:20},base={left:0,top:0,width:200,height:120};
const off=ctx.glassLensPixels(scene,rect,base,0,100,40),normal=ctx.glassLensPixels(scene,rect,base,.55,100,40),full=ctx.glassLensPixels(scene,rect,base,1,100,40);
let edge=(20*100+98)*4,center=(20*100+50)*4;
assert(full.data[edge+3]>normal.data[edge+3]&&normal.data[edge+3]>0);
assert(full.data[center+3]<100,'clear centre');
assert.equal(full.data[3],0,'rounded corner clips lens');
assert.equal(ctx.glassRefractionOffset(20,.6,0),0);
assert(ctx.glassRefractionOffset(20,.6,1)>ctx.glassRefractionOffset(20,.6,.55));
assert(ctx.glassRefractionOffset(20,.6,1)>ctx.glassRefractionOffset(20,1,1));
// On a uniform neutral scene there must not be a dark inset ring or blue cast.
let flat={width:80,height:50,data:new Uint8ClampedArray(80*50*4)};
for(let i=0;i<flat.data.length;i+=4){flat.data[i]=flat.data[i+1]=flat.data[i+2]=56;flat.data[i+3]=255;}
const neutral=ctx.glassLensPixels(flat,rect,base,.55,100,40,.45);
for(let i=0;i<neutral.data.length;i+=4)if(neutral.data[i+3]>0){assert(neutral.data[i]>=55);assert.equal(neutral.data[i],neutral.data[i+1]);assert.equal(neutral.data[i+1],neutral.data[i+2]);}
// Asymmetric native water reflection: upper-left glints more than opposing lower edge.
const circle={left:20,top:20,width:60,height:60,radius:30};
const c=ctx.glassLensPixels(flat,circle,base,.55,60,60,.45),idx=(x,y)=>(y*60+x)*4;
assert(c.data[idx(15,5)+3]>c.data[idx(44,54)+3]);
let stripe={width:200,height:120,data:new Uint8ClampedArray(200*120*4)};
for(let y=0;y<120;y++)for(let x=0;x<200;x++){let i=(y*200+x)*4;stripe.data[i]=(Math.floor(x/4)%2)*255;stripe.data[i+3]=255;}
const stripeNormal=ctx.glassLensPixels(stripe,rect,base,.55,100,40),stripeOn=ctx.glassLensPixels(stripe,rect,base,1,100,40);
let shifted=0;for(let x=84;x<99;x++){let i=(20*100+x)*4;if(Math.abs(stripeNormal.data[i]-stripeOn.data[i])>65)shifted++;}
assert(shifted>=2,'optical displacement changes the striped scene');
console.log('Convex water normals, Snell-inspired displacement, transparent body, asymmetric neutral highlights passed');
// The opaque synthetic scene must disappear when the native background is fully exposed.
const transparent=ctx.glassLensPixels(flat,rect,base,.55,100,40,.45,0);
const partial=ctx.glassLensPixels(flat,rect,base,.55,100,40,.45,.5);
assert(transparent.data[center+3]<partial.data[center+3]);
assert(partial.data[center+3]<neutral.data[center+3]);
assert(transparent.data[edge+3]>0,'water edge retains reflection without synthetic opaque backdrop');
console.log('Backdrop opacity preserves transparent body and independent reflections');

// Cosmetic Studio light glass: optic image stretches, never tiles into seams.
assert(html.includes('.aqua-optic-ready{background-image:var(--glass-optic)!important;background-size:100% 100%!important;background-repeat:no-repeat!important'),
  'optic image must cover the whole element without repeating');
assert(html.includes('.studio-env-card,.studio-type-tab,.studio-filter,.studio-search'),
  'studio surfaces keep the light glass treatment');
console.log('Cosmetic optic tiling guard passed');

// Beta7: wide-card optic sampling is isotropic within the same pixel budget.
ctx.quality=0;
const wide=ctx.glassLensSize({width:640,height:80});
assert(wide[0]*wide[1]<=26000,'wide optic stays in quality-0 pixel budget: '+wide);
assert(Math.abs(640/wide[0]-80/wide[1])<0.05,'wide optic stretch must be isotropic, got '+wide);
assert(wide[0]>288,'wide optic must use the budget horizontally instead of the old 288 cap');
const pill=ctx.glassLensSize({width:120,height:40});
assert(pill[0]>=130&&pill[1]>=43,'small surfaces keep full quality scale: '+pill);
ctx.quality=2;
const wideLight=ctx.glassLensSize({width:640,height:80});
assert(wideLight[0]*wideLight[1]<=14500,'light tier optic stays in pixel budget: '+wideLight);
assert(Math.abs(640/wideLight[0]-80/wideLight[1])<0.05,'light tier stretch must be isotropic, got '+wideLight);
console.log('Beta7 wide-card isotropic optic sizing passed');
