#!/usr/bin/env python3
"""R540 independent owner-boundary analysis on exact original ELFs.
Read-only. Candidate indirect-call structure or imported ABI is not live proof.
"""
import json,sys,struct,re
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_first_link_matrix"))
from probe import Binary,load,prel_branch
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM,CS_GRP_CALL,CS_GRP_JUMP,CS_GRP_RET
from capstone.arm import ARM_OP_REG,ARM_OP_MEM,ARM_REG_PC,ARM_REG_R0,ARM_CC_AL,ARM_CC_INVALID
md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
LANES={
 "bt-start-virtual":"btstack","bt-stop-virtual":"btstack",
 "bt-owner-dispatch":"btstack","bt-app-start-command":"bluetooth",
 "si-session-callback":"smartphone_integrator","dio-receiver-lifecycle":"dio_manager"}
def window(b,a,pre=24,post=28):
    result=[]
    for p in range(a-pre,a+post+4,4):
        w=b.word(p)
        if w is None:continue
        i=next(md.disasm(w.to_bytes(4,"little"),p,count=1),None)
        if i:result.append({"va":hex(p),"op":i.mnemonic,"args":i.op_str})
    return result
def vslots(b,target):
    # Exact BluetoothServices address point, not arbitrary data pointers.
    return [p-0x2be500 for p in range(0x2be500,0x2be500+72,4)
            if b.word(p)==target]
def virtual(b,slots):
    if not slots:return []
    rows=[]
    for off in range(0,len(b.code)-3,4):
        w=struct.unpack_from("<I",b.code,off)[0]
        if w&0xfffffff0!=0xe12fff30:continue
        a=b.va+off
        # A bounded symbolic straight-line suffix: preserve copied registers,
        # model two-level loads, clear on every control-flow/conditional edge.
        start=max(0,off-48);start-=start%4
        seq=list(md.disasm(b.code[start:off+4],b.va+start))
        if not seq or seq[-1].address!=a:continue
        regs={}
        def val(r):return regs.get(r,("input",r))
        for i in seq[:-1]:
            if i.cc not in (ARM_CC_AL,ARM_CC_INVALID) or i.group(CS_GRP_CALL) or i.group(CS_GRP_JUMP) or i.group(CS_GRP_RET):
                regs={};continue
            o=i.operands;result=None;dest=None
            if o and o[0].type==ARM_OP_REG:
                dest=o[0].reg
                if i.mnemonic=="mov" and len(o)==2 and o[1].type==ARM_OP_REG and not o[1].shift.type:
                    result=val(o[1].reg)
                elif i.mnemonic=="ldr" and len(o)==2 and o[1].type==ARM_OP_MEM and not i.writeback:
                    m=o[1].mem
                    if m.base!=ARM_REG_PC and not m.index:
                        result=("load",val(m.base),m.disp)
            try:_,writes=i.regs_access()
            except Exception:regs={};continue
            if ARM_REG_PC in writes:regs={};continue
            for reg in writes:regs[reg]=("unknown",reg,i.address)
            if dest and result is not None:regs[dest]=result
        o=seq[-1].operands
        if not o or o[0].type!=ARM_OP_REG:continue
        call=val(o[0].reg)
        # Require actual two-level vtable dispatch with this pointer in r0.
        if len(call)!=3 or call[0]!="load" or call[2] not in slots:continue
        table=call[1]
        if len(table)!=3 or table[0]!="load" or table[2]!=0 or table[1]!=val(ARM_REG_R0):continue
        rows.append({"site":hex(a),"slot_offset":call[2],"owner":b.owner(a),"window":window(b,a)})
    return rows
def import_edges(b,rx):
    pattern=re.compile(rx,re.I)
    targets={a:n for a,n in b.plt.items() if pattern.search(n)}
    calls=[]
    for off in range(0,len(b.code)-3,4):
        a=b.va+off;v=prel_branch(struct.unpack_from("<I",b.code,off)[0],a)
        if v in targets:
            calls.append({"site":hex(a),"import":targets[v],"owner":b.owner(a),"window":window(b,a)})
    return {"imports":{hex(a):n for a,n in targets.items()},"calls":calls}
def main():
    lane,root,out=sys.argv[1:];b=Binary(load(Path(root).resolve(),LANES[lane]))
    if lane.startswith("bt-") and LANES[lane]=="btstack":
        assert b.word(0x2be500)==0x11e9b0 and b.word(0x11ec98)==0xe5c531b0
    if lane in ("bt-start-virtual","bt-stop-virtual"):
        t=0x11e9b0 if lane=="bt-start-virtual" else 0x125908
        slots=vslots(b,t)
        hits=virtual(b,slots)
        result={"target":hex(t),"verified_table_offsets":slots,"indirect_candidates":hits,"object_type_proven":False}
        print("R540_VIRTUAL",lane,"slots",slots,"candidates",len(hits))
        for row in hits[:25]:print("R540_CANDIDATE",row["site"],row["owner"])
    else:
        patterns={
          "bt-owner-dispatch":r"ActiveObject.*(dispatch|enque|threadLoop|stop)|pthread_mutex_(lock|unlock)",
          "bt-app-start-command":r"(Bluetooth|BTStack|ServiceRegistration).*(start|stop|registerService|unregisterService)",
          "si-session-callback":r"(ProcessTNG|CarPlay|SmartphoneIntegration|Iap2).*(start|stop|connect|activate|release)",
          "dio-receiver-lifecycle":r"AirPlayReceiverServer(Create|SetDelegate|Control|GetDispatchQueue|Release|Stop)|dispatch_(sync|async|release)"
        }
        result=import_edges(b,patterns[lane])
        # Group precise original imported calls rather than generic string hits.
        by={}
        for x in result["calls"]:by[x["import"]]=by.get(x["import"],0)+1
        print("R540_IMPORT_BOUNDARY",lane,json.dumps(by,sort_keys=True))
        print("R540_NAMED_IMPORTS",len(result["imports"]),"CALLS",len(result["calls"]))
    report={"lane":lane,"original":LANES[lane],"scope":"STATIC_OWNER_CANDIDATES_ONLY","result":result,
            "actual_startup_connected":False,"live_lease_proven":False,"installable":False}
    Path(out).write_text(json.dumps(report,indent=2)+"\n")
if __name__=="__main__":main()
