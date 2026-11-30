#!/usr/bin/env python3
"""Report candidate original kernel/loader identities, not proprietary binaries."""
import hashlib,json,pathlib,re,subprocess,sys
root=pathlib.Path(sys.argv[1]);rows=[]
for p in root.rglob("*"):
    if not p.is_file() or p.is_symlink() or not re.search(r"^(procnto(?:[-._].*)?|startup(?:[-._].*)?|libc\.so\.3|ldqnx\.so\.2)$",p.name):continue
    d=p.read_bytes()
    if not 0<len(d)<32*1024*1024:continue
    s=subprocess.run(["strings","-a",str(p)],capture_output=True,text=True,errors="replace").stdout.splitlines()
    labels=[x[:160] for x in s if re.search(r"QNX Neutrino|QNX Software Systems|procnto-smp|QNX 6\.[56]|qnx66|qnx65",x,re.I)][:12]
    elf=d[:6]==b"\x7fELF\x01\x01" and d[18:20]==b"\x28\x00"
    rows.append({"path":str(p.relative_to(root)),"bytes":len(d),"sha256":hashlib.sha256(d).hexdigest(),"arm_elf":elf,"version_strings":labels})
print(json.dumps({"scope":"read-only candidate inventory; no guest kernel replacement or compatibility claim","candidates":rows},indent=2))
