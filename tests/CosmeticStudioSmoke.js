const fs=require('fs'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8');
const native=fs.readFileSync('src/WorldLyrics3D.hpp','utf8');
const core=fs.readFileSync('src/LeviMusic.cpp','utf8');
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

assert(html.includes('.studio-grid{display:grid;grid-template-columns:1fr;gap:6px'),'environment list must use a clean single-column card list');
assert(html.includes('.studio-browser,.studio-preview{position:relative;min-height:0;overflow-y:auto'),'left and right panes must scroll independently');

assert(html.includes("['cosmetic','visual','Cosmetic']"));
assert(html.includes("visual:'<path"));
assert(html.includes("if(key==='ambientEnvironment'&&value===false)return"));
assert(!html.includes("keys:['ambientEnvironment','ambientAuroraMode'"));
assert(html.includes("'studio-type-tab'+(studioCategory===x[0]?' chosen':''"));
assert(html.includes('.studio-search{display:flex;align-items:center;gap:8px;min-height:38px'));
assert(html.includes('grid-template-columns:76px minmax(0,1fr) auto'));
assert(html.includes('.env-art.large{width:100%;height:142px'));

for(const token of ['.aurora-band{','.nebula-cloud{','.meteor-line{','.halo-ring{','.stream-line,.trail-line{','.particle-dot{','.ground-ring{','.holo-card{'])assert(html.includes(token),'missing 2D preview style: '+token);
assert(html.includes('.studio-browser:after,.studio-preview:after{'),'missing bottom blur edge');
assert(html.includes('.studio-preview:before{'),'missing top blur edge');
assert(html.includes('backdrop-filter:blur(15px)'),'header must blur items passing underneath');
assert(html.includes('.studio-search{display:flex')&&html.includes('background:transparent;border:1px solid #ffffff13'),'search surface must be transparent glass');

assert(html.includes("enabled:'ambientAuroraEnabled'"),'Aurora status must use its dedicated toggle');
assert(html.includes("keys:['ambientAuroraEnabled','ambientAuroraMode'"),'Aurora toggle must be exposed in Environment Studio');
assert(!html.includes("enabled:'ambientEnvironment',reactive:'ambientMusicAurora'"),'Aurora must not use the Environment master as its own status');

assert(native.includes('inline std::atomic<bool> ambientAuroraEnabled{true};'),'Aurora runtime toggle must default on');
assert(native.includes('ambientAuroraEnabled.load()&&(style==4||style==7||(style==8&&ambientAurora.load()))'),'Aurora toggle must gate all Aurora render styles');
assert(core.includes('{"ambientAuroraEnabled","Aurora",19,0,1,true}'),'Aurora toggle setting row missing');
assert(core.includes('lm_world3d::ambientAuroraEnabled=v=="true"||v=="1"'),'Aurora toggle setter missing');

assert(html.includes('allSettings.set("ambientAuroraEnabled",["ambientAuroraEnabled","Aurora",true])'),'Aurora UI descriptor missing');
assert(html.includes('.lm-root[data-glass="light"] .studio-preview-hero'),'Cosmetic preview must receive subtle Light Glass treatment');
