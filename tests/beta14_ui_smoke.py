#!/usr/bin/env python3
"""Beta14 UI optimization smoke: no quality/feature reduction vs Beta13.

Proves Ultra classes/keyframes/animation counts unchanged, Library index
results identical to the Beta13 per-keystroke algorithm, and cover-pool
cache logic (reuse only detached nodes) by executing the extracted code.
"""
import collections
import json
import pathlib
import re
import subprocess

root = pathlib.Path(__file__).resolve().parent.parent
web = (root / "webui/index.html").read_text(encoding="utf-8")
assert len(web.encode("utf-8")) < 610000, "webui over 610000 budget"

# --- Ultra / animation inventory: Beta13 set + Beta19 shadein (sheet shade fade)
# + Beta24 lyric clip selector (.lm-root.lm-ultra current line, count 53 -> 54)
# + Beta12 (1.9.10) dur-buf buffering comet keyframe (dur-pulse/dur-shimmer removed);
# Beta12 lyric ladder replaces Ultra neighbour-opacity rules + active slab (lm-ultra 54 -> 50) ---
assert sorted(re.findall(r"@keyframes\s+([\w-]+)", web)) == [
    "artin", "drift", "dur-buf", "env-beat", "envFloat", "expandPlaylist", "item-rise",
    "pagein", "shadein", "sheetin", "ultra-expand", "ultra-in", "ultra-lyric",
    "ultra-orb", "ultra-shade", "ultra-sheet", "ultra-sheet2", "ultra-shimmer",
], "keyframe set changed"
for token, count in [("lm-ultra", 50), ("lm-ultra-lowfps", 11),
                     ("ultra-sheet", 4), ("ultra-shade", 2), ("ultra-in", 7),
                     ("ultra-shimmer", 2), ("ultra-orb", 2),
                     ("ultra-expand", 2), ("ultra-lyric", 2),
                     ("ultra-sheet2", 2), ("ultraMotion", 7), ("ultraStagger", 2)]:
    assert web.count(token) == count, f"{token} count {web.count(token)} != Beta13 {count}"


def transition_props():
    props = collections.Counter()
    for m in re.finditer(r"transition:([^;}]+)", web):
        parts, depth, cur = [], 0, ""
        for ch in m.group(1):
            depth += ch == "("
            depth -= ch == ")"
            if ch == "," and depth == 0:
                parts.append(cur)
                cur = ""
            else:
                cur += ch
        parts.append(cur)
        for part in parts:
            words = part.strip().split()
            if words:
                props[words[0]] += 1
    return props


props = transition_props()
# Beta13 transform/opacity/border-radius were 34/28/6 including two fully
# overridden dead .mini declarations; live counts were 34/27/5. Beta11
# Liquid Glass adds one transform (press squash/hover spring) and one
# opacity (90ms touch-light ease) transition: 35/28/5.
# Beta19 animation polish adds transform/opacity-only transitions
# (strip highlight, sheet exit, slider fill): 38/31, no layout props.
# Beta24 dots-to-close icon morph adds cx/opacity + stroke-dashoffset
# transitions on the morph icon only: opacity 32, still no layout props.
# Beta27 icon rotation morph adds one transform transition on the
# morph icon svg only: transform 39, still no layout props.
# Beta29 removes the popup morph-close X and its svg/circle/path
# transitions: transform 38, opacity 31, cx/stroke-dashoffset gone.
# 1.9.10 Beta11 duration-bar bubble + list FLIP add two opacity-only
# transitions: opacity 33, transform unchanged, still no layout props.
# 1.9.10 Beta12 lyric marker (transform+opacity) and scrub thumb (opacity)
# add transform 39, opacity 35, still no layout props.
assert props["transform"] == 39 and props["opacity"] == 35, props
assert props["cx"] == 0 and props["stroke-dashoffset"] == 0, props
assert props["border-radius"] == 5, props
# Layout-thrashing transitions converted/removed; only the isolated
# contain:layout .mini width morph remains (scaleX would squash artwork).
assert props["width"] == 1 and props["right"] == 0, props
assert "transition:transform .3s" in web and "scaleX(" in web
assert ".toast-progress i{display:block;height:100%;width:100%;transform:scaleX(0)" in web

# --- Long lists defer offscreen paint; visible rows unchanged ---
for rule in [".library-entry,.playlist-bar{content-visibility:auto;contain-intrinsic-size:auto 58px}",
             ".tile{content-visibility:auto;contain-intrinsic-size:auto 142px}",
             ".lyric-line{content-visibility:auto;contain-intrinsic-size:auto 68px}",
             ".sheet .choice{content-visibility:auto;contain-intrinsic-size:auto 52px}",
             ".studio-env-card{content-visibility:auto;contain-intrinsic-size:auto 80px}",
             ".reveal-item{content-visibility:auto;contain-intrinsic-size:auto 58px}"]:
    assert rule in web, rule

# --- Diagnostics + caches wired ---
for token in ["diagLibMs", "diagCoverHit", "diagCoverMiss", "diagIndexBuilds",
              "'Library load: '", "'Cover cache: '", "'Library index builds: '",
              "'JS menu open: '", "var coverPool=new Map()", "var iconTpl={}",
              "var libIdx=all.map(", "libOrders[plSort]=src"]:
    assert token in web, token
assert "paletteCache.clear()" not in web, "palette cache must survive reopen"
assert "sortedLibrary" not in web, "dead code should stay trimmed"

