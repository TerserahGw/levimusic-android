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

// Beta6: glass header in fixed flex area, card list scrolls separately below it.
assert(html.includes('.studio-browser{display:flex;flex-direction:column;overflow:hidden'),'left column must be a flex column that does not scroll');
assert(html.includes('.studio-browser-head{position:relative;flex:none'),'studio header must be a fixed flex area, not sticky over cards');
assert(html.includes('.studio-grid{flex:1;min-height:0;align-content:start;overflow-y:auto'),'card list must scroll in its own area below the header');
assert(!html.includes('rgba(10,15,20,.92)'),'opaque black studio header must be gone');
assert(html.includes('.studio-browser-head{position:relative;flex:none;margin-bottom:10px;padding:8px;border-radius:14px;background:#ffffff06'),'ambient studio header must be translucent glass');
assert(html.includes('.lm-root[data-glass="frosted"] :is(.studio-browser-head,'),'frosted studio header treatment missing');
assert(html.includes('.lm-root[data-glass="light"] .studio-browser-head{'),'light studio header treatment missing');
assert(html.includes('studioScroll.left=grid.scrollTop')&&html.includes('grid.scrollTop=studioScroll.left'),'left scroll memory must track the card list');
assert(html.includes('studioScroll.right=previewCol.scrollTop')&&html.includes('previewCol.scrollTop=studioScroll.right'),'right scroll memory must be kept');

// Beta6: preset cards/tab removed; presets stay selectable in the right panel.
assert(!html.includes("['presets','sparkle','Presets']"),'Presets filter tab must be removed');
assert(!html.includes('presetNames.forEach')&&!html.includes("type:'presets'"),'preset cards must be removed from the catalog');
assert(html.includes("panel.appendChild(envControl('ambientComposition'))"),'preset dropdown must remain in the right panel');
assert(html.includes('allSettings.set("ambientComposition"'),'ambientComposition descriptor must remain');

// Beta6 six + Beta10 three new environment effects, full 8-key settings each (Beta11 adds ColorReact).
for(const name of ['Sakura Grove','Ocean Depths','Ember Volcano','Crystal Cave','Snowfall','Rainstorm','Deep Dark Sculk','End Void','Mangrove Fireflies']){
  assert(html.includes(name),'missing new environment visual: '+name);
}
{
  const vm=require('vm'),allSettings=new Map(),environmentCatalog=[];
  const data=html.split('\n').find(v=>v.startsWith('var newEnvs='));
  const rows=html.split('\n').slice(html.split('\n').indexOf(data),html.split('\n').indexOf(data)+10).join('\n');
  const cat=html.split('\n').find(v=>v.includes('environmentCatalog.push({id:e[0]'));
  const set=html.split('\n').find(v=>v.includes('allSettings.set(r[0],r)'));
  assert(data&&cat&&set,'newEnvs data/catalog/settings generation missing');
  vm.runInNewContext(rows+'\n'+cat+'\n'+set,{allSettings,environmentCatalog});
  assert.strictEqual(environmentCatalog.length,9);
  assert.strictEqual(allSettings.size,72);
  for(const k of allSettings.keys())assert(html.includes(k),'key string missing from html: '+k);
  for(const item of environmentCatalog){
    assert.strictEqual(item.keys.length,8,item.id);
    assert(item.keys[7].endsWith('ColorReact'),item.id+' ColorReact key');
    assert.strictEqual(item.enabled,item.keys[0]);
    assert.strictEqual(item.reactive,item.keys[6]);
    assert.strictEqual(item.colors.length,3,item.id);
    for(const k of item.keys)assert(allSettings.has(k),'missing allSettings entry '+k);
  }
  const spec=k=>Array.from(allSettings.get(k));
  assert.deepStrictEqual(spec('envSakuraEnabled'),['envSakuraEnabled','Sakura Grove',false]);
  assert.deepStrictEqual(spec('envSakuraDensity').slice(2),[100,200,0]);
  assert.deepStrictEqual(spec('envRainSize'),['envRainSize','Rain angle',100,250,25]);
  assert.deepStrictEqual(spec('envOceanSize').slice(1,3),['Caustic intensity',100]);
  assert.deepStrictEqual(spec('envEmberSize').slice(1,3),['Ground glow',100]);
  assert.deepStrictEqual(spec('envCrystalSpeed').slice(1,3),['Rotation speed',100]);
  assert.deepStrictEqual(spec('envSnowSpeed').slice(1,3),['Wind',100]);
  assert.deepStrictEqual(spec('envRainSpeed').slice(1,3),['Lightning frequency',100]);
  assert.deepStrictEqual(Array.from(spec('envSakuraColor')[3]),['Pink','White','Coral','Violet','Gold','Mint']);
  for(const pre of ['envSakura','envOcean','envEmber','envCrystal','envSnow','envRain','envSculk','envVoid','envFirefly']){
    assert.strictEqual(spec(pre+'Color')[3].length,6,pre+'Color options');
    assert.strictEqual(spec(pre+'Extra')[2],true,pre+'Extra default');
    assert.strictEqual(spec(pre+'Reactive')[2],true,pre+'Reactive default');
    // Beta11: Color reaction slider, default 100, range 0..200 (slider shows 100 when unset).
    assert.deepStrictEqual(spec(pre+'ColorReact'),[pre+'ColorReact','Color reaction (%)',100,200,0],pre+'ColorReact spec');
  }
}
assert(html.includes('allSettings.set("ambientCaveEnv",["ambientCaveEnv","Cave environment",0,["None","Ember Volcano","Crystal Cave","Deep Dark Sculk"]])'),'ambientCaveEnv descriptor missing');
assert(html.includes('allSettings.set("ambientNightEnv",["ambientNightEnv","Night surface environment",0,["None","Mangrove Fireflies"]])'),'ambientNightEnv descriptor missing');
assert(html.includes('allSettings.set("ambientWaterEnv",["ambientWaterEnv","Underwater environment",0,["None","Ocean Depths"]])'),'ambientWaterEnv descriptor missing');
assert(html.includes('"ambientCaveTheme","ambientWaterTheme","ambientCaveEnv","ambientWaterEnv","ambientNightEnv","ambientLivingBeat"'),'cave/water env must be in Ambient Environment group');
assert(html.includes('if(item.colors){box.style.background='),'envArt must render distinct colors for new effects');
console.log('Beta6 studio layout + new environments passed');

assert(html.includes('.studio-env-card{content-visibility:auto;contain-intrinsic-size:auto 80px}'),'offscreen env cards defer paint without changing card height');
assert(html.includes('.quality-light .env-art *{animation:none!important}'),'light tier pauses env preview animation');
console.log('Beta7 cosmetic deferral passed');

// Beta11: representative color-reaction preview (simulated beat, hue driven by --cr) + label + live slider.
for(const token of ['env-react-preview','env-beat','hue-rotate(calc(var(--cr,100)*.45deg))','COLOR REACTION ','cr-label',"key.endsWith('ColorReact')",'a.style.setProperty(\'--cr\',x)']){
  assert(html.includes(token),'missing color-reaction preview token: '+token);
}
assert(html.includes("art.classList.toggle('beat',envReactive(item)&&cr>0)"),'beat preview must require reactive + ColorReact>0');
assert(html.includes('.lm-no-motion .env-art *{animation:none!important}'),'reduced-motion must stop beat preview');
console.log('Beta11 color-reaction studio preview passed');
