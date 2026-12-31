// 1.9.10 Beta12 copy-diagnostics smoke: the copied report must
// include a Discord status/fallback line and a Last key line
// (key/code/action/source). Extracts copyDiagnostics and runs it
// against stub state; no simulated keybind panel is involved.
// Optional argv[2] = alternate index.html path (guard-failure proof).
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(process.argv[2] || 'webui/index.html', 'utf8');
assert(Buffer.byteLength(html, 'utf8') < 612000, 'webui over 612000 budget');
const script = html.match(/<script>([\s\S]+)<\/script>/)[1];
const i = script.indexOf('function copyDiagnostics()');
assert(i >= 0, 'copyDiagnostics missing');
const fn = script.slice(i, script.indexOf('var badgeQueueKey', i));

function run(state) {
  let copied = null;
  const env = {
    state,
    diagFps: 60, diagOpenMs: 12, diagLibMs: 30,
    diagCoverHit: 3, diagCoverMiss: 1, diagIndexBuilds: 2,
    spDiag: () => '', liquidDiag: () => 'n/a',
    showStatus: () => {},
    navigator: { clipboard: { writeText: t => { copied = t; return Promise.resolve(); } } },
    document: { createElement: () => ({ style: {}, select() {}, remove() {} }),
                body: { appendChild() {} }, execCommand: () => true },
    node: () => ({ style: {}, select() {}, remove() {} }),
    console,
  };
  vm.createContext(env);
  vm.runInContext(fn + ';copyDiagnostics();', env);
  assert(copied, 'diagnostics not copied');
  return copied;
}

const full = run({
  buildVersion: '1.9.10012 Beta', engine: 'Embedded', deviceTier: 2,
  settings: { globalVisualQuality: 4 }, playing: true,
  discordStatus: 'active', discordDetail: 'Active (Listening) · fallback',
  discordStage: 'bind', discordTypeFallback: true,
  discordCoverRejected: false, discordRejected: false,
  keyLast: { code: 43, name: 'O', action: 'keyOpen', source: 'physical' },
});
assert(full.includes('Discord: active'), 'discord status line: ' + full);
assert(full.includes('Active (Listening)'), 'discord detail line');
assert(full.includes('stage bind'), 'discord stage');
assert(full.includes('type-fallback'), 'discord fallback flag');
assert(full.includes('Last key: O'), 'last key name: ' + full);
assert(full.includes('code 43'), 'last key code');
assert(full.includes('action keyOpen'), 'last key action');
assert(full.includes('source physical'), 'last key source');

const empty = run({ settings: {}, discordStatus: 'off' });
assert(empty.includes('Discord: off'), 'discord off line');
assert(empty.includes('Last key: none'), 'last key none line');

// No simulated keybind test panel anywhere in the WebUI.
assert(!/simulat/i.test(html.replace(/simulated glow/gi, '')) ||
       !html.includes('keybindSimulat'),
  'simulated keybind panel must not exist');
console.log('beta1910_beta12_diag_smoke OK');
