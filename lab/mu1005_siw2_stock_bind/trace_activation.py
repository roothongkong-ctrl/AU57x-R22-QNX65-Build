#!/usr/bin/env python3
"""Extract only new target SI evidence at deferred connect and publish paths.
Disassemble one ARM word at a time so literal data does not stop the window."""
import io,json,sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM,CS_GRP_CALL
from capstone.arm import ARM_OP_IMM
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_usb_exit"))
from native_map import get_original,sha
def inspect(data):
 e=ELFFile(io.BytesIO(data));s=e.get_section_by_name(".text");base=int(s["sh_addr"]);code=s.data()
 if e.elfclass!=32 or not e.little_endian or e["e_machine"]!="EM_ARM" or e["e_type"]!="ET_EXEC":raise ValueError("wrong target")
 md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
 def window(a,b):
  if a<base or b>base+len(code):raise ValueError("range")
  rows=[]
  for va in range(a,b,4):
   ins=list(md.disasm(code[va-base:va-base+4],va))
   if not ins:rows.append({"va":hex(va),"decode":"not ARM"});continue
   i=ins[0];row={"va":hex(va),"op":i.mnemonic,"args":i.op_str}
   if i.group(CS_GRP_CALL) and i.operands and i.operands[-1].type==ARM_OP_IMM:row["target"]=hex(i.operands[-1].imm&0xffffffff)
   rows.append(row)
  return rows
 windows={"deferred_retry":window(0x166b40,0x166bd0),
          "publish_after_update":window(0x17cae0,0x17cb90),
          "publish_candidate":window(0x180de0,0x180ea0),
          "apple_discovery_branch":window(0x17cb90,0x17cca4)}
 return {"sha256":sha(data),"windows":windows,"runtime_verified":False,"installable":False}
if __name__=="__main__":
 r=inspect(get_original(Path(sys.argv[1]).resolve(strict=True),"smartphone_integrator"))
 Path(sys.argv[2]).write_text(json.dumps(r,indent=2)+"\n")
 for k,v in r["windows"].items():print("MU1005_ACTIVATION_WINDOW",k,json.dumps(v))
 print("R105334_NEW_DEFERRED_AND_PUBLISH_EVIDENCE_ONLY")
