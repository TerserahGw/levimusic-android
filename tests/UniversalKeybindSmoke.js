const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync('webui/index.html','utf8'),native=fs.readFileSync('src/UniversalKeybind.hpp','utf8');
const start=html.indexOf('var keybindCatalog='), catalog=html.slice(start,html.indexOf(';',start)+1);
const funcs=html.slice(html.indexOf('function androidKey('),html.indexOf('function keyDialog('));
const ctx={state:{settings:{}}};vm.createContext(ctx);vm.runInContext(catalog+funcs,ctx);
const list=vm.runInContext('keybindCatalog',ctx);assert.equal(list.length,48);
const rows=Array.from(native.matchAll(/\{"(key\w+)","([^"]+)",(\d+),"([^"]+)"\}/g)).map(m=>[m[1],m[2],+m[3],m[4]]);
assert.equal(JSON.stringify(list),JSON.stringify(rows));
assert.equal(ctx.androidKey({code:'KeyL',ctrlKey:true}),1064);
assert.equal(ctx.androidKey({code:'F1'}),131);assert.equal(ctx.androidKey({code:'Numpad5'}),149);
assert.equal(ctx.androidKey({code:'ArrowDown'}),20);assert.equal(ctx.androidKey({code:'MediaTrackNext'}),87);
assert.equal(ctx.keyName(0),'Unbound');assert.equal(ctx.keyName(1064),'Ctrl + L');assert.equal(ctx.keyName(149),'Num 5');
assert.equal(ctx.keyConflict('keySearch',43)[0],'keyOpen');ctx.state.settings.keyOpen=0;assert(!ctx.keyConflict('keySearch',43));
// Beta11 KEYBIND native guards: one dispatch path, no menu-open dead
// zone, no simulated injection, typing gate before execution.
const cpp=fs.readFileSync('src/LeviMusic.cpp','utf8');
assert(!cpp.includes('if(webVisible_)return false; // WebView dispatches'),
  'menu-open keybind dead zone must not return');
assert(!cpp.includes('keybindSimulate'),'no simulated keybind injection');
assert(cpp.includes('bool dispatchKey(int code,const char* source)'));
assert(cpp.includes('dispatchKey(code,"physical")'));
assert(cpp.includes('return dispatchKey(code,"webui")'));
assert(cpp.includes('action=="keybindTyping"'));
assert(cpp.includes('\\"keyLast\\":{\\"code\\":'));
assert(cpp.includes('{"keybindToast","Keybind action toast",5,0,1,true}'));
assert(cpp.includes('{"keybindTestMode","Keybind test mode (report only)",5,0,1,true}')||
       cpp.includes('{"keybindTestMode","Keybind test mode (report, do not execute)",5,0,1,true}'));
assert(cpp.includes('savedSettings_.try_emplace("keybindToast","false")'));
assert(cpp.includes('savedSettings_.try_emplace("keybindTestMode","false")'));
assert(!cpp.includes('if(e.keyCode==111){bindingAction_=-1'),
  'Esc must stay bindable in Classic capture');
assert(cpp.indexOf('lyra_keys::gate(action,code,textFocused)')<
       cpp.indexOf('const bool executed=invokeKey(action)'),
  'typing gate must run before execution');
assert(cpp.includes('keybindClassicCount'));
assert(cpp.includes('Physical keyboard: tap a row, press a key (Esc works)'));
console.log('Universal keybind native/Modern parity, Android key mapping, names and conflicts passed');
