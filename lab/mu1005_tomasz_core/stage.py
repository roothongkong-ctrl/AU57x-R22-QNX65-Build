#!/usr/bin/env python3
"""Stage exact successful upstream wireless core, not the VW installer.
No executable is invoked, no OEM firmware is changed, no cluster files copied.
The caller supplies the public release ZIP; no third-party binary redistribution.
"""
import hashlib,json,subprocess,sys,zipfile
from pathlib import Path
RELEASE="38279833ed495a057f4a513d568c5cf94a9f8d335a38773ebb580d09dcee47c1"
PREFIX="Custom/carplay_mu1367_wireless_native/"
CORE={"libbtwcp.so","libv75-transport.so","wcp_receiver","wireless-receiver-exec"}
PINS={"wcp_receiver":"f195665b0e9fb8a592618e64b7201ddfc536a9b082c6dd35db214b99d5e01de1",
"libv75-transport.so":"46a46b9bf2b60cba84c6d9ebeaac39ed56db8abe3b761a5d3c71f75458abbf3b",
"wireless-receiver-exec":"8a7ef2c9e6e76a16d3bf7c00a8dda19631af90e37e6531b3638b3e4c004420dd"}
AIRPLAY="193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5"
def sha(b):return hashlib.sha256(b).hexdigest()

# R522: read-only import/export evidence for the MU1005 Bluetooth boundary.
# A matching name is a candidate, never an ABI or live handoff proof.
def elf_meta(p):
    d=subprocess.check_output(["readelf","-dW",str(p)],text=True,stderr=subprocess.STDOUT)
    t=subprocess.check_output(["readelf","--dyn-syms","-W",str(p)],text=True,stderr=subprocess.STDOUT)
    needed=[x.split("[",1)[1].split("]",1)[0] for x in d.splitlines() if "(NEEDED)" in x]
    soname=[x.split("[",1)[1].split("]",1)[0] for x in d.splitlines() if "(SONAME)" in x]
    imports={};exports=set()
    for line in t.splitlines():
        a=line.split()
        if len(a)<8 or not a[0].endswith(":") or not a[0][:-1].isdigit():continue
        bind,vis,ndx,name=a[4:8]
        if bind not in ("GLOBAL","WEAK","UNIQUE"):continue
        if ndx=="UND":
            imports[name]=imports.get(name,False) or bind!="WEAK"
        elif vis in ("DEFAULT","PROTECTED"):
            exports.add(name.replace("@@","@"))
            if "@@" in name:exports.add(name.split("@@",1)[0])
    return needed,soname,exports,imports

def audit_boundary(root,out,rows):
    # Include only named native ingress candidates and actual DT_NEEDED closure.
    # Cache contains regular pinned ARM ELFs, not runtime symlinks or configs.
    by_name={}
    for p in sorted(root.rglob("*")):
        if p.is_file():by_name.setdefault(p.name,[]).append(p)
    pending=set(CORE)|{"btstack","bluetooth","dio_manager",
        "libasimmxconnectivity_bluetooth_iapproxy.so","libiap2client.so.1","libairplay.so"}
    seen=set();providers={};errors={};missing=[]
    while pending:
        name=min(pending);pending.remove(name)
        if name in seen:continue
        seen.add(name)
        paths=([out/name] if name in CORE else [])+by_name.get(name,[])
        if not paths:missing.append(name)
        for p in paths:
            label=("upstream/"+p.name) if p.parent==out else ("oem/"+p.relative_to(root).as_posix())
            try:
                needed,soname,exports,imports=elf_meta(p)
            except (OSError,subprocess.CalledProcessError) as e:
                errors[label]=str(e);continue
            providers[label]=(needed,soname,exports,imports)
            pending.update(set(needed)-seen)
    boundaries={}
    for n in sorted(CORE):
        label="upstream/"+n
        if label not in providers:continue
        needed,_,_,imports=providers[label]
        strong={};weak={}
        for sym,required in sorted(imports.items()):
            exact=[]
            for candidate,(deps,sonames,exports,_) in providers.items():
                if candidate==label or sym not in exports:continue
                direct=bool(set(needed)&({candidate.rsplit("/",1)[-1]}|set(sonames)))
                exact.append({"provider":candidate,"direct_needed":direct})
            (strong if required else weak)[sym]=exact
        boundaries[n]={"needed":needed,"strong_imports":strong,
            "weak_imports":weak,"strong_without_candidate":[s for s,v in strong.items() if not v]}
    return {"status":"STATIC_CANDIDATES_ONLY","missing_named_files":sorted(missing),
        "readelf_errors":errors,"inspected":sorted(providers),
        "boundaries":boundaries,"native_ingress_candidates":ingress_candidates(providers),"runtime_abi_verified":False,"installable":False,
        "limitations":"Symbol names and DT_NEEDED only; no loader scope, relocation, private hook offsets, calling convention, authentication or live session verified."}


