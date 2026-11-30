#!/usr/bin/env python3
"""Read-only inventory of additional variant-70 firmware components and actual C++ symbols."""
import hashlib,json,pathlib,re,subprocess,sys,tarfile
archive,original,donor,sdk,toolkit,out=map(pathlib.Path,sys.argv[1:])
sys.path.insert(0,str(toolkit.resolve()/"tools"))
from extract_firmware import list_members
from android_image import decompress_module
from imagefs import materialize_imagefs
names={"libnvrm.so","libnvrm_graphics.so","libnvos.so","libnvdc.so"}
members=list_members(pathlib.Path("/usr/bin/7z"),archive.resolve())
extra=original/"extra";extra.mkdir()
attempts=[]
for idx,m in enumerate(members):
    p=pathlib.PurePosixPath(m["path"]);parts=p.parts
    if p.name in names:
        # A loose library is useful only when it is in the target MMX variant.
        if "MMX2" not in parts or "70" not in parts:continue
        folder=extra/str(idx);folder.mkdir()
        with (folder/p.name).open("xb") as f:
            subprocess.run(["7z","x","-so","-spd",str(archive.resolve()),"--",m["path"]],stdout=f,check=True)
        attempts.append({"member":m["path"],"status":"loose target library"});continue
    if "MMX2" not in parts or "70" not in parts or not p.name.endswith(".img"):continue
    if not any(s in parts for s in ("mifs-stage1","eifs")):continue
    folder=extra/str(idx);folder.mkdir()
    img=folder/"module.img"
    with img.open("xb") as f:
        subprocess.run(["7z","x","-so","-spd",str(archive.resolve()),"--",m["path"]],stdout=f,check=True)
    try:
        decompress_module(img,folder/"kernel.bin",folder/"inner.imagefs")
        materialize_imagefs(folder/"inner.imagefs",folder/"tree",folder/"metadata.json")
        attempts.append({"member":m["path"],"status":"decoded"})
    except Exception as e:
        attempts.append({"member":m["path"],"status":"unparsed","reason":type(e).__name__+": "+str(e)[:300]})
def elf(p):
    try:
        with p.open("rb") as f:d=f.read(20)
        return d[:6]==b"\x7fELF\x01\x01" and d[18:20]==b"\x28\x00"
    except OSError:return False
def hashfile(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def symbols(p):
    r=subprocess.run(["readelf","-D","-sW",str(p)],capture_output=True,text=True)
    imp=set();exp=set()
    for l in r.stdout.splitlines():
        a=l.split()
        if len(a)<8 or not re.fullmatch(r"\d+:",a[0]):continue
        n=a[7];n=n.replace("@@","@")
        if a[6]=="UND" and a[4]=="GLOBAL":imp.add(n)
        if a[6]!="UND" and a[4] in ("GLOBAL","WEAK") and a[5] in ("DEFAULT","PROTECTED"):
            exp.add(n)
            if "@@" in a[7]:exp.add(n.split("@",1)[0])
    return imp,exp
droot=original/"donor-cpp-audit";droot.mkdir()
pinned={"libcpp-ne.so.5":"9d1795c2e81eaa4dfce3fcf98b2f67702f5fb39ea5f8521194895d8a64011fc5","libwcpshim.so":"2ce2093361a35271f024a5634a70dd92f87cb857f03a94d8aa41060cddd67b8a","wcpd":"c02192fa89ec193bae4d5b6c5075d6918abf3d7c5a15afc7f43bd5ce5011ac98"}
with tarfile.open(donor,"r:gz") as t:
    for m in t:
        p=pathlib.PurePosixPath(m.name)
        if m.isfile() and p.parts[:3]==("mnt","ota","wcp") and len(p.parts)==4 and p.name in pinned:
            d=t.extractfile(m).read()
            assert hashlib.sha256(d).hexdigest()==pinned[p.name]
            (droot/p.name).write_bytes(d)
assert all((droot/n).is_file() for n in pinned)
actual=[droot/n for n in pinned]
target=[p for p in original.rglob("libiplcommon.so") if elf(p) and hashfile(p)=="ffac2576723fa4e23c3b3a2b7618891724e7846afc6c4204d8d40e6c66e23cd0"]
assert target
loaded=actual+[target[0]]+[p for p in sdk.rglob("*") if p.name in ("libc.so.3","libm.so.2","libsocket.so.3") and elf(p)]
exports=set()
for p in loaded:exports.update(symbols(p)[1])
unresolved={}
for n in ("libcpp-ne.so.5","libwcpshim.so"):
    im,ex=symbols(droot/n)
    if not im:raise RuntimeError("dynamic symbol list unavailable for "+n)
    unresolved[n]=sorted(im-exports)
wanted=set().union(*map(set,unresolved.values()))
candidates={n:[] for n in wanted};gpu={n:[] for n in names}
seen=set()
for base,label in ((original,"target"),(sdk,"SDK")):
    for p in base.rglob("*"):
        if ".so" not in p.name or not p.is_file() or not elf(p):continue
        if p.name in names:gpu[p.name].append({"path":str(p.relative_to(base)),"source":label,"sha256":hashfile(p)})
        if not wanted:continue
        digest=hashfile(p)
        if (label,p.name,digest) in seen:continue
        seen.add((label,p.name,digest))
        _,exp=symbols(p)
        for n in wanted&exp:candidates[n].append({"file":p.name,"source":label,"sha256":digest})
report={"scope":"read-only static provider candidates, not ABI or live authentication proof","extra_partitions":attempts,"gpu":gpu,"unresolved_against_known_loaded_set":unresolved,"candidate_providers":candidates,"installable":False}
out.write_text(json.dumps(report,ensure_ascii=False,indent=2)+"\n")
print(json.dumps(report,ensure_ascii=False,indent=2))
