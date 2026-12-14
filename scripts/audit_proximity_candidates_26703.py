#!/usr/bin/env python3
"""Offline exact-ELF candidate audit; never calls game functions."""
import hashlib, mmap, re, struct, sys
from pathlib import Path

# Wildcard signatures from QYCottage/BedrockTools at 4e44324d215987e1bef5cbe249151c844b678d1d.
# MIT license reproduced in third-party/BedrockTools-MIT.txt.
PATTERNS = {
    "LevelGetRuntimeActorList": "? ? ? F9 ? ? ? ? ? ? ? F9 ? ? ? B4 ? ? ? 39 ? ? ? 36 ? ? ? F9 C0 03 5F D6 ? ? ? ? ? ? ? 52 ? ? ? F9 ? ? ? 72 ? ? ? B9 ? ? ? F9",
    "ActorIsPlayer": "? ? ? F9 ? ? ? 52 ? ? ? 72 ? ? ? A9 08 01 0B CB ? ? ? D3 ? ? ? 51 0C 01 0A 8A ? ? ? B9 6B 0D 0C 8B ? ? ? F9 ? ? ? F9 ? ? ? B1 ? ? ? 54 8B 15 0B 8B ? ? ? B9 BF 01 0A 6B ? ? ? 54 ? ? ? F9 7F 01 09 EB ? ? ? 54 ? ? ? F9 ? ? ? B4 ? ? ? A9 ? ? ? D3 6B 01 09 CB 5F 0D 8B EB ? ? ? 54 ? ? ? F8 ? ? ? B4 ? ? ? 92 ? ? ? 12 ? ? ? 92 ? ? ? B8 28 01 08 4A ? ? ? 12 1F 01 09 6B E0 27 9F 1A C0 03 5F D6 E0 03 1F 2A C0 03 5F D6 ? ? ? D1 ? ? ? FD ? ? ? A9 ? ? ? A9 ? ? ? A9 ? ? ? 91 56 D0 3B D5",
    "ActorGetNameTag": "? ? ? D1 ? ? ? A9 ? ? ? F9 ? ? ? A9 ? ? ? 91 55 D0 3B D5 F3 03 08 AA F4 03 00 AA ? ? ? F9 ? ? ? F8 E8 03 00 91 ? ? ? ? E0 03 00 91 ? ? ? ?",
    "BlockSourceGetDimensionId": "? ? ? F9 ? ? ? F9 ? ? ? F9 20 00 1F D6 ? ? ? F9 C0 03 5F D6 ? ? ? A9 ? ? ? F9 ? ? ? A9 FD 03 00 91",
    "PlayerListPacketRead": "FF 43 04 D1 FD 7B 0D A9 FC 5F 0E A9 F6 57 0F A9 F4 4F 10 A9 FD 43 03 91 56 D0 3B D5 00 E4 00 6F F5 03 08 AA ? ? ? F9 F3 03 01 AA F4 03 00 AA F7 43 00 91 A8 83 1F F8 08 EC A7 52 E0 03 01 AD E0 03 02 AD E0 03 03 AD E0 07 80 3D E8 5B 00 B9 ? ? ? 91 01 01 80 52 ? ? ? ? ? ? ? ? ? ? ? 91 FF F3 00 79 FF FF 06 A9 FF 33 00 F9 E8 0B 00 F9 00 04 80 52 ? ? ? ? ? ? ? ? ? ? ? 91 E9 03 00 AA ? ? ? F9 28 00 80 52 28 8D 01 38 ? ? ? ? ? ? ? 91 1F FC 00 A9 E9 83 01 A9 E8 0B 00 F9 E0 43 00 91 ? ? ? ? E0 43 00 91 ? ? ? ? ? ? ? ? E0 07 00 A9 E0 03 00 91 ? ? ? ? ? ? ? B9 09 0E 8B 52 49 98 BA 72 1F 01 09 6B ? ? ? 54 ? ? ? F9 ? ? ? B4 ? ? ? 39 0B 29 42 A9 ? ? ? 91 2C FD 41 D3 3F 01 00 72 03 01 8A 9A 84 01 8B 9A ? ? ? ? ? ? ? ? ? ? ? 91 04 02 80 52 02 0E 84 52 A0 23 01 D1 E1 43 00 91 02 88 A4 72 E5 03 1F 2A E6 03 1F 2A ? ? ? ? A8 03 5F 38 29 00 80 52 A9 13 1F 38 ? ? ? 37 E8 07 80 52 ? ? ? ? ? ? ? 91 A0 23 01 D1 E3 03 00 91 E2 01 80 52"
}

def audit(path):
    h=Path(__file__).resolve().parents[1]/"src"/"LyraProximityNative26703.hpp"
    source=h.read_text()
    expected=re.search(r'sha256="([0-9a-f]+)"',source).group(1)
    candidates={n:(int(r,16),bytes.fromhex(b)) for n,r,b in re.findall(r'\{"(\w+)",(0x[0-9a-f]+),"([0-9A-F ]+)"\}',source)}
    with open(path,"rb") as f:
        assert hashlib.file_digest(f,"sha256").hexdigest()==expected,"unexpected or incomplete ELF"
        with mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as m:
            assert m[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<H",m,18)[0]==183
            off=struct.unpack_from("<Q",m,32)[0]; ent,num=struct.unpack_from("<HH",m,54)
            loads=[struct.unpack_from("<IIQQQQQQ",m,off+i*ent) for i in range(num)]
            for name,pat in PATTERNS.items():
                tokens=pat.split(); fixed=[(i,int(x,16)) for i,x in enumerate(tokens) if x!="?"]
                runs=list(re.finditer(r"(?:[0-9A-F]{2} ){1,}[0-9A-F]{2}",pat))
                run=max(runs,key=lambda x:len(x.group()))
                start=len(pat[:run.start()].split()); needle=bytes.fromhex(run.group())
                hits=[]
                for kind,flags,base,va,_,size,_,_ in loads:
                    if kind!=1 or not flags&1: continue
                    assert base+size<=len(m)
                    pos=base+start
                    while True:
                        found=m.find(needle,pos,base+size)
                        if found<0: break
                        pos=found+1; b=found-start
                        if b<base or b+len(tokens)>base+size or (b-base+va)%4: continue
                        if all(m[b+i]==v for i,v in fixed):
                            hits.append((b-base+va,b))
                rva,prefix=candidates[name]
                assert len(hits)==1 and hits[0][0]==rva,(name,hits)
                assert m[hits[0][1]:hits[0][1]+len(prefix)]==prefix,name
                print(f"{name}: unique exact candidate {rva:#x}; ABI not validated")
if __name__=="__main__":
    if len(sys.argv)!=2: raise SystemExit("usage: audit_proximity_candidates_26703.py libminecraftpe.so")
    audit(sys.argv[1])
