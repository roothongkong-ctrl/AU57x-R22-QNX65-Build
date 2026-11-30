#!/usr/bin/env python3
"""Stage original donor runtime dependencies; optional exact target firmware.
Private runner only. No fake MFi, no modified vendor binaries, no install.
"""
import collections,hashlib,pathlib,re,subprocess,sys,tarfile,tempfile
from original_daemon_elf import needed
archive,out=map(pathlib.Path,sys.argv[1:3])
daemon=sys.argv[3]
stockroot=pathlib.Path(sys.argv[4])
sdk=set(pathlib.Path(sys.argv[5]).read_text().split())
pins={"wcpd":"c02192fa89ec193bae4d5b6c5075d6918abf3d7c5a15afc7f43bd5ce5011ac98","wcppaird":"9fba9efeac89dee3357c400a540cb77df7b3c05187691ab02590688cb48ed406","libwcpshim.so":"2ce2093361a35271f024a5634a70dd92f87cb857f03a94d8aa41060cddd67b8a"}
assert daemon in ("wcpd","wcppaird")
def elf(d):return d[:6]==b"\x7fELF\x01\x01" and d[18:20]==b"\x28\x00"
def sha(d):return hashlib.sha256(d).hexdigest()
out.mkdir(exist_ok=False)
donor={}
with tarfile.open(archive,"r:gz") as t:
    for m in t:
        parts=pathlib.PurePosixPath(m.name).parts
        if not m.isfile() or not 0<m.size<12000000 or parts[:3]!=("mnt","ota","wcp"):continue
        if len(parts)==4:area="root"
        elif len(parts)==5 and parts[3]=="nv":area="nv"
        else:continue
        n=parts[-1]
        if not re.fullmatch(r"[A-Za-z0-9_.+-]+",n):continue
        if n not in pins and ".so" not in n:continue
        d=t.extractfile(m).read()
        if not elf(d):continue
        key=(area,n)
        if key in donor:assert donor[key]==d,key
        donor[key]=d
pins["libesoiap2.so"]="af56ef4d703f3437765ed03c2c32b283b0caa1a0f5a95127a99d074e5e31601f"
for n in (daemon,"libwcpshim.so","libesoiap2.so"):
    assert sha(donor["root",n])==pins[n],n
# Reuse original donor search order; nv precedes root only for pair daemon.
order=("nv","root") if daemon=="wcppaird" else ("root",)
stock=collections.defaultdict(list)
if stockroot.is_dir():
    root=stockroot.resolve()
    for f in stockroot.rglob("*"):
        if ".so" not in f.name or not f.is_file():continue
        q=f.resolve()
        if not q.is_relative_to(root) or not 0<q.stat().st_size<12000000:continue
        with q.open("rb") as fp:
            if elf(fp.read(20)):stock[f.name].append(q)
# Original target libc only in disposable guest, never replace vehicle files.
libc_sha="23c9fd7e190bb13ccb23314b5f67697f29ce52ff0e483f487c33c473e6aea418"
libc=[q for q in stock.get("libc.so.3",[]) if sha(q.read_bytes())==libc_sha]
assert libc,"R406 original libc not recovered"
out.with_name(out.name+"-oem-libc").write_bytes(libc[0].read_bytes())
print("R406_ORIGINAL_LIBC",libc_sha)
todo=[daemon,"libwcpshim.so","libcpp-ne.so.5","libesoiap2.so"]  # R404 actual dlopen error, original donor runtime
if daemon=="wcppaird":todo.append("libairplay.so")
seen=set();missing={};sdk_required=set()
while todo:
    n=todo.pop(0)
    if n in seen:continue
    seen.add(n)
    assert re.fullmatch(r"[A-Za-z0-9_.+-]+",n),n
    d=None;origin=None
    for area in order:
        if (area,n) in donor:d=donor[area,n];origin="donor/"+area;break
    if n=="libc.so.3":
        todo.extend(needed(libc[0].read_bytes()))
        continue
    if d is None and n in sdk:
        print("SDK_PROVIDER",n);sdk_required.add(n);continue
    if d is None:
        hits={sha(q.read_bytes()):q for q in stock.get(n,[])}
        if len(hits)>1:
            print("TARGET_VARIANTS",n,[(h,str(q.relative_to(stockroot.resolve()))) for h,q in sorted(hits.items())])
            # R404 already established the exact application-side provider.
            # Test this explicit candidate in the disposable guest only.
            pinned={"libnvddk_2d_v2.so":"712d5e160b5140a8413c640b2c67319898d4ea0501635721b2d09be0a3996f75"}
            if n in pinned and pinned[n] in hits:
                hits={pinned[n]:hits[pinned[n]]}
                print("PINNED_APP70_CANDIDATE",n,pinned[n])
        if len(hits)==1:d=next(iter(hits.values())).read_bytes();origin="target-original"
        else:missing[n]="ambiguous" if hits else "absent";continue
    f=out/n;f.write_bytes(d)
    print("ORIGINAL_FILE",n,origin,sha(d))
    deps=needed(d)
    print("REAL_DT_NEEDED",n,deps)
    todo.extend(deps)
print("ALL_DISCOVERED_UNRESOLVED",missing)
if missing:raise SystemExit("Original dependency closure incomplete; no fabricated libraries")
out.with_name(out.name+"-sdk.txt").write_text("\n".join(sorted(sdk_required))+"\n")
print("PINNED_ORIGINAL",daemon,sorted(f.name for f in out.iterdir()))
