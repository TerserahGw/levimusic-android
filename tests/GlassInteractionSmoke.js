const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8');
const script=html.match(/<script>([\s\S]+)<\/script>/)[1];
new vm.Script(script);
const handlers={},callbacks=new Map();let serial=0,finds=0;
function make(){
 const classes=new Set();
 return {style:{setProperty(k,v){this[k]=v;}},classList:{add(...k){k.forEach(x=>classes.add(x));},remove(...k){k.forEach(x=>classes.delete(x));},contains(k){return classes.has(k);},toggle(k,v){v?classes.add(k):classes.delete(k);}},setAttribute(){},getBoundingClientRect(){return {left:10,top:20,right:110,bottom:60,width:100,height:40};}};
}
const target=make(),parent=make(),blank=make();
target.parentElement={closest:()=>parent};parent.parentElement=null;
for(const t of [target,parent,blank])t.closest=function(selector){return selector.includes('input')||selector==='[hidden]'?null:this===blank?null:this;};
const root={dataset:{glass:'light'},contains:()=>true,appendChild(){},addEventListener(name,fn,options){handlers[name]=fn;assert(options.passive);},getBoundingClientRect(){return {left:0,top:0};}};
const ctx={root,quality:0,state:{settings:{}},document:{hidden:false,elementFromPoint(){finds++;return target;}},glassInt:(s,k,d)=>s[k]??d,requestAnimationFrame:fn=>{callbacks.set(++serial,fn);return serial;},cancelAnimationFrame:id=>callbacks.delete(id),node:make,getComputedStyle:()=>({borderRadius:'20px'}),motionEnabled:()=>true};
vm.createContext(ctx);vm.runInContext(script.slice(script.indexOf('var glassLayers='),script.indexOf('function qualityMode()')),ctx);
const run=code=>vm.runInContext(code,ctx);function flush(){const a=[...callbacks.values()];callbacks.clear();a.forEach(f=>f());}
function evt(x=50,y=40,type='touch',t=target){return {isPrimary:true,pointerId:1,button:0,buttons:0,clientX:x,clientY:y,pointerType:type,target:t};}
run('glassInit()');assert.equal(run('glassLayers.length'),2);
const r=target.getBoundingClientRect();
assert.equal(ctx.glassPoint(r,5,90).x,0);assert.equal(ctx.glassPoint(r,5,90).y,100);
assert.equal(ctx.glassDistance(r,5,30),5);
handlers.pointerdown(evt());handlers.pointermove(evt(52,40));assert.equal(callbacks.size,1);flush();
assert(run("glassLayers[0].classList.contains('glass-visible')"));
assert(run("glassLayers[1].classList.contains('glass-visible')"));
assert.equal(run("glassLayers[0].style['--gx']"),'42.0%');
handlers.pointerup(evt());assert(run("glassLayers[0].classList.contains('glass-release')"));
handlers.pointerleave(evt());assert(run("glassLayers[0].classList.contains('glass-release')"));
handlers.pointerdown(evt());flush();handlers.pointermove(evt(50,70));assert(!run("glassLayers[0].classList.contains('glass-visible')"));
handlers.pointerup(evt());
handlers.pointermove(evt(5,30,'mouse',blank));flush();assert(finds<=4);assert(run("glassLayers[0].classList.contains('glass-visible')"));
handlers.scroll();assert(!run("glassLayers[0].classList.contains('glass-visible')"));
handlers.pointermove(evt(50,40,'mouse'));ctx.quality=1;flush();assert(!run("glassLayers[0].classList.contains('glass-visible')"));
ctx.quality=0;ctx.state.settings.modernInteraction=0;handlers.pointerdown(evt());assert.equal(callbacks.size,0);
assert(html.includes('pointer-events:none!important'));console.log('Glass hover, near-touch, release, scroll cancellation, and quality gates passed');
