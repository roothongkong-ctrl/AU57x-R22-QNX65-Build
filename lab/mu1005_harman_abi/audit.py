"""Read exact stock binaries; summarize callback ABI evidence without publishing OEM instruction bodies."""
import hashlib,json,sys
from pathlib import Path
from collections import Counter
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
from capstone.arm import ARM_OP_MEM,ARM_OP_REG,ARM_OP_IMM
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_first_link_matrix"))
from probe import Binary
root=Path(sys.argv[1]).resolve(strict=True)
out=Path(sys.argv[2]);lane=sys.argv[3]
pins={"usb":"e1743821b166fcd93992b45fc7064ad14763ee8a4445478e9aa36e696f2f6e95","driver":"42fd984ebbdccd11595bd45909683829565147c8cbc8a482618d6dd8e564d3bf","acp":"f9f976d8245be27154215343134f1c1f0e562a46723f3bfa607de973d84abcf0"}
names={"usb":"ipod-transport-usbdevice.so","driver":"ipod-drvr-iap2.so","acp":"ipod-acp-i2c.so"}
def read(k):
    candidates=[p for p in root.rglob(names[k]) if p.is_file() and p.resolve().is_relative_to(root)]
    for p in candidates:
        d=p.read_bytes()
        if hashlib.sha256(d).hexdigest()==pins[k]:return Binary(d)
    raise ValueError("missing pinned "+k)
md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
def func(b,addr,name=None):
    sizes={n for a,n,s in b.funcs if a==addr and (name is None or s==name)}
    if len(sizes)!=1:raise ValueError("unknown exact function extent "+hex(addr))
    n=sizes.pop()
    if not 0<n<=8192 or not b.va<=addr<addr+n<=b.va+len(b.code):raise ValueError("bad extent")
    marks=sorted((a,s.split(".")[0]) for a,ns in b.names.items() for s in ns if s.split(".")[0] in ("$a","$d","$t"))
    summary={"name":name or b.labels(addr),"va":hex(addr),"size":n,"memory_by_base":{},"direct_calls":{},"return_immediate_candidates":[]}
    mem=Counter();calls=Counter();ret=[]
    for a in range(addr,addr+n,4):
        mode=next((m for v,m in reversed(marks) if v<=a),None)
        if mode in ("$d","$t"):continue
        ins=next(md.disasm(b.code[a-b.va:a-b.va+4],a,count=1),None)
        if not ins:continue
        for op in ins.operands:
            if op.type==ARM_OP_MEM:
                base=ins.reg_name(op.mem.base)
                if base in ("r0","r1","r2","r3"):
                    mem[(ins.mnemonic,base,int(op.mem.disp))]+=1
        if ins.mnemonic in ("bl","blx") and ins.operands and ins.operands[0].type==ARM_OP_IMM:
            for label in b.labels(ins.operands[0].imm):calls[label]+=1
        if ins.mnemonic.startswith("mov") and len(ins.operands)==2 and ins.operands[0].type==ARM_OP_REG and ins.reg_name(ins.operands[0].reg)=="r0" and ins.operands[1].type==ARM_OP_IMM:
            ret.append(int(ins.operands[1].imm))
    summary["memory_by_base"]=[{"operation":m,"base":r,"offset":o,"count":n} for (m,r,o),n in sorted(mem.items())]
    summary["direct_calls"]=dict(sorted(calls.items()))
    summary["return_immediate_candidates"]=sorted(set(ret))
    return summary
if lane=="capabilities":
    b=read("usb")
    rows=[func(b,a) for a in (0x1874,0x18bc,0x18cc,0x1910)]
elif lane=="identification":
    b=read("driver")
    rows=[func(b,a,n) for a,n in ((0xd490,"ident_info_tspbt"),(0xabf8,"ident_info_tspwifi"),(0x21144,"transport_get_link_params"))]
else:raise ValueError("unknown lane")
assert len(rows)>=3 and all(r["size"]>0 for r in rows)
result={"scope":"STATIC_ONLY: direct ARM operand/call summaries; no claim of complete runtime ABI or valid Bluetooth capability values","lane":lane,"rows":rows,"installable":False}
out.write_text(json.dumps(result,indent=2)+"\n")
print("R473_ABI_SUMMARY",json.dumps(result,sort_keys=True))
