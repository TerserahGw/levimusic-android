const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8'),script=html.match(/<script>([\s\S]+)<\/script>/)[1];new vm.Script(script);
const handlers={},callbacks=new Map();let serial=0,clock=0;
function make(rect={left:10,top:20,right:110,bottom:60,width:100,height:40},kind='volume'){
 const classes=new Set();
 return {kind,style:{setProperty(k,v){this[k]=v;}},attrs:{},classList:{add(...k){k.forEach(x=>classes.add(x));},remove(...k){k.forEach(x=>classes.delete(x));},contains(k){return classes.has(k);},toggle(k,v){v?classes.add(k):classes.delete(k);}},setAttribute(k,v){this.attrs[k]=v;},appendChild(){},contains(t){return t===this;},matches(s){if(s==='.switch,.field,.searchbar input')return false;if(s.startsWith('.sheet'))return kind==='sheet';return kind==='volume';},getBoundingClientRect(){return rect;}};
}
const target=make(),neighbor=make({left:116,top:20,right:160,bottom:60,width:44,height:40}),above=make({left:15,top:-28,right:105,bottom:12,width:90,height:40}),far=make({left:235,top:20,right:270,bottom:60,width:35,height:40}),blank=make(undefined,'blank');
for(const t of [target,neighbor,above,far,blank])t.closest=function(selector){return selector.includes('input')&&!selector.startsWith('.capsule')||selector==='[hidden]'||selector==='.shade'?null:this===blank?null:this;};
const root={...make(),dataset:{glass:'light'},contains:()=>true,appendChild(){},addEventListener(name,fn,options){(handlers[name]??=[]).push(fn);assert.equal(options.passive,true,'all glass event listeners must remain passive');},removeEventListener(name,fn){handlers[name]=(handlers[name]||[]).filter(f=>f!==fn);},getBoundingClientRect(){return {left:0,top:-40,right:320,bottom:300,width:320,height:340};}};root.classList.add('glass-rich-motion');
const ctx={root,window:{},quality:0,state:{settings:{}},performance:{now:()=>clock},document:{hidden:false,createElementNS:()=>make(),elementFromPoint(x,y){if(x>=235&&x<=270&&y>=20&&y<=60)return far;if(x>=116&&x<=160&&y>=20&&y<=60)return neighbor;if(x>15&&x<105&&y<12&&y>=-28)return above;if(x>=10&&x<=110&&y>=20&&y<=60)return target;return blank;}},glassInt:(s,k,d)=>s[k]??d,requestAnimationFrame:fn=>{callbacks.set(++serial,fn);return serial;},cancelAnimationFrame:id=>callbacks.delete(id),node:()=>make(),getComputedStyle:()=>({borderRadius:'20px'}),motionEnabled:()=>true,setTimeout:()=>1,clearTimeout:()=>{}};
vm.createContext(ctx);vm.runInContext(script.slice(script.indexOf('var glassLayers='),script.indexOf('function qualityMode()')),ctx);
const run=code=>vm.runInContext(code,ctx),emit=(name,e)=>[...(handlers[name]||[])].forEach(f=>f(e));
function flush(){const a=[...callbacks.values()];callbacks.clear();a.forEach(f=>f());clock+=16;}
function evt(x=92,y=40,type='touch',t=target){return {isPrimary:true,pointerId:1,button:0,buttons:0,clientX:x,clientY:y,pointerType:type,target:t};}
function raw(x,y){return {touches:[{clientX:x,clientY:y}],cancelable:true,preventDefault(){this.prevented=true;}};}
run('glassInit()');assert.equal(run('glassLayers.length'),6);assert.equal(handlers.touchmove.length,1);
assert(!handlers.click&&!handlers.contextmenu,'no gesture interception or click suppression');
const r=target.getBoundingClientRect();assert.equal(ctx.glassPoint(r,5,90).x,0);assert.equal(ctx.glassDistance(r,5,30),5);
emit('pointerdown',evt(113,40,'touch',blank));emit('touchstart',raw(113,40));flush();
assert(run("glassLayers[0].classList.contains('glass-visible')"));assert(run("glassLayers[0].classList.contains('glass-secondary')"));
assert(run("glassLayers.filter(l=>l.classList.contains('glass-visible')).length>=2"));
emit('pointercancel',evt(113,40,'touch',blank));let move=raw(159,40);emit('touchmove',move);flush();assert(!move.prevented);assert(run("glassLayers[0].classList.contains('glass-visible')"));
emit('scroll',{});flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));emit('touchend',{touches:[]});assert(!run("glassLayers[0].classList.contains('glass-visible')"));
emit('pointermove',evt(92,40,'mouse'));flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));assert(!run("glassLayers[0].classList.contains('glass-secondary')"));
emit('pointerup',evt(92,40,'mouse'));flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));
emit('pointerleave',evt(92,40,'mouse'));assert(!run("glassLayers[0].classList.contains('glass-visible')"));
ctx.quality=2;emit('pointerdown',evt());assert.equal(callbacks.size,0);
ctx.quality=1;emit('pointermove',evt(113,30,'mouse',blank));flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));
ctx.state.settings.modernInteraction=0;emit('pointerdown',evt());assert.equal(callbacks.size,0);
assert(!html.includes('glass-fused')&&!html.includes('glass-flow-body')&&!html.includes('glassClaim(')&&!html.includes('glassSuppressClick'));
console.log('Passive touch glow, nearby reflections, scroll cancellation, no merge or click interception passed');
// Pixel refraction uses a palette-aligned scene and actually samples displaced coordinates.
const scene=ctx.glassScenePixels(100,60,['#435372','#39425a','#a7bbef']);
assert.equal(scene.data.length,100*60*4);
assert.notEqual(ctx.glassSceneSample(scene,.1,.1,0),ctx.glassSceneSample(scene,.95,.95,0));
const rect={left:15,top:15,width:100,height:40,radius:20},base={left:0,top:0,width:200,height:120};
const off=ctx.glassLensPixels(scene,rect,base,0,100,40),normal=ctx.glassLensPixels(scene,rect,base,.55,100,40),full=ctx.glassLensPixels(scene,rect,base,1,100,40);
assert(off.data.every((v,i)=>i%4!==3||v===0),'0% lens is transparent');
let edge=(20*100+98)*4,center=(20*100+50)*4;
assert(full.data[edge+3]>normal.data[edge+3]&&normal.data[edge+3]>0);assert(full.data[edge+3]>full.data[center+3]*4);
assert(full.data[edge]!==normal.data[edge]||full.data[edge+2]!==normal.data[edge+2]);
assert.equal(full.data[3],0,'rounded corner clips lens');
let stripe={width:200,height:120,data:new Uint8ClampedArray(200*120*4)};
for(let y=0;y<120;y++)for(let x=0;x<200;x++){let i=(y*200+x)*4;stripe.data[i]=(Math.floor(x/4)%2)*255;stripe.data[i+3]=255;}
const stripeOff=ctx.glassLensPixels(stripe,rect,base,0,100,40),stripeOn=ctx.glassLensPixels(stripe,rect,base,1,100,40);
let shifted=0;for(let x=88;x<99;x++){let i=(20*100+x)*4;if(Math.abs(stripeOff.data[i]-stripeOn.data[i])>90)shifted++;}
assert(shifted>=2,'visible optical displacement, not only alpha or rim tint');
console.log('Palette scene, real pixel displacement, 0/55/100 strength, rounded clipping passed');
