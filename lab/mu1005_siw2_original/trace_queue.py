#!/usr/bin/env python3
"""Target the original SI FakeConnect job contour documented by LuKa.
Read only, no patch generation or authorization from static addresses."""
import io,json,re,struct,sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_usb_exit"))
import native_map as nm
PAT=re.compile(r"FakeConnect|si_connectDevice|enqueueJob|CMediaActiveObjectMediator|JobListener|ControllerInternalJob|CTraceCallback|ActiveObject",re.I)
nm.PAT=PAT
def audit(data):
    e=ELFFile(io.BytesIO(data))
    assert e.elfclass==32 and e.little_endian and e["e_machine"]=="EM_ARM"
    t=e.get_section_by_name(".text");base=int(t["sh_addr"]);code=t.data()
    end=base+len(code)
    segs=[(int(p["p_vaddr"]),int(p["p_vaddr"])+int(p["p_filesz"]),int(p["p_offset"])) for p in e.iter_segments() if p["p_type"]=="PT_LOAD"]
    def read(a,n):
        for lo,hi,o in segs:
            if lo<=a and a+n<=hi:return data[o+a-lo:o+a-lo+n]
        return None
    strings={}
    for lo,hi,o in segs:
        for m in re.finditer(rb"[ -~]{5,180}\x00",data[o:o+hi-lo]):
            s=m.group()[:-1].decode("ascii")
            if PAT.search(s):strings[lo+m.start()]=s
    md=Cs(CS_ARCH_ARM,CS_MODE_ARM)
    def window(a,b):
        return [{"va":hex(i.address),"op":i.mnemonic,"args":i.op_str} for i in md.disasm(code[max(0,a-base):min(len(code),b-base)],max(base,a))]
    refs=[];calls=[];slots=[]
    for off in range(0,len(code)-3,4):
        va=base+off;v=struct.unpack_from("<I",code,off)[0]
        # Original activation entry: include conditional BL and B thunks.
        if v&0x0e000000==0x0a000000 and v>>28!=15:
            rel=(v&0xffffff)<<2
            if rel&0x2000000:rel-=0x4000000
            if (va+8+rel)&0xffffffff==0x166a70:
                calls.append({"site":hex(va),"window":window(va-24,va+12)})
        # ARM PC-relative LDR followed by ADD reg,pc,reg (or reverse).
        if v&0x0f7f0000!=0x051f0000:continue
        rd=(v>>12)&15
        if rd==15:continue
        literal=va+8+(v&4095)*(1 if v&0x00800000 else -1)
        raw=read(literal,4)
        if raw is None:continue
        val=struct.unpack("<I",raw)[0]
        if val in strings:refs.append({"site":hex(va),"kind":"absolute_literal","str":strings[val],"target":hex(val),"window":window(va-12,va+24)})
        for j in range(1,13):
            k=off+4*j
            if k+4>len(code):break
            x=struct.unpack_from("<I",code,k)[0]
            if x&0x0e000000==0x0a000000:break
            # data-processing ADD register, no shift, PC + loaded register.
            if x&0x0fe00ff0==0x00800000:
                rn=(x>>16)&15;rm=x&15
                if (rn,rm) in ((15,rd),(rd,15)):
                    target=(base+k+8+val)&0xffffffff
                    if target in strings:refs.append({"site":hex(base+k),"kind":"pic_literal","str":strings[target],"target":hex(target),"window":window(va-12,base+k+24)})
                    break
            # Stop at a possible overwrite of the tracked register.
            if ((x>>12)&15)==rd and x&0x0c000000 in (0,0x04000000):break
    # Actual vtable/data references to the already-known activation thunk.
    # Do not claim a vtable merely from a matching word.
    for s in e.iter_sections():
        if not any(z in s.name for z in (".data",".rodata")):continue
        d=s.data();a=int(s["sh_addr"])
        for o in range(0,len(d)-3,4):
            v=struct.unpack_from("<I",d,o)[0]
            if v in (0x166a70,0x166b48,0x166b78):
                slots.append({"section":s.name,"site":hex(a+o),"target":hex(v),"neighbors":[hex(x) for x in struct.unpack_from("<"+"I"*((min(len(d),o+24)-max(0,o-16))//4),d,max(0,o-16))]})
    sym=nm.examine(data,"smartphone_integrator")
    return {"sha256":nm.sha(data),"donor_reference":"20c94f51: FakeConnect job alloc/mediator/virtual listener dispatch; no addresses copied",
            "symbol_candidates":sym["candidates"],"string_candidates":[{"va":hex(a),"text":s} for a,s in strings.items()],
            "string_references":refs,"activation_callers":calls,"data_pointer_candidates":slots,
            "runtime_verified":False,"installable":False}
if __name__=="__main__":
    r=audit(nm.get_original(Path(sys.argv[1]).resolve(strict=True),"smartphone_integrator"))
    Path(sys.argv[2]).write_text(json.dumps(r,indent=2)+"\n")
    for k in ("symbol_candidates","string_candidates","string_references","activation_callers","data_pointer_candidates"):
        print("R105349_QUEUE",k,json.dumps(r[k])[:90000])
    print("R105349_EXACT_ORIGINAL_QUEUE_CANDIDATES_ONLY")
