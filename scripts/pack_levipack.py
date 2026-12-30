"""Deterministic, maximum compression LeviPack with exact entry verification."""
from pathlib import Path
import sys, zipfile, hashlib
root=Path(sys.argv[1]); output=Path(sys.argv[2])
names=["manifest.json","liblevimusic.so","THIRD_PARTY_LICENSES.md","LICENSE","browser.dex"]
if (root/"icon.jpg").is_file(): names.append("icon.jpg")
# Beta5 optional local Discord injection: both files or neither.
discord=[n for n in ("libdiscord_partner_sdk.so","discord.dex") if (root/n).is_file()]
assert len(discord) in (0,2), "Discord injection must contain both .so and discord.dex"
names.extend(discord)
with zipfile.ZipFile(output,"w",zipfile.ZIP_DEFLATED,compresslevel=9,allowZip64=False) as z:
    for name in names:
        info=zipfile.ZipInfo(name,(2020,1,1,0,0,0))
        info.external_attr=0o100644<<16
        z.writestr(info,(root/name).read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
with zipfile.ZipFile(output) as z:
    assert z.testzip() is None and z.namelist()==names
    for name in names: assert hashlib.sha256(z.read(name)).digest()==hashlib.sha256((root/name).read_bytes()).digest()
print(f"LeviPack: {output.stat().st_size:,} bytes")
