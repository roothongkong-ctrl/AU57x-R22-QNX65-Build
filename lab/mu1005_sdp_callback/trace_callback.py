#!/usr/bin/env python3
"""Resolve the R327 PIC literals without losing the callee-saved base
at a conditional branch. Follow only the NEW callback and data pointers.
A generic original SDP query is not proof of iAP2 authorization."""
import hashlib,json,struct,sys
from pathlib import Path
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
from capstone.arm import ARM_OP_IMM
stock,out=map(Path,sys.argv[1:])
d=stock.read_bytes()
assert hashlib.sha256(d).hexdigest()=="51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566"
ph=struct.unpack_from("<I",d,28)[0]
size,count=struct.unpack_from("<HH",d,42)
segs=[(v,v+n,o,flags) for k,o,v,_,n,_,flags,_ in (struct.unpack_from("<8I",d,ph+i*size) for i in range(count)) if k==1]
def read(a,n):
    for lo,hi,o,f in segs:
        if lo<=a and a+n<=hi:return d[o+a-lo:o+a-lo+n]
    return None
def word(a):
    b=read(a,4)
    if b is None:raise ValueError(hex(a))
    return struct.unpack("<I",b)[0]
def executable(a):
    return any(lo<=a<hi and f&1 for lo,hi,o,f in segs)
# Verify LDR literal instruction's exact addressing class and destination.
def literal(a,rd):
    w=word(a)
    assert w&0xff7ff000==(0xe51f0000|(rd<<12)),(hex(a),hex(w))
    return word(a+8+(w&4095)*(1 if w&0x00800000 else -1))
pic=(0x26aff4+8+literal(0x26afe8,4))&0xffffffff
assert pic==0x2c1228
owner_slot=(pic+literal(0x26affc,2))&0xffffffff
service=(pic+literal(0x26b018,3))&0xffffffff
callback=(pic+literal(0x26b028,3))&0xffffffff
assert (owner_slot,service,callback)==(0x2c239c,0x2b8334,0x26b0d4)
assert executable(callback)
md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
def window(a,n):
    rows=[]
    for va in range(a,a+n,4):
        raw=read(va,4)
        if raw is None:break
        i=next(md.disasm(raw,va,count=1),None)
        if i is None:continue
        row={"va":hex(va),"op":i.mnemonic,"args":i.op_str}
        if i.mnemonic in ("bl","blx","b") and i.operands and i.operands[0].type==ARM_OP_IMM:
            row["target"]=hex(i.operands[0].imm)
        rows.append(row)
    return rows
# Do not assume an SDP data pointer denotes a particular service.
# Check the bounded constant table for the actual upstream iAP2 and
# CarPlay UUIDs (both byte orders); report recognizable 16-bit SDP UUIDs.
raw=read(service,64)
assert raw is not None
uuids={"iap2":bytes.fromhex("00000000decafadedecadeafdecacaff"),
       "carplay":bytes.fromhex("ec884348cd4140a29727575d50bf1fd3")}
matches={k:{"network_order":raw.find(v),"reverse_order":raw.find(v[::-1])} for k,v in uuids.items()}
short_uuid=[{"offset":i,"uuid":hex(int.from_bytes(raw[i+1:i+3],"big"))} for i in range(len(raw)-2) if raw[i]==0x19]
body=window(callback,0x220)
# Only inspect direct parser/RFCOMM callees inside the bounded callback
# region. Adjacent code is labeled as a region, not a proven function body.
targets={0x1d0210:"sdp_parse",0x2774c4:"rf_client_open"}
calls=[{"site":x["va"],"target":x["target"],"kind":targets[int(x["target"],16)]} for x in body if x.get("target") and int(x["target"],16) in targets]
report={"scope":"EXACT_STATIC_ORIGINAL_SDP_CALLBACK_CANDIDATE",
        "pic_base":hex(pic),"owner_slot":hex(owner_slot),
        "service_pointer":hex(service),"callback_pointer":hex(callback),
        "service_bytes":raw.hex(),"upstream_uuid_matches":matches,
        "short_uuid_candidates":short_uuid,"callback_region":body,
        "direct_relevant_calls_in_region":calls,
        "iap2_callback_verified":False,"runtime_verified":False,"installable":False}
out.write_text(json.dumps(report,indent=2)+"\n")
print("R105344_RESOLVED_PIC_POINTERS",json.dumps({k:report[k] for k in ("pic_base","owner_slot","service_pointer","callback_pointer")}))
print("R105344_SERVICE_DATA",json.dumps({"bytes":raw.hex(),"uuid_matches":matches,"short_uuid_candidates":short_uuid}))
print("R105344_CALLBACK_REGION",json.dumps(body))
print("R105344_DIRECT_RELEVANT_CALLS",json.dumps(calls))
