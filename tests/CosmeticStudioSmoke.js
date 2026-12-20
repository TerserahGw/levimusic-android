const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8');
const native=fs.readFileSync('src/LeviMusic.cpp','utf8');
const java=fs.readFileSync('standalone_browser/src/com/reaaurelis/levimusic/standalone/MusicPanel.java','utf8');

for(const forbidden of ['studioPreview','studioOrbit','studioRotate','studioZoom','studioAspect','studioWindow','studio-camera-veil','studio-open']){
  assert(!html.includes(forbidden),`obsolete split/orbit UI remains: ${forbidden}`);
}
assert(!java.includes('void studioWindow('),'obsolete Android split-window bridge remains');
assert(native.includes('studioRequest(value=="true")'),'dormant native compatibility route was unexpectedly removed');
assert(html.includes("['cosmetic','sparkle','Cosmetic']"),'Cosmetic missing from main navigation');
assert(html.includes("['home','search','library','cosmetic','settings']"),'Cosmetic page is not session-restorable');
assert(html.includes('studio-layout')&&html.includes('studio-detail')&&html.includes('studio-readiness'),'polished catalog structure missing');
assert(html.includes('Player attachment arrives in Beta2.'),'Beta1 scope is not stated honestly');

const start=html.indexOf("var studioCategory=");
const end=html.indexOf('function studioThumbnail',start);
const classes=new Set();
const ctx={
  ICONS:{},page:'home',player:false,preview:false,connected:true,state:{buildVersion:''},updateToast:null,
  window:{NativePanel:{}},NativePanel:{},root:{classList:{toggle(k,v){if(v)classes.add(k);else classes.delete(k);}}},
  node(){return {appendChild(){},replaceChildren(){},classList:{add(){}}};},button(){return {};},icon(){return {};},
  setTimeout(){return 1;},clearTimeout(){},console
};
vm.createContext(ctx);vm.runInContext(html.slice(start,end),ctx);
assert.equal(ctx.studioCatalog.reduce((n,c)=>n+c[3].length,0),16);
ctx.page='cosmetic';ctx.syncStudio();assert(classes.has('cosmetic-open'));
ctx.player=true;ctx.syncStudio();assert(!classes.has('cosmetic-open'));
for(const category of ctx.studioCatalog){
  assert.equal(category[3].length,4);
  for(const item of category[3])assert(item.length===3&&item.every(Boolean));
}

assert(java.includes('api.github.com/repos/TerserahGw/Aurelis-Lyra/releases'));
assert(java.includes('setConnectTimeout(3000)')&&java.includes('setReadTimeout(4000)'));
assert(java.includes('total>262144')&&java.includes('setInstanceFollowRedirects(false)'));
assert(html.includes("setTimeout(function(){if(updateToast)updateToast.classList.remove('visible');},5000)"));
console.log('Full-page Cosmetic catalog, removed camera ownership and bounded update notice passed');
