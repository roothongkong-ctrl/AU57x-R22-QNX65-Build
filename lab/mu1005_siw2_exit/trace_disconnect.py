#!/usr/bin/env python3
"""Inspect new exact target disconnect argument paths and deferred clearing.
No runtime claim; export only targeted instructions, not firmware binaries."""
import io,json,struct,sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_usb_exit"))
from native_map import get_original,sha
def inspect(data):
 e=ELFFile(io.BytesIO(data));t=e.get_section_by_name(".text");base=int(t["sh_addr"]);code=t.data()
 assert e.elfclass==32 and e.little_endian and e["e_machine"]=="EM_ARM"
 md=Cs(CS_ARCH_ARM,CS_MODE_ARM)
 def win(a,b):
  assert base<=a<b<=base+len(code)
  return [{"va":hex(i.address),"op":i.mnemonic,"args":i.op_str} for x in range(a,b,4) for i in md.disasm(code[x-base:x-base+4],x)]
 windows={"state_getter":win(0x164ee0,0x164f60),"disconnect_wrapper":win(0x1650a0,0x165130),
          "disconnect_caller":win(0x1656e0,0x165780),"activation_external_caller":win(0x183ca0,0x183d10)}
 # MOVW deferred offsets in controller code followed by local instructions.
 # Report only stores/loads of the relevant register to narrow native reset.
 hits=[]
 for a in range(0x164000,0x168000,4):
  ins=win(a,a+4)
  if ins and ins[0]["op"]=="movw" and any(ins[0]["args"].endswith("#"+hex(off)) for off in (0x114c,0x1150)):
   hits.append({"site":hex(a),"context":win(a-12,a+20)})
 return {"sha256":sha(data),"windows":windows,"deferred_offset_uses":hits,"runtime_verified":False,"installable":False}
if __name__=="__main__":
 r=inspect(get_original(Path(sys.argv[1]).resolve(strict=True),"smartphone_integrator"))
 Path(sys.argv[2]).write_text(json.dumps(r,indent=2)+"\n")
 for k,v in r["windows"].items():print("MU1005_DISCONNECT_WINDOW",k,json.dumps(v))
 print("MU1005_DEFERRED_OFFSET_USES",json.dumps(r["deferred_offset_uses"]))
 print("R105338_ORIGINAL_DISCONNECT_ARGUMENTS_ONLY")
