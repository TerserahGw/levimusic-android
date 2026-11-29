#!/usr/bin/env python3
"""Exact-build Ore UI diagnostic and local asset probe for 1.26.66.1.
No game files modified. No copyrighted assets are committed or uploaded.
"""
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import zipfile
from pathlib import Path

GUI_SHA = "b0269fe680758274ee6b564c63c524055acd95c7470ca360672a46063bd0c18f"
BUILD_ID = "e96ddd68541814923c35460f8b99f27a66c51232"
ELF_SHA = "3c24bf3a20471be41449f1e5cd9354c657995468e412d1631d9828b3f3824892"
BASE = "gui/dist/hbui/"
ENTRIES = ("gameplay.html", "gameplay-react.html", "gameplay-solid.html")
ROUTES = ("routes.json", "routes-react.json", "routes-solid.json")

def sha(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()

def scan(binpath):
    readelf = shutil.which("llvm-readelf") or shutil.which("readelf")
    demangle = shutil.which("llvm-cxxfilt") or shutil.which("c++filt")
    strings = shutil.which("strings") or shutil.which("llvm-strings")
    if not all((readelf, demangle, strings)):
        raise SystemExit("Install binutils / LLVM")
    note = subprocess.check_output([readelf, "-n", str(binpath)], text=True)
    if not re.search(r"Build ID:\s*" + BUILD_ID + r"\b", note, re.I):
        raise SystemExit("Build ID mismatch: legacy UI only")
    print("Verified Build ID:", BUILD_ID)
    raw = subprocess.check_output([readelf, "--wide", "--syms", str(binpath)], text=True)
    candidates = []
    for line in raw.splitlines():
        if re.search(r"OreUI|SceneFactory|SceneProvider|RouterConfiguration|Hummingbird|(?:ViewImpl|View|SystemImpl|System|Binder|EventHandlerStore)\d+(?:ExecuteScript|BindCall|RegisterForEvent|TriggerEvent|Advance|Load|Destroy|CreateView|GetURL|GetUrl|GetView|OnReadyForBindings|RegisterEventHandler|UnregisterEventHandler)|AAsset(?:Manager_open|_read|_close|_getBuffer|_getLength)", line):
            candidates.append(line)
    print("\n=== Focused ELF symbols (not callable proof) ===")
    if candidates:
        data = subprocess.run([demangle], input="\n".join(candidates), text=True, capture_output=True, check=True)
        print(data.stdout)
    print("Focused symbol count:", len(candidates))
    print("\n=== Focused embedded strings (file offsets only) ===")
    rx = re.compile(r"OreUI|createInGameRouter|createInGameSceneFromUrl|OnReadyForBindings|RouterConfiguration|SceneProvider|gameplay(?:-react|-solid)?\.html|routes(?:-react|-solid)?\.json|pass-input-to-gameplay", re.I)
    proc = subprocess.Popen([strings, "-a", "-t", "x", str(binpath)], stdout=subprocess.PIPE, text=True, errors="replace")
    n = 0
    for line in proc.stdout:
        if rx.search(line) and len(line) < 1000:
            if n < 350:
                print(line.rstrip())
            n += 1
    if proc.wait():
        raise SystemExit("strings failed")
    print("Focused string count:", n)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("gui_zip", type=Path)
    p.add_argument("elf", type=Path)
    p.add_argument("--probe-dir", type=Path, help="Optional new folder for a local manual Patch-Ore-UI override; no automatic install")
    p.add_argument("--frontend", type=Path, help="Path to LeviMusic's own levimusic.js (required with --probe-dir)")
    p.add_argument("--visual-test", action="store_true", help="Explicitly enable simulated controls for in-game rendering test")
    a = p.parse_args()
    if sha(a.gui_zip) != GUI_SHA or sha(a.elf) != ELF_SHA:
        raise SystemExit("Input SHA mismatch: do not use this profile on other versions")
    print("Exact supplied GUI and ELF SHA256 verified")
    with zipfile.ZipFile(a.gui_zip) as z:
        for name in ENTRIES + ROUTES:
            data = z.read(BASE + name).decode("utf-8")
            print("\n===", name, "===")
            if name.endswith(".json"):
                print(json.dumps(json.loads(data), ensure_ascii=False, indent=2))
            else:
                print(data)
        if a.probe_dir:
            if not a.frontend or not a.frontend.is_file():
                p.error("--frontend must point to levimusic.js")
            if a.probe_dir.exists():
                p.error("Probe output must be a NEW directory")
            # Validate all originals before creating the output.
            patches = {}
            marker = b'<script src="./levimusic-experimental.js"></script>\n'
            for name in ENTRIES:
                html = z.read(BASE + name)
                matches = list(re.finditer(br"</body\s*>", html, re.I))
                if len(matches) != 1:
                    raise SystemExit("No unique closing body in " + name)
                at = matches[0].start()
                patches[name] = html[:at] + marker + html[at:]
            out = a.probe_dir / BASE
            out.mkdir(parents=True)
            for name, data in patches.items():
                (out / name).write_bytes(data)
            if a.visual_test:
                (out / "levimusic-experimental.js").write_bytes(b"window.__LM_OREUI_DIAGNOSTIC=true;\n" + a.frontend.read_bytes())
            else:
                shutil.copyfile(a.frontend, out / "levimusic-experimental.js")
            print("\nLocal probe overlay created:", out)
            print("Manual use only. No route registration, no native bindings; legacy mod stays enabled.")
    scan(a.elf)

if __name__ == "__main__":
    main()
