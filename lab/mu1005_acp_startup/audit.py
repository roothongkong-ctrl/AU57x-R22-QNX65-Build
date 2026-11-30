"""Read-only exact OEM ACP startup call summary. No code patch, chip emulation or key access."""
import hashlib,io,json,re,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_first_link_matrix"))
from probe import Binary
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
from capstone.arm import ARM_OP_IMM
from elftools.elf.sections import SymbolTableSection
root=Path(sys.argv[1]).resolve(strict=True)
pins={"mm-ipod":"4b87cd2d41ddcee2f38800feafe8b4b340e4f23e1d86c7e97af303522aa15d09","ipod-acp-i2c.so":"f9f976d8245be27154215343134f1c1f0e562a46723f3bfa607de973d84abcf0"}
def get(n):
    for p in root.rglob(n):
        if p.is_file() and p.resolve().is_relative_to(root):
            d=p.read_bytes()
            if hashlib.sha256(d).hexdigest()==pins[n]:return Binary(d)
    raise ValueError("missing pinned "+n)
md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True
def calls(b,va,n):
    if not (b.va<=va<va+n<=b.va+len(b.code)):return []
    rows=[]
    for i in md.disasm(b.code[va-b.va:va-b.va+n],va):
        if i.mnemonic not in ("bl","blx") or not i.operands or i.operands[0].type!=ARM_OP_IMM:continue
        target=i.operands[0].imm
        labs=[x for x in b.labels(target) if not x.startswith("$")]
        if labs:rows.append({"site":hex(i.address),"target":hex(target),"labels":labs})
    return rows
a=get("ipod-acp-i2c.so");m=get("mm-ipod")
rows=[]
for va,n,name in sorted(set(a.funcs)):
    if not 0<n<=4096:continue
    if not re.search(r"acp|i2c|init|open|close",name,re.I):continue
    rows.append({"name":name,"va":hex(va),"size":n,"calls":calls(a,va,n)})
imports=sorted({s.name for sec in a.e.iter_sections() if isinstance(sec,SymbolTableSection) for s in sec.iter_symbols() if s["st_shndx"]=="SHN_UNDEF" and re.search(r"open|close|devctl|i2c|errno|ioctl|log",s.name,re.I)})
startup=[]
for va,n,name in m.funcs:
    if name in ("device_acp_init","ipod_main","device_drvr_init","device_transport_init"):
        startup.append({"name":name,"va":hex(va),"calls":[x for x in calls(m,va,n) if any(re.search(r"acp|drvr|transport|mount|iface",s,re.I) for s in x["labels"])]})
assert rows and startup
# Summarize only API names and cross references, never firmware bytes, keys or credentials.
result={"scope":"static named original ACP dependency evidence only; not live MFi authentication or an install package","pins":pins,"acp_imports":imports,"acp_functions":rows,"mm_ipod_startup":startup,"physical_chip_available":False,"installable":False}
Path(sys.argv[2]).write_text(json.dumps(result,indent=2)+"\n")
print("R480_ACP_STARTUP_SUMMARY",json.dumps(result,sort_keys=True))
