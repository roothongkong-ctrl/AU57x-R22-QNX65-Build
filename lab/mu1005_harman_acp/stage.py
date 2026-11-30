"""Stage exact original ACP plugin and its unique dependencies; guest only."""
import hashlib,json,re,shutil,subprocess,sys
from pathlib import Path
root=Path(sys.argv[1]).resolve(strict=True)
out=Path(sys.argv[2]).resolve(strict=True)
report=Path(sys.argv[3])
aliases=Path(sys.argv[4])
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def elf(p):
    with p.open("rb") as f:b=f.read(20)
    return len(b)==20 and b[:6]==b"\x7fELF\x01\x01" and b[16:20]==b"\x03\x00\x28\x00"
def readelf(p,*a):return subprocess.check_output(["readelf",*a,str(p)],text=True,stderr=subprocess.DEVNULL,timeout=30)
index={}
for f in sorted(root.rglob("*")):
    if not f.is_file() or ".so" not in f.name:continue
    q=f.resolve(strict=True)
    if q.is_relative_to(root) and elf(q):index.setdefault(f.name,set()).add(q)
name="ipod-acp-i2c.so"
pending=[name];chosen={};seen={p.name for p in out.iterdir()}|{"libc.so.3","libm.so.2","libsocket.so.3"}
result={"scope":"exact stock guest-only ACP module dependency closure","staged":{},"ready":False}
try:
    while pending:
        n=pending.pop(0)
        if n in seen:continue
        if not re.fullmatch(r"[A-Za-z0-9_.+-]+",n):raise ValueError("invalid dependency name")
        opts={digest(p):p for p in sorted(index.get(n,set()))}
        if len(opts)!=1:
            result["unresolved_name"]=n;result["unique_candidates"]=len(opts)
            raise ValueError("missing or ambiguous module")
        h,p=next(iter(opts.items()))
        if n==name:
            rows=[l.split() for l in readelf(p,"-D","-sW").splitlines()]
            if not any(len(x)>=8 and x[-1].split("@")[0]=="ipod_module" and x[4] in ("GLOBAL","WEAK") and x[6]!="UND" for x in rows):
                raise ValueError("original ACP module descriptor absent")
        chosen[n]=p;seen.add(n)
        result["staged"][n]={"sha256":h,"size":p.stat().st_size}
        pending.extend(re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",readelf(p,"-dW")))
    if name not in chosen:raise ValueError("unexpected existing ACP module")
    for n,p in chosen.items():
        if (out/n).exists():raise ValueError("would overwrite original")
        shutil.copyfile(p,out/n)
    a={"/usr/lib/"+name}
    app=root/"app70/filesystems/MMX2/app/70/default/app.img"
    for p in index[name]:
        if digest(p)==result["staged"][name]["sha256"] and p.is_relative_to(app):
            rel=p.relative_to(app).as_posix()
            if re.fullmatch(r"[A-Za-z0-9_.+/-]+",rel):a.add("/mnt/app/"+rel)
    aliases.write_text("\n".join(sorted(a))+"\n")
    result["ready"]=True
finally:
    report.write_text(json.dumps(result,indent=2)+"\n")
    print("R471_ACP_STAGE",json.dumps(result,sort_keys=True))
