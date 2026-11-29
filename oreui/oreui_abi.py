#!/usr/bin/env python3
"""Read-only ARM64 disassembly report for the exact supplied 26.66.1 build."""
import hashlib
import pathlib
import re
import shutil
import subprocess
import sys

BUILD_ID = "e96ddd68541814923c35460f8b99f27a66c51232"
EXPECTED_SHA = "3c24bf3a20471be41449f1e5cd9354c657995468e412d1631d9828b3f3824892"
TARGETS = [
    ("SystemImpl::CreateView",0x6fc8180,652),
    ("SystemImpl::CreateViewImpl",0x6fc8040,284),
    ("ViewImpl::LoadURL",0x70de1fc,8),
    ("ViewImpl::LoadURLImpl",0x70de204,2560),
    ("ViewImpl::ExecuteScript",0x70ec888,1044),
    ("ViewImpl::BindCall",0x70f0db0,1224),
    ("ViewImpl::RegisterForEvent",0x70f03f8,1264),
    ("ViewImpl::TriggerEvent",0x70f418c,1036),
    ("ViewImpl::Advance",0x70e3dfc,3524),
    ("ViewImpl::Destroy",0x70e69c4,896),
    ("ViewBinder::TriggerEventFromJS",0x70c9398,1268),
]
def pick(*names):
    for name in names:
        path=shutil.which(name)
        if path:return path
    raise SystemExit("Missing "+"/".join(names)+". Install llvm and binutils.")
def run(args):
    return subprocess.check_output(args,text=True,errors="replace")
def main():
    if len(sys.argv)!=2:raise SystemExit("Usage: python oreui_abi.py libminecraftpe.so")
    path=pathlib.Path(sys.argv[1])
    h=hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda:f.read(1024*1024),b""):h.update(chunk)
    if h.hexdigest()!=EXPECTED_SHA:raise SystemExit("Wrong binary SHA256")
    readelf=pick("llvm-readelf","readelf")
    objdump=pick("llvm-objdump")
    demangle=pick("llvm-cxxfilt","c++filt")
    notes=run([readelf,"-n",str(path)])
    if not re.search(r"Build ID:\s*"+BUILD_ID+r"\b",notes,re.I):
        raise SystemExit("Wrong ELF Build ID")
    print("Verified",BUILD_ID,flush=True)
    print(run([readelf,"-Wl",str(path)]))
    for name,addr,length in TARGETS:
        print("\n=== "+name+" ===",flush=True)
        print(run([objdump,"-d","--start-address="+hex(addr),"--stop-address="+hex(addr+length),str(path)]))
    raw=run([readelf,"-Ws",str(path)])
    pat=re.compile(r"(?:IEventHandler|IViewListener|ViewImpl|ViewBinder|OreUI.{0,100}(?:SceneProvider|Router|SceneFactory|ViewListener)|Gameface).{0,120}(?:Invoke|Call|ReadyForBindings|Register|GetURL|GetUrl|GetView|Create|Load|Destroy|Advance|ExecuteScript|Navigate|Input|VTable|C[12]E|D[012]E)|_ZT[VIS].{0,90}(?:IEventHandler|IViewListener)",re.I)
    rows=[line for line in raw.splitlines() if pat.search(line)]
    print("\n=== Candidate lifecycle / binder symbols ===")
    if rows:
        print(subprocess.run([demangle],input="\n".join(rows),text=True,capture_output=True,check=True).stdout)
    print("\n=== Focused route and binding strings ===",flush=True)
    pat=re.compile(r"createInGameRouter|createInGameSceneFromUrl|OreUI.{0,80}(?:SceneProvider|RouterConfiguration|SceneFactory|ViewListener|createScene|navigate)|OnReadyForBindings|pass-input-to-gameplay|hbui/routes|gameplay(?:-react|-solid)?\.html",re.I)
    proc=subprocess.Popen([pick("llvm-strings","strings"),"-a","-t","x",str(path)],stdout=subprocess.PIPE,text=True,errors="replace")
    for line in proc.stdout:
        if len(line)<1200 and pat.search(line):print(line.rstrip())
    if proc.wait():raise SystemExit("strings failed")
    print("\nEND: Static analysis only, device test still required.")
if __name__=="__main__":main()
