#!/usr/bin/env python3
"""Generate a LOCAL custom route override for the audited 26.66.1 GUI.
Does not alter APKs, auto-install a mod, or open the native route.
"""
import argparse
import json
import shutil
import zipfile
from pathlib import Path
from profile_26661 import GUI_SHA, BASE, sha

ROUTE = "/gameplay/levimusic"
PAGE = "/hbui/levimusic.html"
def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("gui_zip", type=Path)
    p.add_argument("output", type=Path, help="New override directory")
    a = p.parse_args()
    if sha(a.gui_zip) != GUI_SHA:
        p.error("Unsupported GUI hash; keep legacy UI")
    if a.output.exists():
        p.error("Output must be a new directory")
    with zipfile.ZipFile(a.gui_zip) as z:
        data = json.loads(z.read(BASE + "routes.json"))
    if any(r.get("fileName")==PAGE or any(x.get("route")==ROUTE for x in r.get("supportedRoutes",[])) for r in data["routes"]):
        p.error("Route collision")
    data["routes"].append({
        "fileName":PAGE, "scope":["in-game"], "defaultRoute":ROUTE,
        "supportedRoutes":[{"route":ROUTE,"transition":"RouteInstantTransition","modes":["overlay"]}]
    })
    out = a.output / BASE
    out.mkdir(parents=True)
    (out/"routes.json").write_text(json.dumps(data,ensure_ascii=False,separators=(",",":")),encoding="utf-8")
    (out/"levimusic.html").write_text(
        '<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
        '<script defer src="/hbui/levimusic-experimental.js"></script>'
        '<script defer src="/hbui/levimusic-route.js"></script>'
        '</head><body></body></html>',encoding="utf-8")
    (out/"levimusic-route.js").write_text(
        'document.addEventListener("DOMContentLoaded",function(){if(window.LeviMusicOreUI)window.LeviMusicOreUI.open();});',
        encoding="utf-8")
    shutil.copyfile(Path(__file__).with_name("levimusic.js"),out/"levimusic-experimental.js")
    print("Created local route override:",out)
    print("Experimental only: no native navigation or binding implementation; do not replace live APK assets.")
if __name__=="__main__":
    main()
