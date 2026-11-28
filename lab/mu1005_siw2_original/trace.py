#!/usr/bin/env python3
"""Read exact MU1005 SI native registration/activation caller evidence only."""
import io,json,struct,sys,subprocess,re
from pathlib import Path
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM,CS_GRP_CALL
from capstone.arm import ARM_OP_IMM
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_usb_exit"))
from native_map import get_original,sha,imm
def audit(data):
 e=ELFFile(io.BytesIO(data))
 if e.elfclass!=32 or not e.little_endian or e["e_machine"]!="EM_ARM" or e["e_type"]!="ET_EXEC":
  raise ValueError("wrong SI executable")
 t=e.get_section_by_name(".text");start=int(t["sh_addr"]);code=t.data();end=start+len(code)
 imports={}
 for s in e.iter_sections():
  if not isinstance(s,RelocationSection):continue
  sym=e.get_section(s["sh_link"])
  for r in s.iter_relocations():
   if r["r_info_type"]==22 and r["r_info_sym"]:imports[int(r["r_offset"])]=sym.get_symbol(r["r_info_sym"]).name
 names=sorted(set(imports.values()))
 dem=dict(zip(names,subprocess.run(["c++filt"],input="\n".join(names)+"\n",text=True,check=True,capture_output=True).stdout.splitlines()))
 p=e.get_section_by_name(".plt");pbase=int(p["sh_addr"]);pd=p.data();targets={}
 for o in range(0,len(pd)-11,4):
  a,b,c=struct.unpack_from("<III",pd,o)
  if a&0xfffff000!=0xe28fc000 or b&0xfffff000!=0xe28cc000 or c&0xfffff000!=0xe5bcf000:continue
  slot=(pbase+o+8+imm(a)+imm(b)+(c&4095))&0xffffffff
  if slot in imports:targets[pbase+o]=dem[imports[slot]]
 md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
 def window(lo,hi):
  if lo<start or hi>end:raise ValueError("anchor outside exact text")
  rows=[]
  for i in md.disasm(code[lo-start:hi-start],lo):
   if i.group(CS_GRP_CALL) and i.operands and i.operands[-1].type==ARM_OP_IMM:
    dst=i.operands[-1].imm&0xffffffff
    rows.append({"site":hex(i.address),"target":hex(dst),"symbol":targets.get(dst),"mnemonic":i.mnemonic})
  return rows
 regions={"registration_before_add":[0x17c500,0x17c760],"registration_after_add":[0x17c760,0x17cb80],
          "deferred_activation_retry":[0x166ae0,0x166c20],"state_reset":[0x187f80,0x188100],
          "native_add_body":[0x16ff4c,0x170560]}
 rows={k:window(*v) for k,v in regions.items()}
 # Check the actual original known callsite rather than searching unrelated symbols.
 known=[x for x in rows["registration_before_add"] if x["site"]=="0x17c75c" and x["target"]=="0x16ff4c"]
 if not known:raise ValueError("known registration callsite not recovered")
 selected={int(x["target"],16) for k in ("registration_before_add","registration_after_add","deferred_activation_retry") for x in rows[k] if not x["symbol"] and start<=int(x["target"],16)<end}
 # Only report direct callers for the small anchored candidate set; no automatic VA patch.
 callers={hex(a):[] for a in sorted(selected)}
 for off in range(0,len(code)-3,4):
  v=struct.unpack_from("<I",code,off)[0]
  if v&0x0f000000!=0x0b000000 or v>>28==15:continue
  rel=(v&0xffffff)<<2
  if rel&0x2000000:rel-=0x4000000
  site=start+off;dst=(site+8+rel)&0xffffffff
  if dst in selected:callers[hex(dst)].append(hex(site))
 strings=[{"plt":hex(a),"symbol":n} for a,n in sorted(targets.items()) if re.search(r"UnicodeString8|String8::|setString|notify|publish",n,re.I)]
 return {"sha256":sha(data),"regions":rows,"unicode_and_publish_imports":strings,
         "candidate_callers":{a:{"count":len(v),"sites":v[:40]} for a,v in callers.items()},
         "runtime_verified":False,"installable":False}
if __name__=="__main__":
 report=audit(get_original(Path(sys.argv[1]).resolve(strict=True),"smartphone_integrator"))
 Path(sys.argv[2]).write_text(json.dumps(report,indent=2)+"\n")
 for k,v in report["regions"].items():print("MU1005_SI_ANCHORED_CALLS",k,json.dumps(v))
 print("MU1005_SI_STRING_IMPORTS",json.dumps(report["unicode_and_publish_imports"]))
 print("R105331_ORIGINAL_ANCHOR_EVIDENCE_ONLY")
