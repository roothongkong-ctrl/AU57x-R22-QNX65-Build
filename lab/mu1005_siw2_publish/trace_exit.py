#!/usr/bin/env python3
"""Exact target, new focused callsites for the state getter and teardown.
The OEM reset stores alone do not prove callable disconnect semantics."""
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
 targets={0x180de0,0x17f79c,0x166a70,0x18534c,0x183e0c,0x185048,0x1878f4,0x1842b0}
 calls={hex(a):[] for a in targets}
 for off in range(0,len(code)-3,4):
  w=struct.unpack_from("<I",code,off)[0]
  if w&0x0f000000!=0x0b000000 or w>>28==15:continue
  rel=(w&0xffffff)<<2
  if rel&0x2000000:rel-=0x4000000
  site=base+off;dest=(site+8+rel)&0xffffffff
  if dest in targets:calls[hex(dest)].append(hex(site))
 windows={"activation_entry":win(0x166a70,0x166ae0),"reset_prefix":win(0x187ee0,0x187f80),
          "reset_tail":win(0x188018,0x188120),"reset_callee":win(0x18534c,0x1853cc),
          "discovery_notification_tail":win(0x180ea0,0x1810e0),
          "alternate_notification":win(0x17f79c,0x17f81c)}
 # Native onJob_disconnect uses a state object's vtable in the donor.
 # Look for local ARM indirect calls preceded by load from slot 32.
 # Limit to the controller region near known activation; do not assert
 # slot 32 means disconnect without caller argument/semantic evidence.
 candidates=[]
 for a in range(0x164000,0x168000,4):
  ins=win(a,a+4)
  if ins and ins[0]["op"]=="blx" and ins[0]["args"].startswith("r"):
   ctx=win(a-28,a+4)
   if any(x["op"].startswith("ldr") and "#0x20]" in x["args"] for x in ctx):
    candidates.append({"site":hex(a),"context":ctx})
 return {"sha256":sha(data),"callers":calls,"windows":windows,"vtable_candidates":candidates,
         "runtime_verified":False,"installable":False}
if __name__=="__main__":
 r=inspect(get_original(Path(sys.argv[1]).resolve(strict=True),"smartphone_integrator"))
 Path(sys.argv[2]).write_text(json.dumps(r,indent=2)+"\n")
 for k,v in r["windows"].items():print("MU1005_EXIT_WINDOW",k,json.dumps(v))
 print("MU1005_EXIT_DIRECT_CALLERS",json.dumps(r["callers"]))
 print("MU1005_EXIT_VTABLE_CANDIDATES",json.dumps(r["vtable_candidates"][:30]))
 print("R105337_EXIT_CALL_PATH_EVIDENCE_ONLY")
