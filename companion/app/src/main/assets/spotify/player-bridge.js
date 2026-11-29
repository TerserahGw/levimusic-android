/* Adapted from Myspoti (GPL-3.0), f25ddfe4e012f22a4d2f7fe07d6d775adb2b61f5. Only playback state and read-only catalog operations. Ads and DRM are untouched. */
(() => {
  // Injected again (a second page-finished event for the same page): say ready again only
  // when the host asks for it (window.__mspReannounce, set when it is not ready). A second
  // "ready" for one page load would run every ready collector twice (state refresh, web
  // token, audio quality, volume).
  if (window.Myspoti && window.Myspoti.version) {
    if (window.Myspoti.announce && window.__mspReannounce) {
      window.__mspReannounce = false;
      window.Myspoti.announce();
    }
    return;
  }

  const VERSION = 1;
  const READY_TIMEOUT_MS = 60000;

  const post = msg => {
    const json = JSON.stringify(msg);
    try {
      if (window.MyspotiHost && typeof window.MyspotiHost.postMessage === 'function') return window.MyspotiHost.postMessage(json);
      if (typeof window.__mspHostPost === 'function') return window.__mspHostPost(json);
    } catch (e) { /* host gone: nothing to report to */ }
  };

  // --- service lookup -------------------------------------------------------

  const findPlatform = () => {
    const host = document.getElementById('main') || document.body;
    const roots = [host, ...host.querySelectorAll('*')];
    for (const el of roots) {
      const key = Object.keys(el).find(k => k.startsWith('__reactContainer$'));
      if (!key) continue;
      const stack = [el[key]];
      while (stack.length) {
        const f = stack.pop();
        const v = f.memoizedProps && f.memoizedProps.value;
        if (v && typeof v === 'object' && typeof v.getRegistry === 'function') return v;
        if (f.sibling) stack.push(f.sibling);
        if (f.child) stack.push(f.child);
      }
    }
    return null;
  };

  let services = null;
  const resolveServices = () => {
    const platform = findPlatform();
    if (!platform) return null;
    const registry = platform.getRegistry();
    const byName = {};
    for (const key of registry._map.keys()) {
      if (key && key.description) byName[key.description] = key;
    }
    const get = name => {
      if (!byName[name]) throw new Error(`service ${name} not found`);
      return registry.resolve(byName[name]);
    };
    const player = get('PlayerAPI');
    if (!player || typeof player.getState !== 'function') return null;
    return {
      platform,
      player,
      graphql: platform.getGraphQLLoader(),
      byName,
      resolve: name => get(name),
    };
  };

  // --- state mapping --------------------------------------------------------

  const image = images => {
    if (!images || !images.length) return null;
    return [...images].sort((a, b) => (b.width || 0) - (a.width || 0))[0].url;
  };

  // Ads come in the same queue as tracks, with `type: "ad"` and a title instead of a name.
  // Some markets give them a track-like uri: the metadata still flags them.
  const isAd = item => item.type === 'ad' || /^spotify:ad:/.test(item.uri || '') ||
    item.provider === 'ad' || !!item.advertiser ||
    (item.metadata && (item.metadata.is_advertisement === 'true' || item.metadata.is_advertisement === true || !!item.metadata.ad_id));
  const kind = item => isAd(item) ? 'ad'
    : /^spotify:episode:/.test(item.uri) ? 'episode' : 'track';

  const track = item => item && {
    kind: kind(item),
    uri: item.uri,
    uid: item.uid || null,
    name: item.name || item.title || '',
    advertiser: item.advertiser || null,
    durationMs: item.duration ? item.duration.milliseconds : null,
    artists: (item.artists || []).map(a => ({ uri: a.uri, name: a.name })),
    album: item.album ? { uri: item.album.uri, name: item.album.name } : null,
    image: image(item.images || (item.album && item.album.images)),
    explicit: !!item.isExplicit,
    mediaType: item.mediaType || 'audio',
    provider: item.provider || null,
  };

  const lastReal = items => (items || []).filter(i => kind(i) !== 'ad');
  const mapState = s => s && {
    track: track(s.item),
    contextUri: s.context ? s.context.uri : null,
    contextName: s.context && s.context.metadata ? s.context.metadata.context_description || null : null,
    previous: track(lastReal(s.previousItems).slice(-1)[0]),
    next: track(lastReal(s.nextItems)[0]),
    isPaused: !!s.isPaused,
    isBuffering: !!s.isBuffering,
    positionMs: s.positionAsOfTimestamp,
    timestamp: s.timestamp,
    durationMs: s.duration,
    shuffle: !!s.shuffle,
    repeat: s.repeat, // 0 off, 1 context, 2 track
    speed: s.speed,
    restrictions: s.restrictions || {},
    playbackId: s.playbackId || null,
  };

  const mapQueue = q => q && {
    current: track(q.current),
    queued: (q.queued || []).map(track),
    nextUp: (q.nextUp || []).map(track),
  };


  const need = () => { if (!services) throw new Error('Spotify player not ready'); return services; };
  const commands = {
    'player.state': () => mapState(need().player.getState()),
    'player.queue': () => mapQueue(need().player.getQueue()),
    'player.play': a => {
      const context = Array.isArray(a.order) && a.order.length
        ? {uri:a.contextUri,url:'context://'+a.contextUri+'?order='+Date.now(),pages:[{items:a.order.map(uri=>({uri}))}]}
        : {uri:a.contextUri};
      return need().player.play(context, {}, a.trackUri ? {skipTo:{uri:a.trackUri}} : {});
    },
    'player.pause': () => need().player.pause(),
    'player.resume': () => need().player.resume(),
    'player.seek': a => need().player.seekTo(a.positionMs),
    'player.next': () => need().player.skipToNext(),
    'player.previous': () => need().player.skipToPrevious(),
    'player.setShuffle': a => need().player.setShuffle(!!a.on),
    'player.setRepeat': a => need().player.setRepeat(a.mode),
    'gql.query': a => {
      if (!['searchTracks','getTrack','fetchPlaylist','fetchPlaylistContents'].includes(a.name)) throw new Error('Unsupported catalog operation');
      return need().graphql({name:a.name,operation:'query',sha256Hash:a.hash,value:null},a.variables||{});
    }
  };
  const call = async (id, method, args) => {
    try {
      const fn = commands[method];
      if (!fn) throw new Error(`unknown method ${method}`);
      const value = await fn(args || {});
      const out = value === undefined ? null : value;
      post({ type: 'result', id, ok: true, value: out });
      return out;
    } catch (e) {
      post({ type: 'result', id, ok: false, error: String(e && e.message || e) });
      throw e;
    }
  };


  let lastState='';
  const pushState=()=>{
    if(!services)return;
    try{
      const state=mapState(services.player.getState()), json=JSON.stringify(state);
      if(json!==lastState){lastState=json;post({type:'state',state});}
    }catch(e){}
  };
  const announce=()=>{if(services){post({type:'ready',version:VERSION});lastState='';pushState();}};
  window.Myspoti={version:VERSION,call,announce};
  const start=Date.now();
  const boot=()=>{
    try{services=resolveServices();}catch(e){services=null;}
    if(services){
      try{services.player.getEvents().addListener('update',pushState);}catch(e){}
      announce();setInterval(pushState,1000);return;
    }
    if(Date.now()-start>READY_TIMEOUT_MS){post({type:'error',error:'Spotify player services not found'});return;}
    setTimeout(boot,250);
  };
  boot();
})();
