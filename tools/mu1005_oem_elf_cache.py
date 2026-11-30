#!/usr/bin/env python3
"""Cache only original ARM ELF research files; no configs or raw firmware images."""
import concurrent.futures,hashlib,json,os,shutil,sys
from pathlib import Path
PINS={
"btstack":"51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566",
"bluetooth":"7d5ae31396f016f811e18a7255bf1311e0bfa471b2a3252a6f2eb4bd3ad04272",
"dio_manager":"e40b5bf9df3f96221ac01bc0484e06493e6c58e60cca32d2547939ff1d56f63c",
"libairplay.so":"193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5",
"libasimmxconnectivity_bluetooth_iapproxy.so":"44883ed28e44a8f06b5308266510981e17b3ee59d737f73208cd76e11ffc1c80",
"libiap2client.so.1":"065cdb1300a30e1068e04c30213b61e233197a95109181a37fbfef843fe369b5"}
BASE="6946216d1f87f073aefc873a4252b9b952d261e3b9fd2fedf403d26ea2f2db94"
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def arm(p):
    with p.open("rb") as f:b=f.read(20)
    return len(b)==20 and b[:6]==b"\x7fELF\x01\x01" and b[18:20]==b"\x28\x00"
def files(root):
    return sorted(p for p in root.rglob("*") if p.is_file() and not p.is_symlink())
def verify(cache):
    tree=cache/"tree"
    manifest=json.loads((cache/"manifest.json").read_text())
    if manifest["archive_sha256"]!=BASE:raise ValueError("wrong source")
    expected=manifest["files"]
    if not isinstance(expected,dict) or not expected:raise ValueError("empty cache")
    if any(p.is_symlink() for p in tree.rglob("*")):raise ValueError("symlink in cache")
    actual=files(tree)
    if set(expected)!={p.relative_to(tree).as_posix() for p in actual}:raise ValueError("file set mismatch")
    def check(p):
        rel=p.relative_to(tree).as_posix()
        if not arm(p) or sha(p)!=expected[rel]:raise ValueError("cache checksum mismatch: "+rel)
    with concurrent.futures.ThreadPoolExecutor(max_workers=20) as ex:list(ex.map(check,actual))
    for name,pin in PINS.items():
        if not any(Path(rel).name==name and d==pin for rel,d in expected.items()):raise ValueError("missing pinned "+name)
    print("MU1005_OEM_ELF_CACHE_VERIFIED",len(actual),sum(p.stat().st_size for p in actual),flush=True)
def build(source,cache):
    source=source.resolve(strict=True)
    cache.mkdir(parents=True,exist_ok=False);tree=cache/"tree";tree.mkdir()
    def copy(p):
        if not arm(p):return None
        rel=p.relative_to(source);dest=tree/rel
        dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(p,dest)
        return rel.as_posix(),sha(dest)
    with concurrent.futures.ThreadPoolExecutor(max_workers=20) as ex:
        rows=dict(x for x in ex.map(copy,files(source)) if x)
    (cache/"manifest.json").write_text(json.dumps({"archive_sha256":BASE,"files":rows},sort_keys=True)+"\n")
    verify(cache)
if __name__=="__main__":
    if sys.argv[1]=="build":build(Path(sys.argv[2]),Path(sys.argv[3]))
    elif sys.argv[1]=="verify":verify(Path(sys.argv[2]))
    else:raise SystemExit("build or verify")
