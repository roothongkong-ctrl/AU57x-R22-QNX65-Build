#!/usr/bin/env python3
"""Prepare original non-modified executables and dependencies in a temporary guest."""
import hashlib,pathlib,sys,tarfile
archive,out,daemon=pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]),sys.argv[3]
pins={"wcpd":"c02192fa89ec193bae4d5b6c5075d6918abf3d7c5a15afc7f43bd5ce5011ac98","wcppaird":"9fba9efeac89dee3357c400a540cb77df7b3c05187691ab02590688cb48ed406"}
assert daemon in pins
out.mkdir(exist_ok=False)
allow={"libesoiap2.so","libcpp-ne.so.5","libnvstubs.so","libwcpshim.so"}
nv={"libairplay.so","libnvmedia.so","libnvparser.so","libnvstubs.so","libopus.so","libscreen.so.1"}
with tarfile.open(archive,"r:gz") as t:
    for m in t:
        if not m.isfile():continue
        parts=pathlib.PurePosixPath(m.name).parts
        if len(parts)<4 or parts[:3]!=("mnt","ota","wcp"):continue
        if not ((len(parts)==4 and parts[-1] in allow|{daemon}) or
                (len(parts)==5 and parts[3]=="nv" and parts[-1] in nv)):continue
        assert 0<m.size<12000000
        d=t.extractfile(m).read()
        assert d[:6]==b"\x7fELF\x01\x01" and d[18:20]==b"\x28\x00"
        f=out/parts[-1]
        if f.exists():assert f.read_bytes()==d
        else:f.write_bytes(d)
assert hashlib.sha256((out/daemon).read_bytes()).hexdigest()==pins[daemon]
assert (out/"libesoiap2.so").exists()
assert (out/"libairplay.so").exists()
assert (out/"libwcpshim.so").exists(), "Original donor MFi adapter absent; do not fabricate"
for f in sorted(out.iterdir()):
    print("ORIGINAL_FILE",f.name,hashlib.sha256(f.read_bytes()).hexdigest())
print("PINNED_ORIGINAL",daemon,sorted(f.name for f in out.iterdir()))
