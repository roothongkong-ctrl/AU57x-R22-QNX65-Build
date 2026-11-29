#!/usr/bin/env python3
"""Resolve the five missing Congo receiver fields with original callsites.
No binary patch, no executable injection, no guessed object offset.
"""
import hashlib,io,json,pathlib,re,struct,subprocess,sys,tarfile
from bisect import bisect_right
from collections import defaultdict
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
root,archive,prior,out=map(pathlib.Path,sys.argv[1:])
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"mu1005_first_link_matrix"))
from probe import Binary,prel_branch
old=json.loads(prior.read_text())
assert old["donor_commit"]=="223b42f90bf7c15fbbbef23259da36caa9bd4994"
def exact(name):
    h=old["pinned_inputs"][name]
    for f in root.rglob(name):
        if f.is_file() and f.resolve().is_relative_to(root):
            d=f.read_bytes()
            if hashlib.sha256(d).hexdigest()==h:return d
    raise ValueError("Exact original missing: "+name)
dio=Binary(exact("dio_manager"))
air=Binary(exact("libairplay.so"))
with tarfile.open(archive,"r:gz") as t:
    members=[m for m in t if m.isfile() and pathlib.PurePosixPath(m.name).name=="libwcpstart.so"]
    assert len(members)==1
    donor=t.extractfile(members[0]).read()
assert hashlib.sha256(donor).hexdigest()==old["pinned_inputs"]["libwcpstart.so"]
md=Cs(CS_ARCH_ARM,CS_MODE_ARM)
def demangle(b):
    all_names=sorted({s for ns in b.names.values() for s in ns}|set(b.plt.values()))
    lines=subprocess.check_output(["c++filt"],input="\n".join(all_names)+"\n",text=True).splitlines()
    return dict(zip(all_names,lines))
def exidx(b):
    sec=b.e.get_section_by_name(".ARM.exidx")
    if sec is None:return []
    result=set()
    data=sec.data();start=int(sec["sh_addr"])
    for off in range(0,len(data)-7,8):
        w=struct.unpack_from("<I",data,off)[0]&0x7fffffff
        if w&0x40000000:w-=0x80000000
        a=(start+off+w)&0xffffffff
        if b.va<=a<b.va+len(b.code):result.add(a)
    return sorted(result)
def addr_names(b):
    d=demangle(b)
    return {a:sorted(d.get(n,n) for n in ns) for a,ns in b.names.items()}
def build(b):
    names=addr_names(b)
    bounds=exidx(b)
    calls=defaultdict(list)
    for off in range(0,len(b.code)-3,4):
        a=b.va+off
        v=prel_branch(struct.unpack_from("<I",b.code,off)[0],a)
        if v is not None:calls[v].append(a)
    def owner(a):
        s=b.owner(a)
        if s:return {"basis":"symbol","entry":s["va"],"names":names.get(int(s["va"],16),[])}
        i=bisect_right(bounds,a)-1
        if i<0:return None
        x=bounds[i];z=bounds[i+1] if i+1<len(bounds) else b.va+len(b.code)
        return {"basis":"EHABI_RANGE_CANDIDATE","entry":hex(x),"end":hex(z),"names":names.get(x,[])}
    def ins(a,pre=24,post=20):
        lo=max(b.va,a-pre);hi=min(b.va+len(b.code),a+post)
        return [{"va":hex(i.address),"op":i.mnemonic,"args":i.op_str} for i in md.disasm(b.code[lo-b.va:hi-b.va],lo)]
    def target(a):
        return {"va":hex(a),"names":names.get(a,[]),"plt":b.plt.get(a),
                "direct_call_count":len(calls[a]),"callers":[{"site":hex(s),"owner":owner(s),"window":ins(s)} for s in calls[a][:32]]}
    def find(pattern):
        rx=re.compile(pattern,re.I)
        found={a for a,ns in names.items() if any(rx.search(n) for n in ns)}
        found|={a for a,n in b.plt.items() if rx.search(n)}
        return [target(a) for a in sorted(found)][:80]
    return names,calls,target,find,owner,ins
dn,dc,dt,df,do,di=build(dio)
an,ac,at,af,ao,ai=build(air)
# Match the actual producer already proven in R039/R321, not the QC
# private connect routine: the transport is different on MU1005.
iap2={"job_producer":dt(0x124990),"job_dispatch":dt(0x17a55c),"native_connect":dt(0x17a054),
      "config_accessor":dt(0x130bac),"iap2_import":df(r"^iap2_connect$"),
      "relation":"distinct original mm-ipod path; not drop-in replacement for QC iAP2Connect"}
# Look for different namespace/class spellings, then anchor stripped callers
# at real public imports and original startup timer references.
dio_names=df(r"(AirPlayMainThread|startAirPlay|startService|startServer|start.*Carplay|Carplay.*start|sessionStartupTimer|iAP2Connect)")
server=df(r"^AirPlayReceiverServer(Create|Control|SetProperty)$")
# SessionSetup's callers are the original request path candidates. Resolve
# function owner by symbol or EHABI only, no invented names.
setup={"public":at(0x24058),"alternate_symbols":af(r"(request.*setup|setup.*plist|process.*setup|sessionSetup)")}
timer=[]
for slot,rs in dio.reloc.items():
    for r in rs:
        if "sessionStartupTimerHandler" in (r["symbol"] or ""):
            timer.append({"slot":hex(slot),"reloc_type":r["type"],"symbol":r["symbol"],"symbol_va":hex(r["symbol_va"])})
# Original donor table has 5092 fields 0x5d838, 0x5d83c, 0x5d854,
# plus timer GOT 0x5d880. Preserve both exact known build layouts.
table={}
for build_name,fields in old["donor_build_table_word_locations"].items():
    rows={}
    for field,rec in fields.items():
        offs=rec["file_offsets"]
        if len(offs)!=1:continue
        off=int(offs[0],16)
        assert struct.unpack_from("<I",donor,off)[0]==int(rec["value"],16)
        rows[field]={"offset":hex(off),"value":rec["value"]}
    table[build_name]=rows
report={"scope":"exact donor table + original public imports + EHABI/direct callsite candidates; not runtime/ABI verification",
        "source_run":46282430080,"target":"MU1005","donor_table_verified_words":table,
        "original_startupTimer_relocations":timer,"dio_alternate_symbols":dio_names,
        "original_server_import_callers":server,"original_iap2_start_job":iap2,
        "original_request_setup":setup,"unresolved":["original receiver object layouts","exact donor field semantics","real wireless call ownership","MFi/USB exclusivity"],
        "installable":False,"runtime_verified":False}
out.write_text(json.dumps(report,indent=2)+"\n")
print("R105357_TIMER_RELOCATIONS",json.dumps(timer))
print("R105357_DIO_ALTERNATE_SYMBOLS",json.dumps([{"va":r["va"],"names":r["names"],"plt":r["plt"],"callers":r["direct_call_count"]} for r in dio_names]))
print("R105357_DIO_SERVER_CALLERS",json.dumps([{"va":r["va"],"plt":r["plt"],"sites":[{"site":s["site"],"owner":s["owner"]} for s in r["callers"]]} for r in server]))
print("R105357_REQUEST_SETUP_CALLERS",json.dumps([{"site":s["site"],"owner":s["owner"]} for s in setup["public"]["callers"]]))
print("R105357_IAP2_ORIGINAL_JOB_NOT_QC",json.dumps({k:v["direct_call_count"] for k,v in iap2.items() if isinstance(v,dict)}))
