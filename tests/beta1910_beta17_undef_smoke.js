// Beta17 "Baris Nyata" guard: strict-mode ReferenceErrors in row()/addName().
//
// Root cause: since the Beta11 fid comma assignments, row() assigned
// `w.dataset.fid=...,m=node('span','track-meta')` and addName() assigned
// `bar.dataset.fid=...,meta=node(...),kind=libraryKind(name)` without
// declaring m/meta/kind. The WebUI runs under 'use strict', so the first
// track row / library entry threw "m is not defined" (Ana's exact error)
// and search/library rows never rendered.
//
// This guard extracts row() and addName() from webui/index.html, evals
// them in strict mode with DOM stubs, and renders a search row, a browse
// row and a library entry. It FAILS on the Beta16 html:
//   git show HEAD:webui/index.html > /tmp/beta16.html
//   node tests/beta1910_beta17_undef_smoke.js /tmp/beta16.html
// Optional argv[2] = html path (metadata asserts run only for the
// default webui/index.html). No dependencies.
'use strict';
const fs = require('fs');
const path = require('path');

const root = path.resolve(__dirname, '..');
const custom = process.argv[2] || null;
const htmlPath = custom
  ? path.resolve(process.cwd(), custom)
  : path.join(root, 'webui', 'index.html');
const html = fs.readFileSync(htmlPath, 'utf8');

let failures = 0;
function check(cond, msg) {
  if (!cond) { failures++; console.log('FAIL: ' + msg); }
  else console.log('ok: ' + msg);
}

// Extract a top-level `function name(...) { ... }` by brace matching,
// skipping strings, template literals, comments and regex literals.
function extractFunction(src, name) {
  const start = src.indexOf('function ' + name + '(');
  if (start < 0) throw new Error('function ' + name + ' not found');
  let i = src.indexOf('{', start);
  let depth = 0;
  let prev = ''; // last significant char, for regex-vs-divide heuristic
  for (; i < src.length; i++) {
    const c = src[i], n = src[i + 1] || '';
    if (c === "'" || c === '"' || c === '`') {
      i++;
      while (i < src.length && src[i] !== c) { if (src[i] === '\\') i++; i++; }
      prev = c; continue;
    }
    if (c === '/' && n === '/') { while (i < src.length && src[i] !== '\n') i++; continue; }
    if (c === '/' && n === '*') { i += 2; while (i < src.length && !(src[i] === '*' && src[i + 1] === '/')) i++; i++; continue; }
    if (c === '/' && '(=,:[!&|?{};+-*%<>^~'.includes(prev)) {
      // regex literal: skip to closing /, honouring escapes and [classes]
      i++; let inClass = false;
      while (i < src.length) {
        const r = src[i];
        if (r === '\\') { i += 2; continue; }
        if (r === '[') inClass = true;
        else if (r === ']') inClass = false;
        else if (r === '/' && !inClass) break;
        i++;
      }
      prev = '/'; continue;
    }
    if (c === '{') depth++;
    else if (c === '}') { depth--; if (depth === 0) return src.slice(start, i + 1); }
    if (!/\s/.test(c)) prev = c;
  }
  throw new Error('unbalanced braces extracting ' + name);
}

const rowSrc = extractFunction(html, 'row');
const addNameSrc = extractFunction(html, 'addName');

// --- Static asserts: the undeclared comma assignments are gone, the
// declarations are present. Scoped to the extracted bodies with the
// exact fid context, because `,m=node(...)` / `,meta=node(...)` also
// occur elsewhere as legitimate `var` declaration continuations. ---
check(!rowSrc.includes("w.dataset.fid=mode+':'+t.id,m=node('span','track-meta')"),
  "row(): no undeclared ,m=node('span','track-meta') after fid assignment");
check(rowSrc.includes("w.dataset.fid=mode+':'+t.id;var m=node('span','track-meta')"),
  "row(): var m=node('span','track-meta') declared");
check(!addNameSrc.includes("bar.dataset.fid='lib:'+name,meta=node("),
  'addName(): no undeclared ,meta=node( after fid assignment');
check(/bar\.dataset\.fid='lib:'\+name;var meta=node\('span','track-meta'\),kind=libraryKind\(name\)/.test(addNameSrc),
  'addName(): var meta=node(...),kind=libraryKind(name) declared');

