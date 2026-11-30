#!/usr/bin/env python3
"""Recover original generated Bluetooth ASI method names from symbol-rich CarLife.
Compare exact stable ARM function words against stripped peer executables.
No native execution, patch, or claim of live ownership."""
import hashlib,io,json,re,struct,subprocess,sys
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from elftools.elf.elffile import ELFFile
from elftools.elf.sections import SymbolTableSection
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
root=Path(sys.argv[1]).resolve(strict=True);out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
PINS={"bluetooth":"7d5ae31396f016f811e18a7255bf1311e0bfa471b2a3252a6f2eb4bd3ad04272","dio_manager":"e40b5bf9df3f96221ac01bc0484e06493e6c58e60cca32d2547939ff1d56f63c"}
def module(name):
    rows=[]
    for p in root.rglob(name):
        if not p.is_file() or p.is_symlink():continue
        b=p.read_bytes()
        if b[:4]!=b"\x7fELF":continue
        digest=hashlib.sha256(b).hexdigest()
        if name in PINS and digest!=PINS[name]:continue
        e=ELFFile(io.BytesIO(b))
        if e.elfclass==32 and e.little_endian and e["e_machine"]=="EM_ARM":rows.append((p,b,digest,e))
    if len(rows)!=1:raise ValueError("missing or ambiguous "+name)
    return rows[0]
def text(e):
    s=e.get_section_by_name(".text");return int(s["sh_addr"]),s.data()
def normal(w):
    # Preserve the opcode, condition, registers and ordinary immediates.
    # Drop only direct ARM branch displacement and PC-relative LDR displacement.
    if w>>28!=15 and w&0x0e000000==0x0a000000:return w&0xff000000
    if w&0x0f7f0000==0x051f0000:return w&0xfffff000
    return w
def source():
    p,b,d,e=module("carlife");base,code=text(e);by={}
    for t in e.iter_sections():
        if not isinstance(t,SymbolTableSection):continue
        for s in t.iter_symbols():
            if s["st_info"]["type"]!="STT_FUNC" or s["st_shndx"]=="SHN_UNDEF":continue
            n=s.name;v=int(s["st_value"]);size=int(s["st_size"])
            if "BluetoothSmartphoneIntegration" not in n or not size or v%4 or not base<=v<base+len(code):continue
            if size%4 or v+size>base+len(code):continue
            by[(v,n)]=size
    names=sorted({n for v,n in by})
    dem=dict(zip(names,subprocess.run(["c++filt"],input="\n".join(names)+"\n",text=True,capture_output=True,check=True).stdout.splitlines()))
    rows=[];patterns=[]
    for (v,n),size in sorted(by.items()):
        row=dict(symbol=n,demangled=dem.get(n,n),va=hex(v),size=size)
        rows.append(row)
        if not 48<=size<=4096:continue
        words=tuple(normal(w[0]) for w in struct.iter_unpack("<I",code[v-base:v-base+size]))
        # At least 8 distinct normalized words; never map short boilerplate.
        if len(set(words))<8:continue
        patterns.append((row,words))
    if not rows:raise ValueError("no named original ASI methods")
    (out/"carlife-symbols.json").write_text(json.dumps(dict(sha256=d,methods=rows,scope="original symbol evidence only"),indent=2)+"\n")
    print("R503_NAMED_METHODS",len(rows),"SIGNATURES",len(patterns),flush=True)
    return patterns
def compare(task):
    name,patterns=task
    p,b,d,e=module(name);base,code=text(e)
    words=[normal(w[0]) for w in struct.iter_unpack("<I",code[:len(code)//4*4])]
    by=defaultdict(list)
    for i,w in enumerate(words):by[w].append(i)
    found=[]
    for row,pattern in patterns:
        starts=[]
        for i in by.get(pattern[0],[]):
            if i+len(pattern)<=len(words) and tuple(words[i:i+len(pattern)])==pattern:starts.append(i)
        if not starts:continue
        # Only a unique full normalized extent match is an address candidate.
        found.append(dict(source=row,matching_addresses=[hex(base+i*4) for i in starts[:30]],matches=len(starts),unique=len(starts)==1))
    result=dict(module=name,sha256=d,candidates=found,scope="full normalized ARM word match; does not prove identical literals, semantics, call signature, or live runtime",runtime_verified=False,installable=False)
    (out/(name+"-method-matches.json")).write_text(json.dumps(result,indent=2)+"\n")
    print("R503",name,"MATCHES",len(found),"UNIQUE",sum(r["unique"] for r in found),flush=True)
if __name__=="__main__":
    patterns=source()
    with ProcessPoolExecutor(max_workers=3) as pool:list(pool.map(compare,[(n,patterns) for n in ("dio_manager","bluetooth","gal")]))
