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
assert(html.includes("showToast('download','Downloading',s,'Manage',manageDownloads"),
  'active download must show a sticky toast');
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
