#!/usr/bin/env python3
"""Beta15 Fix & Stream guards: Aurelis API gone, avatar/sheet, stream diag."""
import pathlib, re, sys
root = pathlib.Path(__file__).resolve().parent.parent
def read(p): return (root / p).read_text(encoding="utf-8", errors="ignore")
fail = []
def check(cond, msg):
    if not cond: fail.append(msg)

check(read("VERSION").strip() != "1.9.8" or int(read("BETA_ITERATION").strip()) in (0,) or int(read("BETA_ITERATION").strip()) >= 15, "BETA_ITERATION < 15")
check("Beta15" in read("docs/1.9.8-BETA15.md"), "Beta15 doc missing")

# Aurelis API (hosted) removed; brand/package names may remain.
for p in ["src/LeviMusic.cpp", "webui/index.html"]:
    s = read(p)
    for bad in ["altare", "aurelis-symphony", "chruServer\""]:
        # purge/strip references to legacy keys are allowed in native only
        if p == "webui/index.html":
            check(bad not in s, f"{p} still references {bad}")
    check("altare" not in s and "aurelis-symphony" not in s, f"{p} hosted API host remains")
emb = "\n".join(read(str(p.relative_to(root))) for p in (root/"embedded_engine/src/main").rglob("*.java"))
check("altare" not in emb and "aurelis-symphony" not in emb, "embedded hosted API host remains")
check(not (root/"embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/HostedCatalogFallback.java").exists(),
      "HostedCatalogFallback still present")

web = read("webui/index.html")
check("span:first-child:not(.avatar)" in web, "avatar flex fix missing")
check("aurelisFallback" not in web, "webui aurelisFallback remains")
for k in ["streamResolveMs", "streamFirstSoundMs", "streamRetries", "streamPath", "streamStatus"]:
    check(k in web, f"webui diagnostics {k} missing")
    check(k in read("src/LeviMusic.cpp"), f"native diagnostics {k} missing")
check((root/"src/StreamPolicy.hpp").exists(), "StreamPolicy.hpp missing")
check((root/"embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/StreamReliability.java").exists(),
      "StreamReliability.java missing")
check(len(web.encode()) < 324000, "webui over 324000 budget")

if fail:
    print("beta15_fix_stream_smoke FAIL:"); [print(" -", f) for f in fail]; sys.exit(1)
print("beta15_fix_stream_smoke OK")
