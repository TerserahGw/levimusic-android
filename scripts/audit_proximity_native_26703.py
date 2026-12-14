#!/usr/bin/env python3
"""Read-only multiplayer anchor audit for the exact 1.26.70.3 ELF.
No game code is uploaded; these references are NOT callable function addresses.
"""
import argparse, hashlib, mmap, struct
from pathlib import Path

EXPECTED="0ce861be6f1cee8b7d401c858bdbe5c76b0a35c72f1186d2e794e6c4b5cbae3d"
ANCHORS=(
    ("player_list_remove",0x1f6c486,0x980dffc,b"[ClientSubId:{}] Received PlayerListPacketTypeRemove"),
    ("player_list_add",0x20e5785,0x980e59c,b"[ClientSubId:{}]PlayerListPacket - Adding entity to player list:"),
    ("actor_disconnect",0x203ad4d,0x97fc19c,b"RemoveActorPacket: queued actor entity to be disconnected:"),
    ("actor_delete",0x20c24dc,0x97fc108,b"RemoveActorPacket: Queing actor for deletion:"),
    ("remote_tick_system",0x21dd3bf,0xb797b34,b"FlagRemotePlayersForTickingSystem"),
)

def verify(m):
    assert m[:7]==b"\x7fELF\x02\x01\x01"
    assert struct.unpack_from("<HH",m,16)==(3,183)
    phoff=struct.unpack_from("<Q",m,32)[0]
    ents,num=struct.unpack_from("<HH",m,54)
    assert ents>=56 and phoff+ents*num<=len(m)
    segs=[struct.unpack_from("<IIQQQQQQ",m,phoff+i*ents) for i in range(num)]
    def offset(rva,size,execute=False):
        for kind,flags,off,va,_,filesz,_,_ in segs:
            if kind==1 and (not execute or flags&1) and va<=rva and rva+size<=va+filesz:
                return off+rva-va
        raise ValueError("unmapped reference")
    for name,target,ref,expected in ANCHORS:
        off=offset(target,len(expected))
        assert m[off:off+len(expected)]==expected,name
        a,b=struct.unpack_from("<II",m,offset(ref,8,True))
        assert a&0x9f000000==0x90000000 and b&0xffc00000==0x91000000,name
        assert (a&31)==((b>>5)&31),name
        imm=((a>>5)&0x7ffff)*4+((a>>29)&3)
        if imm&(1<<20): imm-=1<<21
        resolved=(ref&~4095)+imm*4096+((b>>10)&4095)
        assert resolved==target,name
        print(f"{name}: reference {ref:#x} -> string {target:#x}")
    print("Exact diagnostic anchors verified; no player identity or packet ABI certified.")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf",type=Path)
    args=parser.parse_args()
    with args.elf.open("rb") as f:
        if hashlib.file_digest(f,"sha256").hexdigest()!=EXPECTED:
            raise SystemExit("Unsupported ELF SHA-256")
        with mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as m: verify(m)
if __name__=="__main__":main()
