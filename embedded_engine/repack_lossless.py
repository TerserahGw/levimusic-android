"""Repack the unsigned internal runtime, preserving every entry byte-for-byte.
The result is a DEX classloader archive, NOT the signed distributable Bridge APK.
"""
from pathlib import Path
import sys, zipfile, hashlib
source, destination=map(Path,sys.argv[1:3])
def manifest(path):
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        names=z.namelist()
        assert len(names)==len(set(names)), "Duplicate archive entry"
        return {n: hashlib.sha256(z.read(n)).hexdigest() for n in names}
original=manifest(source)
with zipfile.ZipFile(source) as old, zipfile.ZipFile(destination,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=9,allowZip64=False) as new:
    for item in old.infolist():
        # APK is unsigned; classloader uses ZIP entries rather than APK install alignment.
        assert not item.filename.startswith("lib/"), "Native libs require a different packaging path"
        info=zipfile.ZipInfo(item.filename,item.date_time)
        info.external_attr=item.external_attr
        info.compress_type=zipfile.ZIP_DEFLATED
        new.writestr(info,old.read(item.filename),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
assert original==manifest(destination),"Runtime content changed"
# If already smaller, keep original untouched.
if destination.stat().st_size>=source.stat().st_size:
    destination.write_bytes(source.read_bytes())
assert original==manifest(destination)
print(f"Lossless runtime: {source.stat().st_size:,} -> {destination.stat().st_size:,} bytes")
