#!/usr/bin/env python3
"""R636 read-only ELF ABI inventory; no writes to vehicle."""
import argparse, hashlib, json, pathlib, struct, sys
FILES = {
 "iap2": "app/armle/usr/lib/libiap2client.so.1",
 "si": "app/eso/bin/apps/smartphone_integrator",
 "dio": "app/eso/bin/apps/dio_manager",
 "airplay": "app/eso/lib/libairplay.so",
}
def inspect(root):
 out={}
 for label,relative in FILES.items():
  path=root/relative
  if not path.is_file():
   out[label]={"status":"missing","path":relative}
   continue
  with path.open("rb") as f:
   header=f.read(64)
   f.seek(0)
   sha=hashlib.sha256()
   while True:
    block=f.read(1024*1024)
    if not block: break
    sha.update(block)
  elf=header[:4]==b"\x7fELF"
  machine=struct.unpack("<H" if header[5:6]==b"\x01" else ">H",header[18:20])[0] if elf and len(header)>=20 and header[5] in (1,2) else None
  out[label]={"status":"present","path":relative,"size":path.stat().st_size,"sha256":sha.hexdigest(),"elf":elf,"machine":machine,"elf_class":header[4] if elf else None,"endianness":header[5] if elf else None}
 return out
def main():
 p=argparse.ArgumentParser()
 p.add_argument("root",type=pathlib.Path,help="extracted OEM firmware root (read-only)")
 a=p.parse_args()
 result=inspect(a.root)
 abi_ok=all(v.get("elf") and v.get("machine")==40 and v.get("elf_class")==1 and v.get("endianness")==1 for v in result.values())
 print(json.dumps({"components":result,"armv7_elf32_le_compatible":abi_ok,"receiver_authentication_verified":False,"wireless_install_ready":False},indent=2))
 if not abi_ok:
  print("R636_STOP_MISSING_OR_UNSUPPORTED_ELF",file=sys.stderr)
  return 20
 print("R636_STOP_NO_VERIFIED_MU1005_RECEIVER_AUTH_BRIDGE",file=sys.stderr)
 return 21
if __name__=="__main__": sys.exit(main())