# --- Execute extracted cover/icon + library-index code in Node ---
lines = web.splitlines()
pick = lambda prefix: next(l for l in lines if l.startswith(prefix))
_art_start = lines.index(pick("function art("))
art = "\n".join(lines[_art_start:_art_start + 7])
harness = r"""
class El{constructor(t){this.tag=t;this.children=[];this.attrs={};this.style={};this.isConnected=false;this.className='';}
 appendChild(c){this.children.push(c);c.isConnected=true;return c;}
 setAttribute(k,v){this.attrs[k]=v;} getAttribute(k){return k in this.attrs?this.attrs[k]:null;}
 removeAttribute(k){delete this.attrs[k];}
 cloneNode(){const e=new El(this.tag);e.className=this.className;e.innerHTML=this.innerHTML;return e;}}
const document={createElement:t=>new El(t)};
const ICONS={lyra:'<path d="M1"/>',music:'<path d="M2"/>'};
let diagCoverHit=0,diagCoverMiss=0,diagIndexBuilds=0;
const safe=v=>String(v==null?'':v);
function node(tag,cls,txt){const n=document.createElement(tag);if(cls)n.className=cls;if(txt!=null)n.textContent=safe(txt);return n;}
""" + art + "\n" + pick("var iconTpl=") + "\n" + pick("var coverPool=") + r"""
const assert=require('assert');
// icon template clone: distinct nodes, same markup; mutated ICONS not stale
const i1=icon('lyra'),i2=icon('lyra');assert.notEqual(i1,i2);assert.equal(i1.innerHTML,i2.innerHTML);
ICONS.lyra='<path d="M9"/>';assert(icon('lyra').innerHTML.includes('M9'));
// cover pool: connected node never stolen, detached node reused
const url='https://x.test/a.jpg';
const p1=picture(url,'thumb'),img1=p1.children[1];
const p2=picture(url,'thumb'),img2=p2.children[1];
assert.notEqual(img1,img2,'connected cover must not be stolen');
assert.equal(diagCoverMiss,2);assert.equal(diagCoverHit,0);
img1.isConnected=false; // previous render discarded
const p3=picture(url,'thumb');assert.equal(p3.children[1],img1,'detached cover reused');
assert.equal(diagCoverHit,1);
const p4=picture(url,'tile-art');assert.notEqual(p4.children[1],img1,'class is part of key');
picture('javascript:bad','thumb');picture('javascript:bad','thumb');
assert.equal([...coverPool.keys()].filter(k=>k.includes('javascript')).length,0,'invalid URL not pooled');
assert.equal(img1.getAttribute('src'),url);assert.equal(img1.loading,'lazy');

// library index vs Beta13 algorithm
let plQuery='',plSort=0,plOffline=false,captured=null;
const host={replaceChildren(){},appendChild(){captured=[];}};
const flipCapture=()=>null,flipPlay=()=>{};const empty=()=>({});const rows=(h,list)=>{captured=list.map(t=>t.id);};
const all=[];
for(let i=0;i<400;i++)all.push({id:(i%17?'t':'offline:')+i,title:'Song '+(i*37%101)+' '+(i%5?'Love':'Blue'),
 artist:'Artist '+(i*13%29),addedAt:i%3?i*10:0,playCount:i*7%50,
 durationMs:i%4?180000+i:0,offline:i%11===0,downloaded:i%13===0});
""" + pick("var libIdx=") + "\n" + pick("function fill(){var libFlip") + r"""
function beta13(){const q=plQuery.trim().toLowerCase();
 let list=all.filter(t=>(!q||(safe(t.title)+' '+safe(t.artist)).toLowerCase().indexOf(q)>=0)&&
  (!plOffline||t.offline||t.downloaded||safe(t.id).indexOf('offline:')===0));
 if(plSort===1)list=list.slice().sort((a,b)=>safe(a.title).localeCompare(safe(b.title)));
 else if(plSort===2)list=list.slice().sort((a,b)=>safe(a.artist).localeCompare(safe(b.artist)));
 else if(plSort===3)list=list.slice().sort((a,b)=>(Number(b.addedAt)||0)-(Number(a.addedAt)||0));
 if(plSort===3&&!list.some(t=>t.addedAt))list.reverse();
 else if(plSort===4)list=list.slice().sort((a,b)=>(Number(b.playCount||b.plays||b.playedCount)||0)-(Number(a.playCount||a.plays||a.playedCount)||0));
 // 1.9.10 Beta4: Duration sort (5) removed - native tracks carry no
 // duration, so it was a dead no-op; sorts are 0..4 now.
 return list.map(t=>t.id);}
let fills=0;
for(plSort=0;plSort<5;plSort++)for(const q of ['','love','song 4','artist 3','zzz'])
 for(const off of [false,true]){plQuery=q;plOffline=off;fill();fills++;
  assert.deepEqual(captured,beta13(),`sort=${plSort} q=${q} off=${off}`);}
assert.equal(diagIndexBuilds,1,'index built once per data, not per keystroke');
assert.equal(Object.keys(libOrders).length,5,'one cached order per sort mode');
const orderRef=libOrders[1];plSort=1;plQuery='love';fill();
assert.equal(libOrders[1],orderRef,'sort order reused across keystrokes');
// timing (informational): 60 keystrokes over the indexed list
plSort=1;const t0=Date.now();for(let i=0;i<60;i++){plQuery='song '+(i%10);fill();}
console.log(JSON.stringify({fills,hit:diagCoverHit,miss:diagCoverMiss,
 indexBuilds:diagIndexBuilds,fill60ms:Date.now()-t0}));
"""
out = subprocess.run(["node", "-e", harness], capture_output=True, text=True)
assert out.returncode == 0, out.stderr
print("beta14_ui_smoke OK", json.loads(out.stdout.strip()))
