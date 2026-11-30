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
def main(archive,root,out):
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
    (out/"CORE.json").write_text(json.dumps(result,indent=2)+"\n")
    print(json.dumps(result,indent=2))
    print("R521_EXACT_UPSTREAM_CORE_STAGED")
if __name__=="__main__":main(*(Path(p) for p in sys.argv[1:]))
