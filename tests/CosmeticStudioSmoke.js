const fs=require('fs'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8');
const native=fs.readFileSync('src/LeviMusic.cpp','utf8');
const java=fs.readFileSync('standalone_browser/src/com/reaaurelis/levimusic/standalone/MusicPanel.java','utf8');

for(const forbidden of ['studioOrbit','studioRotate','studioAspect','studioWindow','studio-camera-veil','studio-open']){
  assert(!html.includes(forbidden),`obsolete split/orbit UI remains: ${forbidden}`);
}
assert(!java.includes('void studioWindow('),'obsolete Android split-window bridge remains');
assert(native.includes('studioRequest(value=="true")'),'dormant native compatibility route was unexpectedly removed');
assert(html.includes("['cosmetic','sparkle','Cosmetic']"),'Cosmetic missing from main navigation');
assert(html.includes("['home','search','library','cosmetic','settings']"),'Cosmetic page is not session-restorable');

for(const id of ['astralCrown','etherealWings','resonanceHalo','lunarSpirit']){
  assert(html.includes("id:'"+id+"'"),`missing real Beta2 cosmetic: ${id}`);
  assert(native.includes('lyra_cosmetic::catalog'),'native cosmetic snapshot is missing');
}
for(const feature of ['studio-workbench','studio-preview','CHARACTER PREVIEW','studioPreviewPose','studioSettings','Position offset','Reset cosmetic']){
  assert(html.includes(feature),`Cosmetic Studio control missing: ${feature}`);
}
assert(html.includes("['all','sparkle','All']")&&html.includes("['companion','companion','Companion']"),'type filters incomplete');
assert(native.includes('action=="cosmeticSetting"'),'native cosmetic command route missing');
assert(native.includes('action=="cosmeticPreview"'),'temporary native preview route missing');
assert(native.includes('setCosmeticPreview(value)'),'native preview selection is not forwarded');
assert(native.includes('applyCosmetic(item.id,"equipped","false")'),'exclusive slot persistence missing');
assert(native.includes('applyCosmetic(id,"enabled","true")'),'equip must also enable a cosmetic');
assert(!html.includes("studioSwitch('Enabled'"),'Studio must not expose a separate render-enable step');

assert(java.includes('api.github.com/repos/TerserahGw/Aurelis-Lyra/releases'));
assert(java.includes('setConnectTimeout(3000)')&&java.includes('setReadTimeout(4000)'));
assert(java.includes('total>262144')&&java.includes('setInstanceFollowRedirects(false)'));
assert(html.includes("setTimeout(function(){if(updateToast)updateToast.classList.remove('visible');},5000)"));
console.log('Beta2 Cosmetic Studio filters, controls and persistent native route passed');
