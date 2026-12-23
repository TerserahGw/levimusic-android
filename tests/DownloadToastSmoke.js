const fs = require('fs');
const assert = require('assert');
const html = fs.readFileSync(__dirname + '/../webui/index.html', 'utf8');

// One shared toast host for update + download notices.
assert(html.includes("var toastKind='',toastSig='',pendingUpdate=null,dlSeen='';"),
  'shared toast state must be declared');
assert(html.includes('function showToast(kind,title,sub,label,action,progress,sticky)'),
  'shared showToast must exist');
assert(html.includes("showToast('update','Update available'"),
  'update notice must use the shared toast');
assert(html.includes("pendingUpdate=data"),
  'update notice must queue behind an active download toast');

// Download lifecycle on the toast.
assert(html.includes("showToast('download',res?'Resuming download':'Downloading',s,'Manage',manageDownloads"),
  'active download must show a sticky toast, titled Resuming when native reports a resume');
assert(html.includes("'Download complete'"), 'completion toast must exist');
assert(html.includes("'Download failed',s,'Retry'"), 'failure toast must offer Retry');
assert(html.includes("command('downloadResume')"), 'Retry must resume the download queue');
assert(html.includes('downloadToast();'), 'render must drive the download toast');
assert(html.includes('.toast-progress i{'), 'progress bar styling must exist');

// Diagnostics export.
assert(html.includes('function copyDiagnostics()'), 'diagnostics copy must exist');
assert(html.includes("'Copy diagnostics',copyDiagnostics"),
  'diagnostics popup must expose the copy action');
console.log('Download toast and diagnostics smoke passed');

assert(html.includes("'Download paused'"), 'paused toast must exist');
assert(html.includes("'Download cancelled'"), 'cancelled toast must exist');
assert(html.includes('function downloadBadge(t)'), 'per-track download badge must exist');
assert(html.includes('offlineActiveId'), 'badge must read the active download id');
console.log('Beta2 download control UI smoke passed');
assert(html.includes('function sleepTimerMenu()'),'sleep timer UI must exist');
assert(html.includes('function backupMenu()'),'backup UI must exist');
assert(html.includes('ambientAutoTheme'),'auto-theme setting must exist');
assert(html.includes('ambientLivingBeat'),'living beat setting must exist');
console.log('Beta3 Living World UI smoke passed');
assert(html.includes("small.textContent!==sub"),'toast updates in place instead of rebuilding DOM per poll');
assert(html.includes('badgeQueueSet.has(t.id)'),'badge lookup uses cached Set');
assert(html.includes("indexOf('(paused)')>0"),'paused queue toast state exists');
console.log('Beta3 hardening UI smoke passed');

// Beta7: resume wording, diagnostics, render/scroll waste guards.
assert(html.includes('/resuming/i.test(s)'),'resume status must be detected');
assert(html.includes('state.offlineBusy||res&&s!==dlSeen'),'non-busy resume status must still toast once');
assert(html.includes("'Menu FPS: '")&&html.includes("'Menu open: '")&&html.includes("'Active particles: '"),'diagnostics must include FPS, open time, particles');
assert(html.includes('state.menuFps??diagFps')&&html.includes('state.menuOpenMs??diagOpenMs')&&html.includes('state.activeParticles??state.particleCount'),'diagnostics must prefer native fields with JS fallbacks');
assert(html.includes('diagFps=Math.round(qualityFrames*1000/(now-qualityWindow))'),'FPS must come from the existing rAF quality sampler');
assert(html.includes('diagOpenMs=Math.round(performance.now()-diagT0)'),'menu open time must be tracked to first render');
assert(html.includes('at+(at?32:16)'),'first track chunk must be smaller than later chunks');
assert(html.includes('watchItems(frag);host.appendChild(frag);'),'reveal observer must scan only the new chunk, not the whole list');
assert(html.includes("el.addEventListener('scroll',queue,{passive:true})"),'edge-mask scroll work must be rAF-coalesced and passive');
assert(html.includes('if(rebuilt)glassLensSchedule();'),'poll renders without a rebuild must not rescan glass optics');
assert(html.includes('.studio-env-card{content-visibility:auto;contain-intrinsic-size:auto 80px}'),'offscreen env cards must defer rendering');
console.log('Beta7 webui perf/diagnostics smoke passed');
