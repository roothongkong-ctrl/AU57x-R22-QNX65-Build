#!/usr/bin/env python3
"""Use R355 exact import lists, no firmware re-extraction or simulated daemon."""
import hashlib,json,pathlib,re,subprocess,sys
previous,root,out=map(pathlib.Path,sys.argv[1:])
report=json.loads(previous.read_text())
assert report["donor_commit"]=="223b42f90bf7c15fbbbef23259da36caa9bd4994"
libs={}
exports={}
for name in ("libc.so.3","libsocket.so.3"):
    candidates=[root/x/name for x in ("lib","usr/lib") if (root/x/name).is_file()]
    assert candidates,"SDK provider absent: "+name
    assert len({hashlib.sha256(x.read_bytes()).hexdigest() for x in candidates})==1,"ambiguous SDK provider"
    f=candidates[0]
    h=f.read_bytes()[:20]
    assert h[:6]==b"\x7fELF\x01\x01" and h[18:20]==b"\x28\x00"
    libs[name]={"sha256":hashlib.sha256(f.read_bytes()).hexdigest(),"path":str(f.relative_to(root))}
    for line in subprocess.check_output(["readelf","--dyn-syms","-W",str(f)],text=True).splitlines():
        a=line.split()
        if len(a)<8 or not re.fullmatch(r"\d+:",a[0]) or a[6]=="UND" or a[4] not in ("GLOBAL","WEAK") or a[5] not in ("DEFAULT","PROTECTED"):continue
        n=a[7];keys={n.replace("@@","@")}
        if "@@" in n:keys.add(n.split("@@",1)[0])
        for k in keys:exports.setdefault(k,set()).add(name)
rows={}
for name,r in report["unmodified_daemon_dependency_closure"].items():
    assert set(r["unresolved_libraries"])==set(libs)
    needed=r["unresolved_required_imports"]
    matched={n:sorted(exports[n]) for n in needed if n in exports}
    missing=sorted(set(needed)-set(matched))
    rows[name]={"required_count":len(needed),"matched_count":len(matched),"matches":matched,"unmatched":missing,
                "status":"SDK_SYMBOLS_MATCH" if not missing else "SDK_SYMBOLS_INCOMPLETE",
                "binary_sha256":r["components"][name]["sha256"],"modify_original":False}
result={"scope":"SDK exports only, not vehicle loader or MFi authorization","source_run":46282430080,
        "sdk_providers":libs,"daemon_results":rows,"installable":False}
out.write_text(json.dumps(result,indent=2)+"\n")
for name,row in rows.items():print(name,row["status"],row["matched_count"],"/",row["required_count"],"unmatched:",row["unmatched"])
