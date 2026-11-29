/* LeviMusic 1.7.2 Beta2 development — Gameface DOM presentation.
 * No remote scripts, no native offsets, no modification of vanilla React root.
 * The native host must implement the versioned bindings described in README.md.
 */
(function () {
  'use strict';
  if (window.LeviMusicOreUI) return;
  var root, panel, content, status, mini, cover, title, artist, seek, time, nav, settings;
  var open = false, tab = 'playing', pending = false, stopped = false, connected = false, timer = null, last = '';
  var inGameProbe = window.__LM_OREUI_DIAGNOSTIC === true;
  var preview = inGameProbe || /(?:\?|&)levimusicPreview=1(?:&|$)/.test(location.search);
  var state = {version:1, title:'LeviMusic', artist:'Aurelis Online', playing:false, compact:true, animation:true, elapsed:0, duration:0, repeat:0, shuffle:false, volume:75, tracks:[], queue:[], playlists:[], lyrics:[], settings:{}, palette:['#435372','#39425a','#a7bbef']};
  var safe = function (v) { return String(v == null ? '' : v); };
  function node(tag, cls, txt) {
    var n = document.createElement(tag); if (cls) n.className = cls;
    if (txt != null) n.textContent = safe(txt); return n;
  }
  function button(text, fn, cls) {
    var b = node('button', cls || 'lm-button', text); b.type = 'button';
    b.addEventListener('click', fn); return b;
  }
  function append(parent, children) { children.forEach(function (n) { parent.appendChild(n); }); return parent; }
  function number(v, min, max) { v = Number(v); return isFinite(v) ? Math.max(min, Math.min(max,v)) : min; }
  function stamp(ms) { var s = Math.floor(number(ms,0,86400000)/1000); return Math.floor(s/60)+':'+('0'+s%60).slice(-2); }
  function hex(v, fallback) { return /^#[0-9a-fA-F]{6}$/.test(v || '') ? v : fallback; }
  function art(n,url) {
    // Host should supply a same-view resource URI or a vetted HTTPS thumbnail.
    if (typeof url !== 'string' || !/^(https:\/\/|coui:\/\/|data:image\/(?:png|jpeg);base64,)/i.test(url) || url.length > 524288) {
      n.removeAttribute('src'); n.style.visibility = 'hidden'; return;
    }
    if(n.getAttribute('src') !== url) n.setAttribute('src',url);
    n.style.visibility = 'visible';
  }
  var colors=['#435372','#39425a','#a7bbef'], paletteTarget='', paletteSerial=0;
  function applyPalette(s) {
    var p=Array.isArray(s.palette)?s.palette:[];
    var target=[hex(p[0],'#435372'),hex(p[1],'#39425a'),hex(p[2],'#a7bbef')], key=target.join(',');
    if(key===paletteTarget&&s.animation!==false)return;
    paletteTarget=key;var serial=++paletteSerial, from=colors.slice(), start=Date.now();
    function mix(a,b,t){var out='#';for(var i=1;i<7;i+=2){var x=parseInt(a.slice(i,i+2),16),y=parseInt(b.slice(i,i+2),16);out+=('0'+Math.round(x+(y-x)*t).toString(16)).slice(-2);}return out;}
    function frame(){
      if(serial!==paletteSerial||!root)return;
      var t=s.animation===false||!open?1:Math.min(1,(Date.now()-start)/620);
      t=t*t*(3-2*t);colors=from.map(function(c,i){return mix(c,target[i],t);});
      ['--lm-a','--lm-b','--lm-accent'].forEach(function(k,i){root.style.setProperty(k,colors[i]);});
      if(t<1){if(window.requestAnimationFrame)window.requestAnimationFrame(frame);else setTimeout(frame,16);}
    }frame();
  }
  function showStatus(message) { if(status) status.textContent = message; }
  function call(name, payload) {
    if (!window.engine || typeof engine.call !== 'function') return Promise.reject(new Error('Gameface bridge unavailable'));
    return new Promise(function(resolve,reject) {
      var t = setTimeout(function(){reject(new Error('Native binding timed out'));},1800);
      try { var invoke=function(){engine.call(name,JSON.stringify(payload || {})).then(function(v){clearTimeout(t);resolve(v);},function(e){clearTimeout(t);reject(e);});};if(engine.whenReady&&typeof engine.whenReady.then==='function')engine.whenReady.then(invoke,reject);else invoke(); }
      catch(e){clearTimeout(t);reject(e);}
    });
  }
  function command(action, value) {
    if(preview) {
      if(action==='toggle') state.playing=!state.playing;
      if(action==='seek') state.elapsed=value;
      if(action==='volume') state.volume=value;
      if(action==='repeat') state.repeat=(state.repeat+1)%3;
      if(action==='shuffle') state.shuffle=!state.shuffle;
      if(action==='setting') {state.settings[value.key]=value.value; if(value.key==='compactUi')state.compact=value.value;if(value.key==='animation')state.animation=value.value;}
      if(action==='next'||action==='previous'||action==='play') {
        var list=state.queue, track=action==='play'?list.filter(function(t){return t.id===value;})[0]:list[(state.demoIndex+(action==='next'?1:list.length-1))%list.length];
        if(track){state.demoIndex=list.indexOf(track);state.title=track.title;state.artist=track.artist;state.palette=track.palette;state.elapsed=0;}
      }
      if(action==='search')state.tracks=state.queue.filter(function(t){return (t.title+' '+t.artist).toLowerCase().indexOf(safe(value).toLowerCase())!==-1;});
      if(action==='stop'){state.playing=false;state.elapsed=0;}
      render(true);return;
    }
    if(!connected){showStatus('Native connection unavailable • legacy UI retained');return;}
    call('LeviMusicCommand',{version:1,action:action,value:value}).then(function(result){if(result===false||result==='false'){showStatus('Action unavailable');return;}poll();},function(){showStatus('Command failed; use legacy player');});
  }
  function poll(){
    if(stopped || !open || pending || preview) return;
    pending=true;
    call('LeviMusicSnapshot',{version:1}).then(function(v){
      if(typeof v==='string')v=JSON.parse(v);
      if(!v || v.version!==1) throw new Error('Protocol mismatch');
      var first=!connected;state=v;connected=true;pending=false;render(false);if(first)command('visibility',true);
    }).catch(function(){pending=false;connected=false;showStatus('Native bridge not installed • preview only');});
  }
  function schedule(){if(timer!==null)clearInterval(timer);timer=open&&!preview?setInterval(poll,500):null;if(open)poll();}
  function setOpen(v){
    open=!!v;root.classList.toggle('lm-open',open);
    panel.setAttribute('aria-hidden',String(!open));mini.setAttribute('aria-expanded',String(open));
    if(open){render(true);if(connected||preview)command('visibility',true);}
    else if(connected&&!preview) command('visibility',false);
    schedule();
  }
  function select(t){if(tab!==t){content.textContent='';}tab=t;render(true);if(t==='queue')command('queueRefresh');if(t==='library')command('playlistList');}
  function range(label,value,max,fn,min) {
    var wrap=node('label','lm-range');var caption=node('span','',label);
    var input=node('input');input.type='range';input.min=min==null?0:min;input.max=Math.max(1,max);input.value=number(value,Number(input.min),max);
    input.addEventListener('change',function(){fn(Number(input.value));});
    append(wrap,[caption,input]);return {wrap:wrap,input:input};
  }
  function row(track, actions) {
    var item=node('div','lm-row');var img=node('img','lm-thumb');art(img,track.art);
    var text=node('div','lm-row-text');append(text,[node('strong','',track.title),node('small','',track.artist)]);
    append(item,[img,text]);actions.forEach(function(a){item.appendChild(button(a[0],a[1],'lm-icon'));});return item;
  }
  function tracks(parent,list,mode) {
    if(!Array.isArray(list)||!list.length){parent.appendChild(node('div','lm-empty','No tracks to show'));return;}
    list.slice(0,300).forEach(function(t){
      if(!t||typeof t.id!=='string')return;
      var actions=[['Play',function(){command(mode==='queue'?'queuePlay':mode==='playlist'?'playlistPlay':'play',t.id);}]];
      if(mode==='search'){actions.push(['+ Queue',function(){command('queueAdd',t.id);}]);if(state.activePlaylist)actions.push(['Save to '+state.activePlaylist,function(){command('playlistAdd',t.id);}]);}
      if(mode==='queue')actions.push(['Remove',function(){command('queueRemove',t.id);}]);
      if(mode==='playlist')actions.push(['Remove',function(){command('playlistRemove',t.id);}]);
      parent.appendChild(row(t,actions));
    });
  }
  function playingPage(){
    var a=node('section','lm-playing');var visual=node('div','lm-art');cover=node('img');art(cover,state.art);append(visual,[cover]);
    var details=node('div','lm-details');title=node('h1','',state.title);artist=node('p','lm-muted',state.artist);
    var timing=range('',state.elapsed,state.duration,function(v){command('seek',v);});seek=timing.input;
    time=node('div','lm-time',stamp(state.elapsed)+' / '+stamp(state.duration));
    var transport=node('div','lm-transport');
    append(transport,[button('Previous',function(){command('previous');}),button(state.playing?'Pause':'Play',function(){command('toggle');},'lm-primary'),button('Next',function(){command('next');})]);
    var opts=node('div','lm-transport');append(opts,[button(['Repeat off','Repeat all','Repeat one'][number(state.repeat,0,2)]||'Repeat',function(){command('repeat');}),button(state.shuffle?'Shuffle on':'Shuffle off',function(){command('shuffle');}),button('Stop',function(){command('stop');})]);
    append(details,[node('div','lm-kicker','NOW PLAYING'),title,artist,timing.wrap,time,transport,opts,range('Volume',state.volume,100,function(v){command('volume',v);}).wrap]);
    append(a,[visual,details]);content.appendChild(a);
  }
  function searchPage(){
    var f=node('form','lm-search');var q=node('input');q.type='text';q.placeholder='Search songs or paste a YouTube / Spotify URL';q.setAttribute('aria-label','Search music');
    var go=node('button','lm-primary','Search');go.type='submit';f.appendChild(q);f.appendChild(go);f.addEventListener('submit',function(e){e.preventDefault();if(q.value.trim())command('search',q.value.trim().slice(0,2048));});
    content.appendChild(f);var list=node('div','lm-list');list.id='lm-results';tracks(list,state.tracks,'search');content.appendChild(list);
  }
  function libraryPage(){
    var f=node('form','lm-search');var q=node('input');q.placeholder='Playlist name or public playlist URL';var go=node('button','lm-primary','Create / import');go.type='submit';append(f,[q,go]);f.addEventListener('submit',function(e){e.preventDefault();if(q.value.trim())command('playlistCreate',q.value.trim().slice(0,2048));});content.appendChild(f);
    var list=node('div','lm-list');(state.playlists||[]).forEach(function(p){var r=node('div','lm-row');append(r,[node('strong','',p.name||p),button('Open',function(){command('playlistOpen',p.name||p);})]);list.appendChild(r);});content.appendChild(list);
    if(state.activePlaylist){content.appendChild(node('h2','',state.activePlaylist));tracks(content,state.playlistTracks,'playlist');}
  }
  function lyricsPage(){
    var list=node('div','lm-lyrics');list.id='lm-lyrics';content.appendChild(list);updateLyrics();
  }
  function updateLyrics(){
    var list=document.getElementById('lm-lyrics');if(!list)return;
    var items=Array.isArray(state.lyrics)?state.lyrics:[];var at=-1;
    for(var i=0;i<items.length;i++)if(Number(items[i].ms)<=state.elapsed)at=i;else break;
    var sig=String(at)+':'+items.length+':'+safe(state.title);
    if(list.getAttribute('data-sig')!==sig){
      list.setAttribute('data-sig',sig);list.textContent='';
      if(!items.length){list.appendChild(node('p','lm-empty','No synchronized lyrics available'));return;}
      items.slice(Math.max(0,at-3),Math.max(0,at)+5).forEach(function(l,j){var actual=Math.max(0,at-3)+j;var line=node('div',actual===at?'lm-line lm-current':'lm-line');line.appendChild(node('span','',l.line));if(l.romanized)line.appendChild(node('small','',l.romanized));list.appendChild(line);});
    }
    var line=list.querySelector('.lm-current');if(!line||at<0)return;
    var cue=items[at],words=Array.isArray(cue.words)?cue.words:[];
    if(!words.length)return;
    var span=line.querySelector('span');if(span.getAttribute('data-words')!=='1'){
      span.textContent='';span.setAttribute('data-words','1');words.forEach(function(w){span.appendChild(node('i','lm-word',w.text));});
    }
    var els=span.querySelectorAll('.lm-word');for(var k=0;k<els.length;k++)els[k].classList.toggle('lm-sung',state.elapsed>=Number(words[k].startMs));
  }
  var settingGroups=[
    ['Appearance',[['compactUi','Compact UI',true],['animation','Smooth motion',true],['hud','Show HUD',true],['hudLyrics','HUD lyrics',true],['hudTheme','HUD style',0,5],['hudSize','HUD size',84,125,55]]],
    ['Lyrics',[['lyrics','Synchronized lyrics',true],['romanizeLyrics','Romanization',true],['worldLyrics3D','3D floating lyrics',true],['worldFont','3D font style',0,1],['lyricTrailFollow','Follow player',true],['lyricPalette','3D palette',0,9],['hudLyricPosition','HUD lyric position',0,3]]],
    ['First person lyrics',[['lyricDistance','Distance',22,60,12],['lyricHeight','Height',0,30],['lyricVerticalRange','Scatter height',2,15],['lyricFontSize','Size (%)',115,200,60],['lyricScatterFov','Scatter FOV',60,140],['firstPlacement','Layout',0,2]]],['Other camera lyrics',[['otherDistance','Distance',18,80,18],['otherHeight','Height',0,40],['otherVerticalRange','Scatter height',4,15],['otherFontSize','Size (%)',140,200,60],['otherArcSpread','Arc spread',180,330,60],['otherPlacement','Layout',2,2]]],['Camera & experimental',[['cinematicAfk','Cinematic AFK',false],['cinematicDelay','AFK delay',15,60,10],['immersiveSound','Immersive sound',false],['immersiveMode','Environment mode',0,2],['lyricBeats','3D lyric beats',false]]]
  ];
  function settingsPage(){
    settings=node('div','lm-settings');settingGroups.forEach(function(g){
      var group=node('section','lm-setting-group');group.appendChild(node('h2','',g[0]));g[1].forEach(function(spec){
        var key=spec[0],value=state.settings&&state.settings[key]!=null?state.settings[key]:spec[2];
        if(key==='compactUi')value=state.compact;if(key==='animation')value=state.animation;
        if(typeof spec[2]==='boolean'){
          var row=node('label','lm-setting');var check=node('input');check.type='checkbox';check.checked=!!value;check.addEventListener('change',function(){command('setting',{key:key,value:check.checked});});append(row,[node('span','',spec[1]),check]);group.appendChild(row);
        }else group.appendChild(range(spec[1],value,spec[3],function(v){command('setting',{key:key,value:v});},spec[4]).wrap);
      });settings.appendChild(group);
    });content.appendChild(settings);
  }
  function render(force){
    if(!root)return;root.classList.toggle('lm-compact',!!state.compact);root.classList.toggle('lm-no-motion',state.animation===false);applyPalette(state);
    mini.textContent=inGameProbe&&!open?'LeviMusic UI test':(state.playing?'♫  ':'▷  ')+(state.title||'LeviMusic');
    showStatus(preview?(inGameProbe?'Gameface visual test • simulated controls':'Design preview • simulated data'):connected?'Native connection ready':'Waiting for native Gameface bindings');
    nav.querySelectorAll('button').forEach(function(b){b.classList.toggle('lm-selected',b.getAttribute('data-tab')===tab);});
    var signature=JSON.stringify([tab,state.volume,state.title,state.artist,state.art,state.playing,state.repeat,state.shuffle,state.compact,state.animation,state.playlists,state.activePlaylist,state.playlistTracks,state.tracks,state.queue,state.settings]);
    if(!open)return;
    if(force||signature!==last){
      last=signature;var oldSearch=content.querySelector('form input');var oldValue=oldSearch?oldSearch.value:'';var focused=oldSearch&&document.activeElement===oldSearch;var scroll=content.scrollTop;
      content.textContent='';content.classList.remove('lm-enter');void content.offsetWidth;content.classList.add('lm-enter');
      if(tab==='playing')playingPage();else if(tab==='search')searchPage();else if(tab==='queue')tracks(content,state.queue,'queue');else if(tab==='library')libraryPage();else if(tab==='lyrics')lyricsPage();else settingsPage();
      var newSearch=content.querySelector('form input');if(newSearch){newSearch.value=oldValue;if(focused)newSearch.focus();}content.scrollTop=scroll;
    }
    if(tab==='playing'&&seek){seek.max=Math.max(1,state.duration||0);if(document.activeElement!==seek)seek.value=state.elapsed||0;time.textContent=stamp(state.elapsed)+' / '+stamp(state.duration);}
    if(tab==='lyrics')updateLyrics();
  }
  function mount(){
    if(root||!document.body)return;
    var style=node('style');style.textContent=CSS;document.head.appendChild(style);
    root=node('div','lm-root');mini=button('♫ LeviMusic',function(){setOpen(!open);},'lm-mini');
    panel=node('div','lm-panel');panel.setAttribute('aria-label','LeviMusic player');panel.setAttribute('aria-hidden','true');
    var header=node('header','lm-header');var brand=node('div');append(brand,[node('strong','','LeviMusic'),node('small','lm-muted','AURELIS ONLINE / 1.7.2 BETA2')]);append(header,[brand,button('Close',function(){setOpen(false);},'lm-icon')]);
    nav=node('nav','lm-nav');[['playing','Playing'],['search','Search'],['queue','Queue'],['library','Library'],['lyrics','Lyrics'],['settings','Settings']].forEach(function(n){var b=button(n[1],function(){select(n[0]);});b.setAttribute('data-tab',n[0]);nav.appendChild(b);});
    content=node('main','lm-content');status=node('footer','lm-status','Native bindings pending');append(panel,[header,nav,content,status]);append(root,[panel,mini]);document.body.appendChild(root);
    document.addEventListener('keydown',function(e){if(open&&e.key==='Escape'){setOpen(false);e.stopPropagation();}});
    if(preview){
      state.title='Aether Bloom';state.artist='Aurelis Studio';state.duration=248000;state.elapsed=46000;state.playing=true;state.compact=false;state.demoIndex=0;
      state.queue=[{id:'a',title:'Aether Bloom',artist:'Aurelis Studio',palette:['#5a4b7d','#343f63','#e2c8ff']},{id:'b',title:'Quiet Constellations',artist:'Aurelis Studio',palette:['#255e59','#274149','#a4e6ce']},{id:'c',title:'Afterglow',artist:'Aurelis Studio',palette:['#784d3d','#4a3149','#ffd0a8']}];state.tracks=state.queue;state.palette=state.queue[0].palette;
      state.lyrics=[{ms:0,line:'In the hush before the morning'},{ms:46000,line:'Every light begins to rise'},{ms:54000,line:'Let the little moments linger'}];if(inGameProbe){mini.textContent='LeviMusic UI test';}else setOpen(true);
    }else render(true);
  }
  var CSS = '.lm-root{--lm-a:#435372;--lm-b:#39425a;--lm-accent:#a7bbef;position:fixed;left:0;top:0;width:100%;height:100%;z-index:9999;pointer-events:none;color:#f7f7fb;font-family:Arial,sans-serif;font-size:14px;box-sizing:border-box}.lm-root *{box-sizing:border-box}.lm-root button,.lm-root input{font-family:inherit;color:inherit}.lm-root button{cursor:pointer;border:1px solid #ffffff24;border-radius:12px;background:#ffffff12;padding:9px 13px;transition:transform 180ms cubic-bezier(.2,.9,.3,1.2),background 200ms;color:#fff}.lm-root button:active{transform:scale(.93)}.lm-root button:focus{outline:2px solid var(--lm-accent)}.lm-root .lm-primary,.lm-root .lm-selected{background:var(--lm-accent);color:#121521;font-weight:bold}.lm-panel{position:absolute;left:8%;top:8%;width:84%;height:80%;background:linear-gradient(125deg,var(--lm-a),#171b28 55%,var(--lm-b));border:1px solid #ffffff40;border-radius:24px;box-shadow:0 10px 36px #0009;display:flex;flex-direction:column;overflow:hidden;opacity:0;visibility:hidden;transform:translateY(24px) scale(.94);transition:transform 420ms cubic-bezier(.2,.85,.25,1.12),opacity 240ms,visibility 240ms,left 380ms cubic-bezier(.2,.85,.25,1.12),top 380ms cubic-bezier(.2,.85,.25,1.12),width 380ms cubic-bezier(.2,.85,.25,1.12),height 380ms cubic-bezier(.2,.85,.25,1.12),border-radius 380ms,background 500ms;pointer-events:none}.lm-open .lm-panel{opacity:1;visibility:visible;transform:translateY(0) scale(1);pointer-events:auto}.lm-mini{pointer-events:auto;position:absolute;bottom:3%;left:4%;max-width:50%;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;background:#192234!important;border-radius:30px!important}.lm-header{display:flex;justify-content:space-between;align-items:center;padding:13px 20px;border-bottom:1px solid #ffffff18}.lm-header strong{font-size:23px;display:block}.lm-header small{font-size:9px;letter-spacing:1px}.lm-muted{color:#d3d7e5}.lm-nav{display:flex;padding:10px 16px;gap:7px;flex-wrap:wrap}.lm-nav button{flex:1}.lm-content{flex:1;min-height:0;overflow:auto;padding:12px 20px}.lm-enter{animation:lm-in 300ms cubic-bezier(.2,.85,.25,1)}@keyframes lm-in{from{opacity:.2;transform:translateX(12px) scale(.99)}to{opacity:1;transform:translateX(0) scale(1)}}.lm-playing{display:flex;align-items:center;gap:24px;min-height:100%}.lm-art{width:36%;max-width:220px;aspect-ratio:1;background:linear-gradient(140deg,var(--lm-a),var(--lm-b));border:1px solid #ffffff30;border-radius:20px;overflow:hidden;flex-shrink:0}.lm-art img{display:block;width:100%;height:100%;object-fit:cover}.lm-details{min-width:0;flex:1}.lm-kicker{font-size:10px;letter-spacing:2px;color:var(--lm-accent);font-weight:bold}.lm-details h1{font-size:25px;line-height:1.1;margin:6px 0;word-wrap:break-word}.lm-details p{margin:5px 0}.lm-transport{display:flex;gap:8px;margin:8px 0;flex-wrap:wrap}.lm-time{font-size:11px;color:#ddd}.lm-range{display:flex;align-items:center;gap:10px;margin:7px 0}.lm-range input{flex:1;min-width:40px;accent-color:var(--lm-accent)}.lm-status{padding:7px 20px;color:#d5dbeb;font-size:10px;border-top:1px solid #ffffff18}.lm-row{display:flex;gap:8px;align-items:center;background:#0003;border:1px solid #ffffff12;border-radius:13px;padding:7px;margin-bottom:6px}.lm-thumb{width:40px;height:40px;object-fit:cover;border-radius:8px}.lm-row-text{flex:1;min-width:0}.lm-row-text strong,.lm-row-text small{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.lm-row-text small{color:#c6c9d5;font-size:11px}.lm-root .lm-icon{font-size:11px;padding:7px 9px}.lm-search{display:flex;gap:8px;margin-bottom:10px}.lm-search input{flex:1;min-width:0;background:#0004;border:1px solid #ffffff44;border-radius:12px;padding:10px;color:white}.lm-empty{padding:20px;text-align:center;color:#c6c9d5}.lm-lyrics{text-align:center;padding:6px}.lm-line{font-size:18px;font-weight:bold;padding:10px;opacity:.55;transition:opacity 200ms,transform 300ms}.lm-line small{display:block;font-size:12px;font-weight:normal}.lm-current{opacity:1;color:var(--lm-accent);transform:scale(1.04)}.lm-word{font-style:normal;color:#9ba0b3}.lm-sung{color:var(--lm-accent)}.lm-settings{display:flex;flex-wrap:wrap;gap:10px}.lm-setting-group{flex:1;min-width:170px;background:#0003;border-radius:13px;padding:11px}.lm-root h2{font-size:15px;margin:4px 0 8px}.lm-setting{display:flex;justify-content:space-between;align-items:center;padding:7px 0;gap:6px}.lm-setting input{accent-color:var(--lm-accent)}.lm-compact .lm-panel{left:16%;top:11%;width:68%;height:74%;border-radius:17px}.lm-compact .lm-header{padding:7px 12px}.lm-compact .lm-header strong{font-size:17px}.lm-compact .lm-nav{padding:5px 9px;gap:4px}.lm-compact .lm-nav button{padding:5px 6px;font-size:11px}.lm-compact .lm-content{padding:7px 12px}.lm-compact .lm-playing{gap:12px}.lm-compact .lm-art{max-width:135px}.lm-compact .lm-details h1{font-size:19px}.lm-compact .lm-transport{gap:5px;margin:4px 0}.lm-compact .lm-transport button{padding:5px 8px;font-size:11px}.lm-compact .lm-row{padding:4px;margin-bottom:4px}.lm-compact .lm-thumb{width:28px;height:28px}.lm-compact .lm-line{font-size:15px;padding:6px}.lm-compact .lm-status{padding:4px 12px}.lm-no-motion *{animation:none!important;transition:none!important;transform:none!important}@media(max-width:640px){.lm-panel,.lm-compact .lm-panel{left:3%;width:94%;top:4%;height:85%}.lm-nav{gap:3px}.lm-nav button{font-size:10px;padding:5px}.lm-playing{gap:10px}.lm-details h1{font-size:18px}.lm-art{width:30%}.lm-content{padding:8px}}';
  window.LeviMusicOreUI={open:function(){if(root)setOpen(true);},close:function(){if(root)setOpen(false);},publish:function(v){if(v&&v.version===1){state=v;connected=true;render(false);}},destroy:function(){stopped=true;clearInterval(timer);if(root)root.remove();root=null;}};
  if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',mount);else mount();
}());
