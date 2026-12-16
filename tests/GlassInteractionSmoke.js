const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8'),script=html.match(/<script>([\s\S]+)<\/script>/)[1];new vm.Script(script);
const handlers={},callbacks=new Map();let serial=0,clock=0;
function make(rect={left:10,top:20,right:110,bottom:60,width:100,height:40},kind='volume'){
 const classes=new Set();
 return {kind,style:{setProperty(k,v){this[k]=v;}},attrs:{},classList:{add(...k){k.forEach(x=>classes.add(x));},remove(...k){k.forEach(x=>classes.delete(x));},contains(k){return classes.has(k);},toggle(k,v){v?classes.add(k):classes.delete(k);}},setAttribute(k,v){this.attrs[k]=v;},appendChild(){},contains(t){return t===this;},matches(s){if(s==='.switch,.field,.searchbar input')return false;if(s.startsWith('.sheet'))return kind==='sheet';return kind==='volume';},getBoundingClientRect(){return rect;}};
}
const target=make(),neighbor=make({left:116,top:20,right:160,bottom:60,width:44,height:40}),above=make({left:15,top:-28,right:105,bottom:12,width:90,height:40}),far=make({left:235,top:20,right:270,bottom:60,width:35,height:40}),blank=make(undefined,'blank');
for(const t of [target,neighbor,above,far,blank])t.closest=function(selector){return selector.includes('input')&&!selector.startsWith('.capsule')||selector==='[hidden]'||selector==='.shade'?null:this===blank?null:this;};
const root={...make(),dataset:{glass:'light'},contains:()=>true,appendChild(){},addEventListener(name,fn,options){(handlers[name]??=[]).push(fn);if(['click','contextmenu'].includes(name))assert.equal(options.passive,false);},removeEventListener(name,fn){handlers[name]=(handlers[name]||[]).filter(f=>f!==fn);},getBoundingClientRect(){return {left:0,top:-40,right:320,bottom:300,width:320,height:340};}};root.classList.add('glass-rich-motion');
const ctx={root,window:{},quality:0,state:{settings:{}},performance:{now:()=>clock},document:{hidden:false,createElementNS:()=>make(),elementFromPoint(x,y){if(x>=235&&x<=270&&y>=20&&y<=60)return far;if(x>=116&&x<=160&&y>=20&&y<=60)return neighbor;if(x>15&&x<105&&y<12&&y>=-28)return above;if(x>=10&&x<=110&&y>=20&&y<=60)return target;return blank;}},glassInt:(s,k,d)=>s[k]??d,requestAnimationFrame:fn=>{callbacks.set(++serial,fn);return serial;},cancelAnimationFrame:id=>callbacks.delete(id),node:()=>make(),getComputedStyle:()=>({borderRadius:'20px'}),motionEnabled:()=>true};
vm.createContext(ctx);vm.runInContext(script.slice(script.indexOf('var glassLayers='),script.indexOf('function qualityMode()')),ctx);
const run=code=>vm.runInContext(code,ctx),emit=(name,e)=>[...(handlers[name]||[])].forEach(f=>f(e));
function flush(){const a=[...callbacks.values()];callbacks.clear();a.forEach(f=>f());clock+=16;}
function evt(x=92,y=40,type='touch',t=target){return {isPrimary:true,pointerId:1,button:0,buttons:0,clientX:x,clientY:y,pointerType:type,target:t};}
function raw(x,y){return {touches:[{clientX:x,clientY:y}],cancelable:true,preventDefault(){this.prevented=true;}};}
run('glassInit()');assert.equal(run('glassLayers.length'),5);assert.equal(handlers.touchmove.length,1);
const r=target.getBoundingClientRect();assert.equal(ctx.glassPoint(r,5,90).x,0);assert.equal(ctx.glassDistance(r,5,30),5);
const a=ctx.glassRect(target),b=ctx.glassRect(neighbor),pair=ctx.glassPair(a,b);
assert(pair);assert.equal(pair.gap,6);assert.equal(ctx.glassPair(a,ctx.glassRect(far)),null);
assert(ctx.glassPair(a,ctx.glassRect(above)));
const path=ctx.glassUnion(pair,.8,{left:0,top:0,sx:1,sy:1});assert(path.startsWith('M '));assert(path.endsWith(' Z'));assert.equal((path.match(/M /g)||[]).length,1);assert(!path.includes('NaN'));assert((path.match(/ L /g)||[]).length>80);
// Raw finger illumination from blank space persists across pointer cancellation and scroll.
emit('pointerdown',evt(113,40,'touch',blank));emit('touchstart',raw(113,40));flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));assert(run("glassLayers[0].classList.contains('glass-secondary')"));
emit('pointercancel',evt(113,40,'touch',blank));emit('touchmove',raw(159,40));flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));emit('scroll',{});flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));emit('touchend',{touches:[]});assert(!run("glassLayers[0].classList.contains('glass-visible')"));
// Quick direction toward an actual neighbor claims drag and replaces both outlines.
emit('pointerdown',evt());emit('touchstart',raw(92,40));flush();assert.equal(handlers.touchmove.length,2);
let move=raw(116,40);emit('touchmove',move);flush();assert(move.prevented);assert(run('glassTouch.pulling'));assert(target.classList.contains('glass-fused'));assert(neighbor.classList.contains('glass-fused'));assert(run("glassFluid.svg.classList.contains('glass-flow-on')"));assert(run("glassFluid.body.attrs.d.endsWith(' Z')"));
// No bridge or free extension in empty space / distant control.
emit('touchmove',raw(245,40));flush();assert(!target.classList.contains('glass-fused'));assert(!far.classList.contains('glass-fused'));assert.equal(run("glassFluid.body.attrs.d"),'');
emit('touchmove',raw(116,40));flush();assert(neighbor.classList.contains('glass-fused'));emit('touchend',{touches:[]});assert(!target.classList.contains('glass-fused'));assert.equal(handlers.touchmove.length,1);
let stopped=false;emit('click',{detail:1,preventDefault(){},stopImmediatePropagation(){stopped=true;}});assert(stopped);
// Drag in a wrong direction cannot fuse; a tiny tap must not be captured.
emit('pointerdown',evt());let tap=raw(93,40);emit('touchmove',tap);flush();assert(!tap.prevented);assert(!run('glassTouch.pulling'));emit('pointerup',evt());
emit('pointerdown',evt());let wrong=raw(75,85);emit('touchmove',wrong);flush();assert(!wrong.prevented);assert(!run('glassTouch.pulling'));emit('pointerup',evt());
// Popup scope isolation, independent surfaces only.
const orig=neighbor.closest;neighbor.closest=s=>s==='.shade'?{}:orig.call(neighbor,s);
emit('pointerdown',evt());let cross=raw(116,40);emit('touchmove',cross);flush();assert(!cross.prevented);assert(!neighbor.classList.contains('glass-fused'));emit('pointerup',evt());neighbor.closest=orig;
ctx.quality=2;emit('pointerdown',evt());assert.equal(callbacks.size,0);
ctx.quality=1;emit('pointermove',evt(113,30,'mouse',blank));flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));
ctx.state.settings.modernInteraction=0;emit('pointerdown',evt());assert.equal(callbacks.size,0);
assert(html.includes('pointer-events:none!important'));assert(!html.includes('feDisplacementMap'));assert(!html.includes('glass-flow-rim'));
console.log('Fusion contour, immediate direction, gap/no free morph, popup isolation, raw touch glow during scroll and quality passed');
