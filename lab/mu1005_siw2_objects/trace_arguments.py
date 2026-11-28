#!/usr/bin/env python3
"""New evidence: actual register/stack arguments at known native callsites.
No patch generation or inference that a candidate is an authenticated route."""
import io,json,struct,sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM,CS_GRP_CALL
from capstone.arm import ARM_OP_IMM
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_usb_exit"))
from native_map import get_original,sha
def inspect(data):
 e=ELFFile(io.BytesIO(data));s=e.get_section_by_name(".text");base=int(s["sh_addr"]);code=s.data();end=base+len(code)
 if e.elfclass!=32 or not e.little_endian or e["e_machine"]!="EM_ARM" or e["e_type"]!="ET_EXEC":raise ValueError("wrong target")
 md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
 def window(a,b):
  if a<base or b>end:raise ValueError("invalid range")
  return [{"va":hex(i.address),"op":i.mnemonic,"args":i.op_str} for i in md.disasm(code[a-base:b-base],a)]
 windows={"native_info_construct_and_metadata":window(0x17c5a0,0x17c760),
          "native_update_and_publish_candidates":window(0x17ca40,0x17caf0),
          "native_destroy_and_post_update":window(0x17c820,0x17c940),
          "deferred_activation_branch":window(0x166b40,0x166bc0)}
 # Actual direct calls to this firmware's setString PLT, with the preceding
 # instruction window. A register value is not presumed constant across calls.
 calls=[]
 for off in range(0,len(code)-3,4):
  w=struct.unpack_from("<I",code,off)[0]
  if w&0x0f000000!=0x0b000000 or w>>28==15:continue
  rel=(w&0xffffff)<<2
  if rel&0x2000000:rel-=0x4000000
  a=base+off
  if (a+8+rel)&0xffffffff!=0x114694:continue
  calls.append({"site":hex(a),"context":window(max(base,a-32),a+4)})
 return {"sha256":sha(data),"windows":windows,"set_string_call_count":len(calls),"set_string_calls":calls[:80],
         "runtime_verified":False,"installable":False}
if __name__=="__main__":
 r=inspect(get_original(Path(sys.argv[1]).resolve(strict=True),"smartphone_integrator"))
 Path(sys.argv[2]).write_text(json.dumps(r,indent=2)+"\n")
 for k,v in r["windows"].items():print("MU1005_SI_ARGUMENT_WINDOW",k,json.dumps(v))
 print("MU1005_SETSTRING_COUNT",r["set_string_call_count"])
 for x in r["set_string_calls"][:16]:print("MU1005_SETSTRING_CALL",json.dumps(x))
 print("R105333_ACTUAL_ARGUMENT_EVIDENCE_ONLY")