def ingress_candidates(providers):
    # Compare original process imports against donor Bluetooth exports.
    # Names are static evidence, never a verified preload or runtime hook.
    donor=providers.get("upstream/libbtwcp.so")
    if donor is None:return []
    result=[]
    for label,(needed,sonames,exports,imports) in sorted(providers.items()):
        if not label.startswith("oem/"):continue
        if label.rsplit("/",1)[-1] not in {"btstack","bluetooth","dio_manager",
                "libasimmxconnectivity_bluetooth_iapproxy.so","libiap2client.so.1"}:continue
        shared=sorted(set(imports)&donor[2])
        if shared:
            result.append({"native_provider":label,"overlapping_imports":shared,
                "required_imports":[x for x in shared if imports[x]],
                "existing_dependency_on_donor":bool(set(needed)&({"libbtwcp.so"}|set(donor[1]))),
                "native_hook_verified":False})
    return result

def summarize_boundary(audit):
    lines=["### R523 native Bluetooth evidence (static only)",
           "", "| Component | Required imports | No candidate | Multiple candidates |",
           "|---|---:|---:|---:|"]
    for name,entry in sorted(audit["boundaries"].items()):
        strong=entry["strong_imports"]
        lines.append(f"| {name} | {len(strong)} | {sum(not v for v in strong.values())} | {sum(len(v)>1 for v in strong.values())} |")
    lines += ["", f"Native ingress candidates: {len(audit['native_ingress_candidates'])}",
              f"Missing named files: {len(audit['missing_named_files'])}",
              f"Readelf errors: {len(audit['readelf_errors'])}",
              "Runtime ABI / authorization / live handover: NOT VERIFIED.",
              "NO INSTALL. Full candidate details in CORE.json."]
    return "\n".join(lines)+"\n"

def self_test():
    from unittest.mock import patch
    d=" 0x00000001 (NEEDED) Shared library: [libx.so]\n 0x0000000e (SONAME) Library soname: [libbtwcp.so]\n"
    t="""  1: 00000000 0 FUNC GLOBAL DEFAULT UND connect@V1 (2)
  2: 00000000 0 FUNC WEAK DEFAULT UND optional
  3: 00000010 4 FUNC GLOBAL DEFAULT 8 entry@@V1
  4: 00000020 4 FUNC GLOBAL HIDDEN 8 hidden
"""
    with patch.object(subprocess,"check_output",side_effect=[d,t]):
        needed,soname,exports,imports=elf_meta(Path("fixture"))
    assert needed==["libx.so"] and soname==["libbtwcp.so"]
    assert exports=={"entry","entry@V1"} and imports=={"connect@V1":True,"optional":False}
    providers={"upstream/libbtwcp.so":(needed,soname,exports,imports),
               "oem/bin/btstack":([],[],set(),{"entry":True,"hidden":True}),
               "oem/bin/unrelated":([],[],set(),{"entry":True})}
    hits=ingress_candidates(providers)
    assert len(hits)==1 and hits[0]["overlapping_imports"]==["entry"]
    assert hits[0]["native_hook_verified"] is False
    print("R523_STATIC_INTERFACE_SELF_TEST_PASS")

def main(archive,root,out):
    self_test()
    assert sha(archive.read_bytes())==RELEASE,"Wrong upstream archive"
    matches=[p for p in root.rglob("libairplay.so") if p.is_file() and sha(p.read_bytes())==AIRPLAY]
    assert matches,"Exact common OEM AirPlay library missing"
    payload={}
    with zipfile.ZipFile(archive) as z:
        assert len(z.namelist())==len(set(z.namelist())),"Duplicate archive names"
        m=json.loads(z.read(PREFIX+"manifest.json"))
        assert m["build_id"]=="MU1367-wireless-native-v161t2-f6dfb5e724b1"
        for row in m["rows"]:
            name=row["source"]
            if name not in CORE:continue
            assert name not in payload and row["kind"]=="copy"
            b=z.read(PREFIX+"payload/"+name)
            digest=sha(b)
            assert digest==row["sha256"] and (name not in PINS or digest==PINS[name]),name
            assert b[:6]==b"\x7fELF\x01\x01" and b[18:20]==b"\x28\x00",name
            payload[name]=(b,digest,row["target"])
    assert set(payload)==CORE,"Incomplete upstream core"
    out.mkdir(parents=True,exist_ok=False)
    rows={}
    for name,(b,digest,target) in sorted(payload.items()):
        f=out/name;f.write_bytes(b);f.chmod(0o400)
        elf=subprocess.check_output(["readelf","-h","-dW",str(f)],text=True)
        rows[name]={"sha256":digest,"upstream_target":target,"needed":[x.split("[",1)[1].split("]",1)[0] for x in elf.splitlines() if "(NEEDED)" in x]}
    # Only these bytes are staged. Do not import VW JARs, maps, geometry,
    # factory configuration, license/entitlement or transport probe overrides.
    result={"release":RELEASE,"build":m["build_id"],"oem_airplay_byte_identical":True,
       "files":rows,"cluster_files":[],"installable":False,
       "remaining":"MU1005-specific btstack hook, native ownership and wired handover; upstream display wrapper may need replacement"}
    result["r522_native_boundary"]=audit_boundary(root,out,rows)
    (out/"CORE.json").write_text(json.dumps(result,indent=2)+"\n")
    import os
    summary=summarize_boundary(result["r522_native_boundary"])
    print(summary)
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"],"a",encoding="utf-8") as f:f.write(summary)
    print("R521_EXACT_UPSTREAM_CORE_STAGED")
if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:self_test()
    else:main(*(Path(p) for p in sys.argv[1:]))
