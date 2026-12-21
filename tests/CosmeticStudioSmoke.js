const fs=require('fs'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8');
const native=fs.readFileSync('src/WorldLyrics3D.hpp','utf8');
for(const old of ['Astral Crown','Ethereal Wings','Resonance Halo','Lunar Spirit','cosmeticPreview','studioPreviewPose']){
  assert(!html.includes(old),'old player cosmetic remains in UI: '+old);
}
for(const name of ['Aurora','Celestial Nebula','Meteor Shower','Constellations','Astral Halo','Celestial Stream','Living Atmosphere','Musical Trails','Ground Visualizer','Holographic Now Playing']){
  assert(html.includes(name),'missing environment visual: '+name);
}
for(const token of ['studio-workbench','studio-browser','studio-preview','overflow-y:auto','Search environment visuals','ENVIRONMENT PREVIEW','VISUAL SETTINGS']){
  assert(html.includes(token),'missing Environment Studio layout token: '+token);
}
assert(html.includes("i!==4&&(i!==6"),'Environment Visual settings section is still exposed in Settings navigation');
assert(native.includes('player cosmetics removed; Cosmetic Studio now manages Environment Visuals'),'player cosmetic world render pass still active');
console.log('Beta5 Environment Visual Studio boundaries passed');

assert(html.includes('grid-template-columns:1fr;gap:7px'),'environment list must use a clean single-column card list');
assert(html.includes('.studio-browser,.studio-preview{min-height:0;overflow-y:auto'),'left and right panes must scroll independently');
