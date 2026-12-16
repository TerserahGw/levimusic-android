const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8'),script=html.match(/<script>([\s\S]+)<\/script>/)[1];new vm.Script(script);
const handlers={},callbacks=new Map();let serial=0,finds=0,clock=0;
function make(rect={left:10,top:20,right:110,bottom:60,width:100,height:40}){
 const classes=new Set();
 return {style:{setProperty(k,v){this[k]=v;}},attrs:{},classList:{add(...k){k.forEach(x=>classes.add(x));},remove(...k){k.forEach(x=>classes.delete(x));},contains(k){return classes.has(k);},toggle(k,v){v?classes.add(k):classes.delete(k);}},setAttribute(k,v){this.attrs[k]=v;},appendChild(){},contains(t){return t===this;},matches(selector){return selector!=='.sheet';},getBoundingClientRect(){return rect;}};
}
const target=make(),parent=make({left:5,top:15,right:115,bottom:65,width:110,height:50}),neighbor=make({left:116,top:20,right:160,bottom:60,width:44,height:40}),above=make({left:15,top:-28,right:105,bottom:12,width:90,height:40}),blank=make();
target.parentElement={closest:()=>parent};parent.parentElement=null;parent.contains=t=>t===target||t===parent;
for(const t of [target,parent,neighbor,above,blank])t.closest=function(selector){return selector.includes('input')||selector==='[hidden]'||selector==='.shade'?null:this===blank?null:this;};
const root={...make(),dataset:{glass:'light'},contains:()=>true,appendChild(){},addEventListener(name,fn,options){handlers[name]=fn;if(['touchmove','click','contextmenu'].includes(name))assert.equal(options.passive,false);else assert(options.passive);},removeEventListener(name){delete handlers[name];},getBoundingClientRect(){return {left:0,top:-40,right:320,bottom:300,width:320,height:340};}};root.classList.add('glass-rich-motion');
const ctx={root,window:{},quality:0,state:{settings:{}},performance:{now:()=>clock},document:{hidden:false,createElementNS:()=>make(),elementFromPoint(x,y){finds++;if(x>=116&&x<=160&&y>=20&&y<=60)return neighbor;if(x>15&&x<105&&y<12&&y>=-28)return above;if(x>=10&&x<=110&&y>=20&&y<=60)return target;return blank;}},glassInt:(s,k,d)=>s[k]??d,requestAnimationFrame:fn=>{callbacks.set(++serial,fn);return serial;},cancelAnimationFrame:id=>callbacks.delete(id),node:()=>make(),getComputedStyle:()=>({borderRadius:'20px'}),motionEnabled:()=>true};
vm.createContext(ctx);vm.runInContext(script.slice(script.indexOf('var glassLayers='),script.indexOf('function qualityMode()')),ctx);
const run=code=>vm.runInContext(code,ctx);function flush(){const a=[...callbacks.values()];callbacks.clear();a.forEach(f=>f());clock+=16;}
function evt(x=92,y=40,type='touch',t=target){return {isPrimary:true,pointerId:1,button:0,buttons:0,clientX:x,clientY:y,pointerType:type,target:t};}
run('glassInit()');assert.equal(run('glassLayers.length'),4);assert(!handlers.touchmove);
const r=target.getBoundingClientRect();assert.equal(ctx.glassPoint(r,5,90).x,0);assert.equal(ctx.glassPoint(r,5,90).y,100);assert.equal(ctx.glassDistance(r,5,30),5);
assert(ctx.glassLink({x:0,y:0},{x:20,y:0},5,5,false).fill.startsWith('M '));assert.equal(ctx.glassLink({x:0,y:0},{x:0,y:0},5,5),null);
handlers.pointerdown(evt());assert(handlers.touchmove);handlers.pointermove(evt(94,40));assert.equal(callbacks.size,1);flush();
assert(target.classList.contains('glass-push'));assert(run("glassLayers[0].classList.contains('glass-local')"));
assert(run("glassLayers[1].classList.contains('glass-secondary')"));assert(run("glassLayers[2].classList.contains('glass-visible')"));assert(run("glassLayers[3].classList.contains('glass-visible')"));
const pre=finds;handlers.pointermove(evt(95,40));flush();assert.equal(finds,pre,'near probes cached');
handlers.pointerup(evt());assert(!handlers.touchmove);assert(target.classList.contains('glass-rebound'));assert(!target.classList.contains('glass-push'));assert(run("glassLayers[0].classList.contains('glass-release')"));
handlers.pointerleave(evt());assert(run("glassLayers[0].classList.contains('glass-release')"));
// Fast scroll should cancel rather than turn into a pull.
handlers.pointerdown(evt());flush();handlers.pointermove(evt(92,70));assert(!handlers.touchmove);assert(!run("glassLayers[0].classList.contains('glass-visible')"));assert(!target.classList.contains('glass-push'));handlers.pointerup(evt());
// A held touch can stretch from its original control and form a visible bridge to an independent target.
handlers.pointerdown(evt());flush();clock+=200;
let prevented=false;handlers.touchmove({touches:[{clientX:122,clientY:40}],cancelable:true,preventDefault(){prevented=true;}});assert(prevented);
handlers.pointermove(evt(122,40,'touch',target));flush();
assert(run('glassTouch.pulling'));assert(run('glassMorph===glassTouch.origin'));assert(target.classList.contains('glass-push'));assert(neighbor.classList.contains('glass-merge'));assert(run("glassFluid.svg.classList.contains('glass-flow-on')"));assert(run("glassFluid.body.attrs.d.length>0"));assert(run("glassFluid.rim.attrs.d.length>0"));assert(!run("glassFluid.body.attrs.d.includes('NaN')"));
handlers.pointermove(evt(240,100,'touch',target));flush();assert(!neighbor.classList.contains('glass-merge'));assert(run("glassFluid.body.attrs.d.includes(' Q ')") );assert(!run("glassFluid.body.attrs.d.includes('240')"));
handlers.pointerup(evt(240,100));assert(!run("glassFluid.svg.classList.contains('glass-flow-on')"));assert(!handlers.touchmove);
let stopped=false;handlers.click({detail:1,preventDefault(){},stopImmediatePropagation(){stopped=true;}});assert(stopped);
handlers.pointermove(evt(113,30,'mouse',blank));flush();assert(run("glassLayers[0].classList.contains('glass-secondary')"));
handlers.scroll();assert(!run("glassLayers[0].classList.contains('glass-visible')"));
handlers.pointermove(evt(92,40,'mouse'));ctx.quality=1;flush();assert(!run("glassLayers[0].classList.contains('glass-visible')"));
ctx.quality=0;ctx.state.settings.modernInteraction=0;handlers.pointerdown(evt());assert.equal(callbacks.size,0);
assert(html.includes('pointer-events:none!important'));assert(html.includes('feDisplacementMap'));assert(html.includes('water-rebound'));
console.log('Liquid hold/pull, stable origin, single connected meniscus, nearby merge, drag click guard, scroll and quality tests passed');
// Geometry has open rim segments, no endpoint seam, and no floating separate ellipse.
let joined=ctx.glassLink({x:10,y:10},{x:30,y:10},7,6,false);
assert(joined.fill.endsWith(' Z'));assert(!joined.rim.includes(' Z'));
assert.equal((joined.rim.match(/M /g)||[]).length,2);
let extension=ctx.glassLink({x:10,y:10},{x:30,y:10},7,4,true);
assert(extension.fill.includes(' Q '));
let tangent=ctx.glassAnchor({left:0,top:0,width:100,height:40,radius:8},200,20);
assert(tangent.x>99&&tangent.x<=100&&Math.abs(tangent.y-20)<.1);
// Independently held popup buttons may merge, but the sheet itself and background cannot.
ctx.__origin=target;ctx.__near=neighbor;
const popupScope={},outer=neighbor.closest.bind(neighbor),orig=target.closest.bind(target);
target.closest=s=>s==='.shade'?popupScope:orig(s);
neighbor.closest=s=>s==='.shade'?null:outer(s);
run('glassFlowPaint(__origin,{x:122,y:40},{items:[{target:__near,distance:0}]})');
assert(!neighbor.classList.contains('glass-merge'));
console.log('Meniscus geometry and popup scope isolation verified');
