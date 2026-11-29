"""Create a reversible overlay on a COPY of an existing Ore UI HTML file.
Requires Patch-Ore-UI. Does not register a new gameplay route.
"""
from pathlib import Path
import argparse
import re
import shutil

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("html", type=Path, help="Exact HTML entry inside the copied gui directory")
    p.add_argument("--restore", action="store_true")
    args = p.parse_args()
    html = args.html.resolve()
    if not html.is_file() or html.suffix.lower() not in (".html", ".htm"):
        p.error("Select an existing HTML entry, not an APK or directory")
    backup = html.with_name(html.name + ".levimusic.bak")
    js = html.with_name("levimusic-experimental.js")
    marker = '<script src="./levimusic-experimental.js"></script>'
    if args.restore:
        if not backup.is_file():
            p.error("No LeviMusic backup")
        shutil.copy2(backup, html)
        backup.unlink()
        if js.is_file():
            js.unlink()
        print("Restored original HTML")
        return
    if backup.exists() or js.exists():
        p.error("Existing patch or collision; restore first")
    data = html.read_bytes()
    matches = list(re.finditer(br"</body\s*>", data, flags=re.I))
    if len(matches) != 1:
        p.error("No unique closing body; refusing to patch")
    at = matches[0].start()
    original = html.with_name(html.name + ".levimusic.tmp")
    shutil.copy2(html, backup)
    try:
        shutil.copy2(Path(__file__).with_name("levimusic.js"), js)
        original.write_bytes(data[:at] + marker.encode("ascii") + b"\n" + data[at:])
        original.replace(html)
    except BaseException:
        if original.exists():
            original.unlink()
        if js.exists():
            js.unlink()
        raise
    print("Patched copy:", html)
    print("Use --restore to undo. Native bindings are NOT installed.")

if __name__ == "__main__":
    main()
