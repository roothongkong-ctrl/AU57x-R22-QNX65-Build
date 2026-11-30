"""Read-only target compatibility audit; no hook execution or firmware patch."""
import hashlib, json, re, struct, sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_THUMB
from capstone.arm import ARM_OP_REG, ARM_OP_IMM, ARM_OP_MEM, ARM_REG_PC

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

target_pin = "51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566"
target = [p for p in Path(sys.argv[1]).rglob("btstack") if p.is_file() and sha(p)==target_pin]
assert len(target)==1, "exact target not uniquely found"
hook = Path(sys.argv[2])
assert sha(hook)=="95a75391792c7266eb8c759c20f3b35745d2cd890b74fad45e2c36a5406e9d4e"
with target[0].open("rb") as f, hook.open("rb") as g:
    t, h = ELFFile(f), ELFFile(g)
    assert all(e.elfclass==32 and e["e_machine"]=="EM_ARM" and e.little_endian for e in (t,h))
    text=t.get_section_by_name(".text")
    lo,hi=int(text["sh_addr"]),int(text["sh_addr"]+text["sh_size"])
    print("TARGET_TEXT_RANGE",hex(lo),hex(hi))
    print("TARGET_SHA256",target_pin)
    syms=h.get_section_by_name(".dynsym")
    print("HOOK_IMPORTS",json.dumps(sorted({s.name for s in syms.iter_symbols() if s.name and s["st_shndx"]=="SHN_UNDEF"})))
    print("HOOK_EXPORTS",json.dumps(sorted({s.name for s in syms.iter_symbols() if s.name and s["st_shndx"]!="SHN_UNDEF"})))
    for s in h.iter_sections():
        if s.name in (".init",".init_array",".fini_array"):
            print("HOOK_INIT_SECTION",s.name,hex(s["sh_addr"]),s["sh_size"])
    # Search only loaded executable-section constants. Overlapping ARM/Thumb
    # decodes are explicitly candidates, not proof of an actual call or ABI.
    code=h.get_section_by_name(".text"); base=int(code["sh_addr"]);raw=code.data()
    candidates=set()
    for mode,label in ((CS_MODE_ARM,"arm"),(CS_MODE_THUMB,"thumb")):
        md=Cs(CS_ARCH_ARM,mode);md.detail=True;md.skipdata=True
        recent={}
        for ins in md.disasm(raw,base):
            if not ins.id:recent.clear();continue
            ops=ins.operands
            if ins.mnemonic in ("blx","bx") and ops and ops[0].type==ARM_OP_REG:
                prev=recent.get(ops[0].reg)
                if prev and ins.address-prev[0]<=24 and lo<=prev[1]&~1<hi:
                    candidates.add((label,hex(prev[0]),hex(ins.address),hex(prev[1]),"indirect-branch-candidate"))
            if ins.mnemonic.startswith(("b","pop")):recent.clear()
            _,writes=ins.regs_access()
            prior=dict(recent)
            for reg in writes:recent.pop(reg,None)
            if ins.mnemonic=="movw" and len(ops)==2 and ops[1].type==ARM_OP_IMM:
                recent[ops[0].reg]=(ins.address,ops[1].imm)
            elif ins.mnemonic=="movt" and len(ops)==2 and ops[1].type==ARM_OP_IMM and ops[0].reg in prior:
                a,v=prior[ops[0].reg]
                recent[ops[0].reg]=(a,(v&65535)|(ops[1].imm<<16))
            elif ins.mnemonic=="ldr" and len(ops)==2 and ops[0].type==ARM_OP_REG and ops[1].type==ARM_OP_MEM and ops[1].mem.base==ARM_REG_PC and not ops[1].mem.index:
                pc=ins.address+8 if label=="arm" else (ins.address+4)&~3
                off=pc+ops[1].mem.disp-base
                if 0<=off<=len(raw)-4:recent[ops[0].reg]=(ins.address,struct.unpack_from("<I",raw,off)[0])
    print("DIRECT_LITERAL_CALL_CANDIDATES",json.dumps(sorted(candidates)))
    print("HOOK_MARKER_STRINGS",json.dumps(sorted({m.decode("ascii") for m in re.findall(rb"[ -~]{5,}",hook.read_bytes()) if re.search(rb"btstack|RFCOMM|BlueSDK|MU1102|MU1367|MU1440|4301|5703|btwcp|fingerprint",m,re.I) and len(m)<180})[:100]))
    print("STATIC_ONLY: candidates are not callable ABI evidence; no execution or install approval")