// --- Runtime: strict-eval row()/addName() with DOM stubs. m/meta/kind
// are deliberately NOT declared in the harness, so any undeclared
// assignment throws ReferenceError exactly as on device. ---
const harness = `
'use strict';
function El(tag, cls, text) {
  this.tag = tag; this.className = cls || ''; this.textContent = text || '';
  this.dataset = {}; this.children = []; this.attrs = {};
}
Object.defineProperty(El.prototype, 'firstChild', {
  get: function () { return this.children[0] || null; }
});
El.prototype.appendChild = function (c) { this.children.push(c); return c; };
El.prototype.insertBefore = function (c, ref) {
  const i = ref ? this.children.indexOf(ref) : -1;
  if (i < 0) this.children.push(c); else this.children.splice(i, 0, c);
  return c;
};
El.prototype.setAttribute = function (k, v) { this.attrs[k] = v; };
El.prototype.addEventListener = function () {};
function node(tag, cls, text) { return new El(tag, cls, text); }
function button(label, fn, cls) { const b = new El('button', cls, label); b.onclick = fn; return b; }
function iconButton(name, label, fn, cls) { return button(label, fn, cls); }
function icon(name) { return new El('span', 'icon-' + name); }
function picture(art, cls) { return new El('img', cls); }
function append(parent, kids) { kids.forEach(function (k) { if (k) parent.appendChild(k); }); return parent; }
function downloadBadge(t) { return new El('span', 'dl-badge'); }
function choice() { return {}; }
function coverNode() { return null; }
function libraryKind(name) { return name === 'Favorites' ? 1 : 4; }
function libraryName(name) { return name; }
function noop() {}
var popup = noop, dismiss = noop, command = noop, namedCommand = noop,
    openCollection = noop, trackAction = noop, navTo = noop,
    submitDiscovery = noop, syncMenu = noop, editPopup = noop,
    coverMenu = noop, render = noop, openName = noop,
    collectionSaveChoice = function () { return {}; };
var state = { savedCollections: {}, importedSources: {}, activePlaylist: '' };
var main = new El('main');
var localFolder = '', plMeta = {}, bulkMode = '', bulkIds = new Set(),
    dragTrack = '', query = '', discoveryCategory = 0;
${rowSrc}
${addNameSrc}
function texts(el, out) {
  out = out || [];
  if (el.textContent) out.push(el.textContent);
  el.children.forEach(function (c) { texts(c, out); });
  return out;
}
return { row: row, addName: addName, main: main, texts: texts };
`;

let api = null;
try {
  api = new Function(harness)();
  check(true, 'strict-eval of row()/addName() with DOM stubs');
} catch (e) {
  check(false, 'strict-eval threw: ' + e.message);
}

if (api) {
  try {
    const r = api.row({ id: 'abc', title: 'Love Story', artist: 'Taylor Swift' }, 'search');
    check(r.dataset.fid === 'search:abc',
      "search row fid is search:abc (got " + r.dataset.fid + ')');
    check(api.texts(r).includes('Love Story') && api.texts(r).includes('Taylor Swift'),
      'search row renders title + artist');
  } catch (e) {
    check(false, 'search row threw: ' + e.message);
  }
  try {
    const b = api.row(
      { id: 'browse:MPRE123', title: 'Fearless', artist: 'Taylor Swift', kind: 'album' },
      'search');
    check(b.dataset.fid === 'search:browse:MPRE123',
      'browse row fid is search:browse:MPRE123 (got ' + b.dataset.fid + ')');
    check(api.texts(b).includes('Fearless'), 'browse row renders title');
  } catch (e) {
    check(false, 'browse row threw: ' + e.message);
  }
  try {
    api.addName('Favorites');
    const bar = api.main.children[api.main.children.length - 1];
    check(!!bar && bar.dataset.fid === 'lib:Favorites',
      'addName renders lib:Favorites (got ' + (bar && bar.dataset.fid) + ')');
    check(!!bar && api.texts(bar).includes('Favorites'),
      'addName renders Favorites label');
  } catch (e) {
    check(false, 'addName threw: ' + e.message);
  }
}

// --- Metadata Beta17 (default path only; skipped for the Beta16
// FAIL-proof run against a temp html). ---
if (!custom) {
  const read = (p) => fs.readFileSync(path.join(root, p), 'utf8');
  check(read('BETA_ITERATION').trim() === '17', 'BETA_ITERATION is 17');
  const manifest = JSON.parse(read('manifest.json'));
  const levimod = JSON.parse(read('levimod.json'));
  check(manifest.version === '1.9.10017', 'manifest version 1.9.10017');
  check(levimod.version === '1.9.10017', 'levimod version 1.9.10017');
  check('Aurelis-Lyra-1.9.10017-Beta-arm64-v8a.levipack' in levimod.release_assets.labels,
    'levimod label filename Beta17');
  check(Object.values(levimod.release_assets.labels).some((v) => v.includes('Beta17')),
    'levimod label Beta17');
  check(levimod.changelog.startsWith('1.9.10017 Beta (Beta17) Baris Nyata'),
    'levimod changelog prepended Beta17 Baris Nyata');
  check(read('src/DiscordPresence.hpp').includes('kMarkerVersion = "1.9.10017"'),
    'Discord marker 1.9.10017');
  check(read('metadata/levimc.toml').includes('1.9.10017 Beta'),
    'levimc.toml display comment Beta17');
  check(read('metadata/levimc.toml').includes('version = "1.9.10"'),
    'levimc.toml stays target stable 1.9.10');
  check(fs.statSync(htmlPath).size <= 612000,
    'webui size <= 612000 (' + fs.statSync(htmlPath).size + ')');
}

if (failures) {
  console.log('beta1910_beta17_undef_smoke FAIL (' + failures + ' failure(s), html=' + htmlPath + ')');
  process.exit(1);
}
console.log('beta1910_beta17_undef_smoke OK (html=' + htmlPath + ')');
