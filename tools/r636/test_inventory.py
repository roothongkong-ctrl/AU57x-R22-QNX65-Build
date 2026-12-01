#!/usr/bin/env python3
import pathlib,subprocess,sys,tempfile,json
script=pathlib.Path(__file__).with_name("elf_inventory.py")
with tempfile.TemporaryDirectory() as d:
 root=pathlib.Path(d)
 run=lambda: subprocess.run([sys.executable,str(script),str(root)],capture_output=True,text=True)
 assert run().returncode==20
 paths=["app/armle/usr/lib/libiap2client.so.1","app/eso/bin/apps/smartphone_integrator","app/eso/bin/apps/dio_manager","app/eso/lib/libairplay.so"]
 for name in paths:
  p=root/name;p.parent.mkdir(parents=True,exist_ok=True)
  p.write_bytes(b"\x7fELF"+bytes([1,1,1])+bytes(11)+bytes([40,0])+bytes(44))
 assert run().returncode==21
 (root/paths[0]).write_bytes(b"not-elf")
 assert run().returncode==20
 print("R636_PASS 3 negative/ABI gates")
