const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8'),script=html.match(/<script>([\s\S]+)<\/script>/)[1];new vm.Script(script);
const handlers={},callbacks=new Map();let serial=0,finds=0,clock=0;
function make(rect={left:10,top:20,right:110,bottom:60,width:100,height:40}){
 const classes=new Set();
 return {style:{setProperty(k,v){this[k]=v;}},classList:{add(...k){k.forEach(x=>classes.add(x));},remove(...k){k.forEach(x=>classes.delete(x));},contains(k){return classes.has(k);},toggle(k,v){v?classes.add(k):classes.delete(k);}},setAttribute(){},getBoundingClientRect(){return rect;}};
}
const target=make(),parent=make({left:5,top:15,right:115,bottom:65,width:110,height:50}),neighbor=make({left:116,top:20,right:160,bottom:60,width:44,height:40}),above=make({left:15,top:-28,right:105,bottom:12,width:90,height:40}),blank=make();
target.parentElement={closest:()=>parent};parent.parentElement=null;
for(const t of [target,parent,neighbor,above,blank])t.closest=function(selector){return selector.includes('input')||selector==='[hidden]'?null:this===blank?null:this;};
const root={...make(),dataset:{glass:'light'},contains:()=>true,appendChild(){},addEventListener(name,fn,options){handlers[name]=fn;assert(options.passive);},getBoundingClientRect(){return {left:0,top:0};}};root.classList.add('glass-rich-motion');
const ctx={root,window:{},quality:0,state:{settings:{}},performance:{now:()=>clock},document:{hidden:false,elementFromPoint(x,y){finds++;if(x>=116&&x<=160&&y>=20&&y<=60)return neighbor;if(x>15&&x<105&&y<12&&y>=-28)return above;if(x>=10&&x<=110&&y>=20&&y<=60)return target;return blank;}},glassInt:(s,k,d)=>s[k]??d,requestAnimationFrame:fn=>{callbacks.set(++serial,fn);return serial;},cancelAnimationFrame:id=>callbacks.delete(id),node:()=>make(),getComputedStyle:()=>({borderRadius:'20px'}),motionEnabled:()=>true};
vm.createContext(ctx);vm.runInContext(script.slice(script.indexOf('var glassLayers='),script.indexOf('function qualityMode()')),ctx);
const run=code=>vm.runInContext(code,ctx);function flush(){const a=[...callbacks.values()];callbacks.clear();a.forEach(f=>f());clock+=16;}
function evt(x=92,y=40,type='touch',t=target){return {isPrimary:true,pointerId:1,button:0,buttons:0,clientX:x,clientY:y,pointerType:type,target:t};}
run('glassInit()');assert.equal(run('glassLayers.length'),4);
const r=target.getBoundingClientRect();assert.equal(ctx.glassPoint(r,5,90).x,0);assert.equal(ctx.glassPoint(r,5,90).y,100);assert.equal(ctx.glassDistance(r,5,30),5);
handlers.pointerdown(evt());handlers.pointermove(evt(94,40));assert.equal(callbacks.size,1);flush();
assert(target.classList.contains('glass-push'));
assert(run("glassLayers[0].classList.contains('glass-visible')"));assert(run("glassLayers[0].classList.contains('glass-local')"));
assert(run("glassLayers[1].classList.contains('glass-secondary')"));assert(run("glassLayers[2].classList.contains('glass-visible')"));assert(run("glassLayers[3].classList.contains('glass-visible')"));
const pre=finds;handlers.pointermove(evt(95,40));flush();assert.equal(finds,pre,'near probes cached');
handlers.pointerup(evt());assert(target.classList.contains('glass-rebound'));assert(!target.classList.contains('glass-push'));assert(run("glassLayers[0].classList.contains('glass-release')"));
handlers.pointerleave(evt());assert(run("glassLayers[0].classList.contains('glass-release')"));
handlers.pointerdown(evt());flush();handlers.pointermove(evt(92,70));assert(!run("glassLayers[0].classList.contains('glass-visible')"));assert(!target.classList.contains('glass-push'));handlers.pointerup(evt());
handlers.pointermove(evt(113,30,'mouse',blank));flush();assert(run("glassLayers[0].classList.contains('glass-visible')"));assert(run("glassLayers[0].classList.contains('glass-secondary')"));
handlers.scroll();assert(!run("glassLayers[0].classList.contains('glass-visible')"));
handlers.pointermove(evt(92,40,'mouse'));ctx.quality=1;flush();assert(!run("glassLayers[0].classList.contains('glass-visible')"));
ctx.quality=0;ctx.state.settings.modernInteraction=0;handlers.pointerdown(evt());assert.equal(callbacks.size,0);
assert(html.includes('pointer-events:none!important'));assert(html.includes('feDisplacementMap'));assert(html.includes('water-rebound'));
console.log('Liquid morph, four-layer neighbor reflections, proximity cache, release, scroll, adaptive gates passed');
