#!/usr/bin/env python3
"""R502: bounded static ARM call-chain expansion of 16 R500 service entries.
Never execute original code; report only addresses, symbols and allowlisted marker names."""
import concurrent.futures as cf,hashlib,io,json,struct,sys,re,subprocess
from pathlib import Path
from collections import defaultdict,deque
from elftools.elf.elffile import ELFFile
from elftools.elf.sections import SymbolTableSection
from elftools.elf.relocation import RelocationSection
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
from capstone.arm import ARM_OP_IMM,ARM_OP_MEM,ARM_REG_PC,ARM_CC_AL,ARM_CC_INVALID
PINS={"bluetooth":"7d5ae31396f016f811e18a7255bf1311e0bfa471b2a3252a6f2eb4bd3ad04272","btstack":"51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566"}
ROOTS={"bluetooth":[0x1f1908,0x1ee7d4,0x1efcc0,0x1f0d48,0x1ee2c0,0x1ef648,0x1f2028,0x1eceb8,0x1ecebc,0x1f232c],"btstack":[0x137898,0x13774c,0x137760,0x13e6b8,0x13e33c,0x13f37c]}
MARKERS=("bluetooth.enableIap","iapEnabled","SERVICETYPE_IAP2","IapDeviceServices","BluetoothSmartphoneIntegration","RFCOMM","iAP2","BtJobStartService","BtJobQuerySdp","registerService","clientConnected","clientDisconnected")
def imm(w):
    n=w&255;s=((w>>8)&15)*2
    return ((n>>s)|(n<<(32-s)))&0xffffffff if s else n
def load(p):
    data=p.read_bytes();e=ELFFile(io.BytesIO(data))
    if e.elfclass!=32 or not e.little_endian or e["e_machine"]!="EM_ARM":raise ValueError("not ARM")
    sec=e.get_section_by_name(".text");base=int(sec["sh_addr"]);code=sec.data()
    segs=[(int(s["p_vaddr"]),s.data()) for s in e.iter_segments() if s["p_type"]=="PT_LOAD"]
    labels=defaultdict(set);sizes={};got={}
    for t in e.iter_sections():
        if isinstance(t,SymbolTableSection):
            for s in t.iter_symbols():
                if s.name and s["st_value"] and s["st_shndx"]!="SHN_UNDEF":
                    v=int(s["st_value"]);labels[v].add(s.name)
                    if s["st_info"]["type"]=="STT_FUNC" and 0<s["st_size"]<=65536:sizes[v]=int(s["st_size"])
        if isinstance(t,RelocationSection):
            st=e.get_section(t["sh_link"])
            for r in t.iter_relocations():
                if r["r_info_type"]==22 and r["r_info_sym"]:got[int(r["r_offset"])]=st.get_symbol(r["r_info_sym"]).name
    plt=e.get_section_by_name(".plt")
    if plt:
        b=plt.data();v=int(plt["sh_addr"])
        for i in range(0,len(b)-11,4):
            x,y,z=struct.unpack_from("<III",b,i)
            if x&0xfffff000!=0xe28fc000 or y&0xfffff000!=0xe28cc000 or z&0xfffff000!=0xe5bcf000:continue
            slot=(v+i+8+imm(x)+imm(y)+(z&4095))&0xffffffff
            if slot in got:labels[v+i].add(got[slot]+"@PLT")
    def word(a):
        for v,b in segs:
            if v<=a and a+4<=v+len(b):return struct.unpack_from("<I",b,a-v)[0]
        return None
    def markers(a):
        for v,b in segs:
            if v<=a<v+len(b):
                chunk=b[a-v:a-v+180].split(b"\0",1)[0]
                if chunk and all(32<=n<127 for n in chunk):
                    return [m for m in MARKERS if m.lower().encode() in chunk.lower()]
        return []
    return base,code,labels,sizes,word,markers
def lane(task):
    name,p,root=task
    base,code,labels,sizes,word,markers=load(Path(p))
    def valid(a):return a%4==0 and base<=a<base+len(code)
    if not valid(root):raise ValueError("invalid pinned entry")
    md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
    pending=deque([(root,0)]);seen=set();nodes=[];all_hits=set()
    while pending and len(seen)<28:
        addr,depth=pending.popleft()
        if addr in seen or not valid(addr):continue
        seen.add(addr)
        limit=min(sizes.get(addr,256),1024,base+len(code)-addr)
        calls=[];hits=[];indirect=[];branches=[]
        # Anonymous entries are bounded to the initial linear block; named
        # entries are bounded by symbol extent. Conditional paths are candidates.
        for i in md.disasm(code[addr-base:addr-base+limit],addr):
            ops=i.operands
            if i.mnemonic in ("bl","blx") and ops:
                if ops[-1].type==ARM_OP_IMM:
                    dst=ops[-1].imm&0xffffffff
                    calls.append({"site":hex(i.address),"target":hex(dst),"symbols":sorted(labels.get(dst,[]))})
                    if depth<2 and valid(dst) and dst not in seen:pending.append((dst,depth+1))
                else:indirect.append(hex(i.address))
            if i.mnemonic=="ldr" and len(ops)==2 and ops[1].type==ARM_OP_MEM and ops[1].mem.base==ARM_REG_PC and ops[1].mem.index==0:
                v=word((i.address+8+ops[1].mem.disp)&0xffffffff)
                if v is not None:
                    for kind,val in (("literal",v),("pc-relative-candidate",(i.address+8+v)&0xffffffff)):
                        m=markers(val)
                        if m:
                            hits.append({"site":hex(i.address),"kind":kind,"markers":m});all_hits.update(m)
            if i.mnemonic in ("b","bx") and i.cc in (ARM_CC_AL,ARM_CC_INVALID):
                if i.mnemonic=="b" and ops and ops[-1].type==ARM_OP_IMM:
                    dst=ops[-1].imm&0xffffffff
                    branches.append({"site":hex(i.address),"target":hex(dst),"symbols":sorted(labels.get(dst,[]))})
                    if depth<2 and valid(dst) and dst not in seen:pending.append((dst,depth+1))
                if addr not in sizes:break
            if addr not in sizes and i.mnemonic=="pop" and "pc" in i.op_str:break
        nodes.append({"entry":hex(addr),"depth":depth,"scope":"named bounded" if addr in sizes else "anonymous bounded linear candidate","symbols":sorted(labels.get(addr,[])),"calls":calls,"tail_candidates":branches,"indirect_sites":indirect,"marker_candidates":hits})
    return {"module":name,"root":hex(root),"nodes":nodes,"markers":sorted(all_hits),"truncated":bool(pending),"runtime_verified":False,"installable":False}
def main():
    root=Path(sys.argv[1]).resolve(strict=True);out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
    tasks=[]
    for name,roots in ROOTS.items():
        matches=[p for p in root.rglob(name) if p.is_file() and not p.is_symlink() and hashlib.sha256(p.read_bytes()).hexdigest()==PINS[name]]
        if len(matches)!=1:raise ValueError("exact module missing/ambiguous: "+name)
        tasks.extend((name,str(matches[0]),addr) for addr in roots)
    assert len(tasks)==16
    with cf.ProcessPoolExecutor(max_workers=16) as pool:
        for r in pool.map(lane,tasks):
            path=out/(r["module"]+"-"+r["root"]+".json")
            path.write_text(json.dumps(r,indent=2)+"\n")
            print("R502",r["module"],r["root"],"NODES",len(r["nodes"]),"MARKERS",",".join(r["markers"]),flush=True)
    assert len(list(out.glob("*.json")))==16
if __name__=="__main__":main()
