#!/usr/bin/env python3
"""Read-only 1.26.70.3 ELF audit. Run locally; never uploads or installs game code."""
import argparse, mmap, re, struct, json
from pathlib import Path
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("elf", type=Path)
args = parser.parse_args()
header = Path(__file__).resolve().parents[1] / "src" / "NativeCandidate26703.hpp"
source = header.read_text()
expected = re.search(r'buildId="([0-9a-f]+)"', source).group(1)
bindings = [(int(a,16),bytes.fromhex(b)) for a,b in re.findall(r'\{(0x[0-9a-f]+),"([0-9A-F ]+)"\}',source)]
assert len(bindings)==7
def audit(m):
    n=len(m)
    if n<64 or m[:6]!=b"\x7fELF\x02\x01" or struct.unpack_from("<H",m,18)[0]!=183:
        raise ValueError("Expected a little-endian ARM64 ELF64")
    phoff,shoff=struct.unpack_from("<QQ",m,32)
    phsize,phnum,shsize,shnum=struct.unpack_from("<HHHH",m,54)
    if phsize<56 or phoff+phsize*phnum>n: raise ValueError("Incomplete program headers")
    ph=[struct.unpack_from("<IIQQQQQQ",m,phoff+i*phsize) for i in range(phnum)]
    required=max([phoff+phsize*phnum,shoff+shsize*shnum]+[h[2]+h[5] for h in ph])
    complete=n>=required
    executable=[h for h in ph if h[0]==1 and h[1]&1]
    def locate(rva,length):
        for h in executable:
            if h[3]<=rva and rva+length<=h[3]+h[5]:
                return h[2]+rva-h[3]
        return None
    found=[]
    for rva,sig in bindings:
        off=locate(rva,len(sig)); hits=[]
        for h in executable:
            start=h[2];end=min(n,start+h[5])
            while start<end:
                pos=m.find(sig,start,end)
                if pos<0:break
                hits.append(hex(h[3]+pos-h[2]));start=pos+1
        found.append({"rva":hex(rva),"matches":off is not None and off+len(sig)<=n and m[off:off+len(sig)]==sig,"hits_in_available_executable":hits})
    bid=None
    for h in ph:
        if h[0]!=4 or h[2]+h[5]>n:continue
        pos=h[2];end=pos+h[5]
        while pos+12<=end:
            namesz,descsz,typ=struct.unpack_from("<III",m,pos);pos+=12
            desc=pos+((namesz+3)&~3);nxt=desc+((descsz+3)&~3)
            if nxt>end:break
            if typ==3 and m[pos:pos+namesz]==b"GNU\0":bid=m[desc:desc+descsz].hex()
            pos=nxt
    material=None
    off=locate(bindings[-1][0],8)
    if off is not None and off+8<=n:
        a,b=struct.unpack_from("<II",m,off)
        if a&0x9f00001f==0x90000000 and b&0xff8003ff==0x91000000:
            imm=((a>>5)&0x7ffff)*4+((a>>29)&3)
            if imm&(1<<20):imm-=1<<21
            target=(bindings[-1][0]&~0xfff)+imm*4096+(((b>>10)&0xfff)<<(12 if b&0x400000 else 0))+32
            material={"rva":hex(target),"readable_load":any(h[0]==1 and h[1]&4 and h[3]<=target and target+8<=h[3]+h[6] for h in ph)}
    ok=complete and bid==expected and all(x["matches"] and x["hits_in_available_executable"]==[x["rva"]] for x in found) and material is not None and material["readable_load"]
    return {"bytes":n,"minimum_required_by_elf":required,"complete":complete,"build_id":bid,"expected_build_id":expected,"bindings":found,"material_candidate":material,"static_checks_pass":ok,"native_abi_verified":False}
with args.elf.open("rb") as f, mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as m:
    result=audit(m)
print(json.dumps(result,indent=2))
raise SystemExit(0 if result["static_checks_pass"] else 2)
