"""Bundle runtime DEX and dependency resources, retaining service registrations."""
from pathlib import Path
import sys,zipfile
source,dex,output=map(Path,sys.argv[1:4])
entries={}
services={}
for jar in sorted(source.glob("*.jar")):
    with zipfile.ZipFile(jar) as z:
        for name in z.namelist():
            if name.endswith(("/",".class")) or name.startswith("META-INF/versions/") or name.upper().endswith((".RSA",".SF",".DSA")) or name.upper()=="META-INF/MANIFEST.MF":
                continue
            if name.startswith("META-INF/services/"):
                services.setdefault(name,set()).update(z.read(name).decode("utf-8").splitlines())
            elif name not in entries:
                entries[name]=z.read(name)
            elif entries[name]!=z.read(name) and name.upper().startswith(("META-INF/LICENSE","META-INF/NOTICE","META-INF/COPYING")):
                entries["META-INF/levimusic-notices/"+jar.stem+"/"+name.split("/")[-1]]=z.read(name)
for name,lines in services.items():
    entries[name]=("\n".join(sorted(lines))+"\n").encode()
with zipfile.ZipFile(output,"w",compression=zipfile.ZIP_DEFLATED) as z:
    for f in sorted(dex.glob("classes*.dex")):
        assert f.read_bytes().startswith(b"dex\n")
        z.write(f,f.name)
    for name,data in sorted(entries.items()):
        if not name.startswith("classes") and not name.endswith(".dex"): z.writestr(name,data)
with zipfile.ZipFile(output) as z:
    assert z.testzip() is None and "classes.dex" in z.namelist()
assert 100_000 < output.stat().st_size < 25_000_000
print("Embedded engine:", output.stat().st_size, "bytes")
