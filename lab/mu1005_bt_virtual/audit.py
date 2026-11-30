#!/usr/bin/env python3
"""R500: follow original C++ virtual service/proxy slots, not just named imports.
Read-only metadata. No native call, no reconstructed instructions, no auth bypass."""
import hashlib, io, json, re, struct, sys, subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from elftools.elf.elffile import ELFFile
from elftools.elf.sections import SymbolTableSection
from elftools.elf.relocation import RelocationSection
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM
from capstone.arm import ARM_OP_IMM
root=Path(sys.argv[1]).resolve(strict=True)
out=Path(sys.argv[2]);out.mkdir(exist_ok=True)
pins={"bluetooth":"7d5ae31396f016f811e18a7255bf1311e0bfa471b2a3252a6f2eb4bd3ad04272","dio_manager":"e40b5bf9df3f96221ac01bc0484e06493e6c58e60cca32d2547939ff1d56f63c","btstack":"51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566"}
names=["bluetooth","dio_manager","btstack","carlife"]
def audit(name):
    matches=[p for p in root.rglob(name) if p.is_file() and not p.is_symlink()]
    candidates=[]
    for p in matches:
        d=p.read_bytes()
        if d[:4]!=b"\x7fELF":continue
        sha=hashlib.sha256(d).hexdigest()
        if name in pins and sha!=pins[name]:continue
        candidates.append((p,d,sha))
    if len(candidates)!=1:raise ValueError(name+" exact original candidate count "+str(len(candidates)))
    p,d,sha=candidates[0]
    e=ELFFile(io.BytesIO(d))
    if e.elfclass!=32 or not e.little_endian or e["e_machine"]!="EM_ARM":raise ValueError("not original ARM")
    segments=[(int(s["p_vaddr"]),s.data(),int(s["p_flags"])) for s in e.iter_segments() if s["p_type"]=="PT_LOAD"]
    def word(a):
        for v,b,f in segments:
            if v<=a and a+4<=v+len(b):return struct.unpack_from("<I",b,a-v)[0]
        return None
    def executable(a):
        return any(v<=a<v+len(b) and f&1 for v,b,f in segments)
    syms={}
    for t in e.iter_sections():
        if not isinstance(t,SymbolTableSection):continue
        for s in t.iter_symbols():
            if not s.name or s["st_shndx"]=="SHN_UNDEF" or not s["st_value"]:continue
            syms[(s.name,int(s["st_value"]))]=dict(name=s.name,va=int(s["st_value"]),size=int(s["st_size"]),type=s["st_info"]["type"])
    labels={}
    for s in syms.values():labels.setdefault(s["va"],[]).append(s["name"])
    rels={}
    for sec in e.iter_sections():
        if not isinstance(sec,RelocationSection):continue
        st=e.get_section(sec["sh_link"])
        for r in sec.iter_relocations():
            if not r["r_info_sym"]:continue
            sym=st.get_symbol(r["r_info_sym"])
            rels[int(r["r_offset"])]=dict(symbol=sym.name,va=int(sym["st_value"]),type=int(r["r_info_type"]),undefined=sym["st_shndx"]=="SHN_UNDEF")
    def imm(w):
        n=w&255;s=((w>>8)&15)*2
        return ((n>>s)|(n<<(32-s)))&0xffffffff if s else n
    plt=e.get_section_by_name(".plt")
    if plt:
        b=plt.data();v=int(plt["sh_addr"])
        for i in range(0,len(b)-11,4):
            a,k,c=struct.unpack_from("<III",b,i)
            if a&0xfffff000!=0xe28fc000 or k&0xfffff000!=0xe28cc000 or c&0xfffff000!=0xe5bcf000:continue
            slot=(v+i+8+imm(a)+imm(k)+(c&4095))&0xffffffff
            if slot in rels and rels[slot]["type"]==22:labels.setdefault(v+i,[]).append(rels[slot]["symbol"]+"@PLT")
    pattern=re.compile(r"BluetoothSmartphoneIntegration|IapDeviceServices|BtJobStartService|BtJobQuerySdp")
    tables=[s for s in syms.values() if s["name"].startswith("_ZTV") and pattern.search(s["name"]) and 8<=s["size"]<=1024 and s["size"]%4==0]
    # Exact named function extent when available; anonymous entries get a
    # bounded first basic block only, never an invented function signature.
    md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
    code=e.get_section_by_name(".text")
    base=int(code["sh_addr"]);raw=code.data()
    sizes={}
    for s in syms.values():
        if s["type"]=="STT_FUNC" and 0<s["size"]<=65536:sizes[s["va"]]=s["size"]
    def trace(addr):
        if addr&3 or not base<=addr<base+len(raw):return {"status":"not ARM text"}
        sz=sizes.get(addr);n=min(sz or 96,1024,base+len(raw)-addr)
        calls=[];indirect=[]
        for ins in md.disasm(raw[addr-base:addr-base+n],addr):
            if ins.mnemonic in ("bl","blx") and ins.operands:
                if ins.operands[-1].type==ARM_OP_IMM:
                    dst=ins.operands[-1].imm&0xffffffff
                    calls.append({"site":hex(ins.address),"target":hex(dst),"symbols":labels.get(dst,[])})
                else:indirect.append(hex(ins.address))
            if not sz and (ins.mnemonic in ("b","bx") or ins.mnemonic.startswith("pop") and "pc" in ins.op_str):break
        return {"scope":"named extent (bounded)" if sz else "anonymous bounded entry candidate","calls":calls,"indirect_call_sites":indirect}
    entries=[]
    for t in sorted(tables,key=lambda a:a["va"]):
        slots=[]
        for off in range(0,t["size"],4):
            a=t["va"]+off;rawval=word(a)
            if rawval is None:continue
            r=rels.get(a)
            # Only unambiguous file-backed pointers or defined ABS32 relocation.
            target=rawval
            if r:
                if r["undefined"]:target=None
                elif r["type"]==2:target=(r["va"]+rawval)&0xffffffff
                elif r["type"] not in (23,):target=None
            item={"byte_offset":off,"slot_va":hex(a),"relocation":r}
            if target is not None and target!=0 and executable(target&~1):
                item.update(target=hex(target),symbols=labels.get(target,[]),entry=trace(target))
            slots.append(item)
        entries.append({"name":t["name"],"va":hex(t["va"]),"size":t["size"],"slots":slots})
    if name in ("bluetooth","dio_manager","btstack") and not entries:raise ValueError(name+" no expected original virtual table")
    result={"module":name,"sha256":sha,"pinned":name in pins,"tables":entries,"scope":"static C++ virtual dispatch candidates; ABI method semantics, IPC registration, live ownership and wireless session not proven","runtime_verified":False,"installable":False}
    (out/(name+"-virtual.json")).write_text(json.dumps(result,indent=2)+"\n")
    print("R500",name,"TABLES",len(entries),"EXECUTABLE_SLOT_CANDIDATES",sum("target" in s for t in entries for s in t["slots"]),flush=True)
with ThreadPoolExecutor(max_workers=4) as ex:list(ex.map(audit,names))
