#!/usr/bin/env python3
"""Recover only original target stage1 image; verify R406 provider hashes."""
import hashlib,pathlib,subprocess,sys
archive,root,toolkit=map(pathlib.Path,sys.argv[1:])
sys.path.insert(0,str(toolkit.resolve()/"tools"))
from extract_firmware import list_members
from android_image import decompress_module
from imagefs import materialize_imagefs
member=[m for m in list_members(pathlib.Path("/usr/bin/7z"),archive.resolve()) if pathlib.PurePosixPath(m["path"]).parts[-5:]==("MMX2","mifs-stage1","70","default","mifs-stage1.img")]
assert len(member)==1
dest=root/"stage1";dest.mkdir()
img=dest/"module.img"
with img.open("xb") as f:
    subprocess.run(["7z","x","-so","-spd",str(archive.resolve()),"--",member[0]["path"]],stdout=f,check=True)
assert img.stat().st_size==member[0]["size"]
decompress_module(img,dest/"kernel.bin",dest/"inner.imagefs")
materialize_imagefs(dest/"inner.imagefs",dest/"tree",dest/"metadata.json")
pins={"libnvrm_graphics.so":"3f533dc0877d12d7fe59e04922ec73be38116d74a01d1ef6bdf4c89e98ba6035","libnvos.so":"9b8193b871528d81c1ecebf8a4721d5d15c174994bb6d33a7e03d16ccb86c7b6","libnvrm.so":"1dfdfcfb165a160f755c0ef52dbc2ff87b6731033bdcd5a5198b2f13b7cc85b1","libnvdc.so":"74ac9753b41e5153fcb894df963970ac6123e09ce439283d8d34308762d0fb3d"}
for n,h in pins.items():
    f=dest/"tree"/"lib"/n
    assert hashlib.sha256(f.read_bytes()).hexdigest()==h,n
    print("R406_PROVIDER_MATCH",n,h)
