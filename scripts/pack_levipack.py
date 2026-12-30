"""Deterministic, maximum compression LeviPack with exact entry verification.

LeviLauncher Android's .levipack importer requires exactly one .so in
the archive, so the entry list is exactly the Beta4 shape; the Discord
component travels embedded inside liblevimusic.so, never as entries.
"""
from pathlib import Path
import sys, zipfile, hashlib
root=Path(sys.argv[1]); output=Path(sys.argv[2])
names=["manifest.json","liblevimusic.so","THIRD_PARTY_LICENSES.md","LICENSE","browser.dex"]
if (root/"icon.jpg").is_file(): names.append("icon.jpg")
extra=sorted(p.name for p in root.iterdir() if p.is_file() and p.name not in names)
assert not extra, f"unexpected package entries (importer rejects extra .so): {extra}"
assert sum(n.endswith(".so") for n in names)==1, "exactly one .so entry required"
with zipfile.ZipFile(output,"w",zipfile.ZIP_DEFLATED,compresslevel=9,allowZip64=False) as z:
    for name in names:
        info=zipfile.ZipInfo(name,(2020,1,1,0,0,0))
        info.external_attr=0o100644<<16
        z.writestr(info,(root/name).read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
with zipfile.ZipFile(output) as z:
    assert z.testzip() is None and z.namelist()==names
    for name in names: assert hashlib.sha256(z.read(name)).digest()==hashlib.sha256((root/name).read_bytes()).digest()
print(f"LeviPack: {output.stat().st_size:,} bytes")
