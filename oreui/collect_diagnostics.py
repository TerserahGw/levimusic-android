#!/usr/bin/env python3
"""Read-only diagnostic for a user-owned Minecraft GUI ZIP and ARM64 ELF.
Writes text to stdout; does not extract assets or send files over the network.
Candidate matches are not evidence of a callable ABI.
"""
import argparse
import hashlib
import re
import subprocess
import shutil
import zipfile
from pathlib import Path

def digest(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("gui_zip", type=Path)
    ap.add_argument("elf", type=Path)
    a = ap.parse_args()
    for path in (a.gui_zip, a.elf):
        print(path.name, path.stat().st_size, digest(path), flush=True)
    with zipfile.ZipFile(a.gui_zip) as z:
        entries = [i for i in z.infolist() if not i.is_dir()]
        print("\n=== GUI files:", len(entries), "===")
        for i in entries:
            if i.filename.lower().endswith((".html", ".htm", ".js", ".json", ".css", ".map", ".mjs")):
                print(i.filename, i.file_size)
        pattern = re.compile(rb'(?i)(?:createInGameRouter|createInGameSceneFromUrl|PassInputToGameplay|OnReadyForBindings|engine\.(?:call|trigger|on|whenReady)|(?:ingame|in_game|gameplay)[_-]?(?:router|route|scene)|(?:route|router)[_-]?configuration)')
        print("\n=== Candidate GUI references (max 20 distinct matches per file) ===")
        for i in entries:
            if i.file_size > 40_000_000 or not i.filename.lower().endswith((".html", ".htm", ".js", ".mjs", ".json")):
                continue
            data = z.read(i)
            seen = set()
            for m in pattern.finditer(data):
                start, end = max(0, m.start()-65), min(len(data), m.end()+90)
                snippet = re.sub(rb'\s+', b' ', data[start:end]).decode("utf-8", "replace")
                if snippet in seen:
                    continue
                seen.add(snippet)
                print(i.filename, hex(m.start()), snippet)
                if len(seen) >= 20:
                    break
    readelf = shutil.which("llvm-readelf") or shutil.which("readelf")
    if not readelf:
        raise SystemExit("Install binutils or LLVM for native analysis")
    for flag in ("-h", "-n"):
        print("\n=== ELF", flag, "===", flush=True)
        subprocess.run([readelf, flag, str(a.elf)], check=True)
    pattern = re.compile(r'oreui|cohtml|gameface|hummingbird|hbui|createingamerouter|createingamescenefromurl|onreadyforbindings|sceneprovider|routerconfiguration|aassetmanager_open', re.I)
    for cmd in ([readelf, "-Ws", str(a.elf)], [shutil.which("strings") or "strings", "-a", "-t", "x", str(a.elf)]):
        print("\n=== Candidates", cmd[0], "===", flush=True)
        proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, text=True, errors="replace")
        count = 0
        for line in proc.stdout:
            if pattern.search(line):
                if count < 600:
                    print(line[:1000].rstrip())
                count += 1
        rc = proc.wait()
        print("Matches:", count, "Exit:", rc)
        if rc:
            raise SystemExit(rc)
    print("\nCandidate strings/symbols only; offsets and callable signatures require disassembly.")

if __name__ == "__main__":
    main()
