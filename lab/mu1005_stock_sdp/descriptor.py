#!/usr/bin/env python3
"""Resolve exact original SDP query descriptor and its callback candidates.
R105.239 established the single query call; no new broad scan or SDK build."""
import hashlib, json, struct, sys
from pathlib import Path
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM
from capstone.arm import ARM_OP_REG, ARM_OP_IMM, ARM_OP_MEM, ARM_REG_PC, ARM_CC_AL
d=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(d).hexdigest()=="51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566"
ph=struct.unpack_from("<I",d,28)[0]; size,count=struct.unpack_from("<HH",d,42)
segs=[(v,v+n,o,flags) for k,o,v,_,n,_,flags,_ in (struct.unpack_from("<8I",d,ph+i*size) for i in range(count)) if k==1]
def read(a,n):
    for lo,hi,o,f in segs:
        if lo<=a and a+n<=hi:return d[o+a-lo:o+a-lo+n]
    return None
def word(a):
    v=read(a,4)
    return struct.unpack("<I",v)[0] if v is not None else None
def executable(a):
    return any(lo<=a<hi and f&1 for lo,hi,o,f in segs)
md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
def window(a,n):
    out=[]; regs={}
    for va in range(a,a+n,4):
        v=read(va,4)
        if v is None:break
        i=next(md.disasm(v,va,count=1),None)
        if not i:regs.clear();continue
        o=i.operands;row={"va":hex(va),"op":i.mnemonic,"args":i.op_str}
        before=dict(regs)
        try:
            _,writes=i.regs_access()
            for r in writes:regs.pop(r,None)
        except Exception:regs.clear()
        if len(o)==2 and o[0].type==ARM_OP_REG and o[1].type==ARM_OP_MEM and o[1].mem.base==ARM_REG_PC and i.mnemonic=="ldr":
            slot=va+8+o[1].mem.disp;value=word(slot)
            row["literal_slot"]=hex(slot)
            if value is not None:row["literal_word"]=hex(value);regs[o[0].reg]=value
        elif i.mnemonic in ("add","sub") and len(o)==3 and o[0].type==ARM_OP_REG and o[1].type==ARM_OP_REG:
            left=va+8 if o[1].reg==ARM_REG_PC else before.get(o[1].reg)
            right=o[2].imm if o[2].type==ARM_OP_IMM else before.get(o[2].reg) if o[2].type==ARM_OP_REG and not o[2].shift.type else None
            if left is not None and right is not None:
                value=(left+(right if i.mnemonic=="add" else -right))&0xffffffff
                regs[o[0].reg]=value;row["derived_address"]=hex(value);row["in_executable_segment"]=executable(value)
        elif i.mnemonic=="mov" and len(o)==2 and o[0].type==ARM_OP_REG:
            v=o[1].imm if o[1].type==ARM_OP_IMM else before.get(o[1].reg) if o[1].type==ARM_OP_REG and not o[1].shift.type else None
            if v is not None:regs[o[0].reg]=v
        if i.cc!=ARM_CC_AL:regs.clear()
        if i.mnemonic in ("bl","blx","b","bx") and o and o[0].type==ARM_OP_IMM:
            row["target"]=hex(o[0].imm)
            # A direct call may change caller-saved r0-r3/ip, keep no
            # propagation across control flow other than callee-saved regs.
            if i.mnemonic=="b":regs.clear()
            else:
                for reg in list(regs):
                    if md.reg_name(reg) in ("r0","r1","r2","r3","ip","r12","lr","pc"):regs.pop(reg,None)
        out.append(row)
    return out
q=window(0x26af80,0x140);native=window(0x1d0c08,0x130);parse=window(0x1d0210,0x100)
assert any(x["va"]=="0x26b03c" and x.get("target")=="0x1d0c08" for x in q)
# Resolve the PIC base using the actual prologue, preserving literal words.
# Candidates only: don't assume the pointer fields are callbacks/UUIDs.
candidates=[]
for x in q:
    if x["va"] in ("0x26b020","0x26b02c"):
        a=x.get("derived_address")
        row={"store_site":hex(int(x["va"],16)+4),"target":a}
        if a and executable(int(a,16)):row["target_code"]=window(int(a,16),0x80)
        candidates.append(row)
out={"query_caller":q,"native_query":native,"native_parser":parse,"descriptor_pointer_candidates":candidates,"runtime_verified":False,"installable":False}
for k in ("query_caller","native_query","native_parser","descriptor_pointer_candidates"):
    print("SDP_CONTRACT",k,json.dumps(out[k]))
Path(sys.argv[2]).write_text(json.dumps(out,indent=2)+"\n")
