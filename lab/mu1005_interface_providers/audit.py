#!/usr/bin/env python3
"""Exact original archive, read-only cross-module symbol links and direct ARM call sites.
No raw firmware, private data, or reconstructed instructions exported."""
import hashlib, io, json, re, struct, subprocess, sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from collections import defaultdict
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
root=Path(sys.argv[1]).resolve(strict=True)
out=Path(sys.argv[2]);out.mkdir(exist_ok=True)
pins={
"btstack":"51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566",
"bluetooth":"7d5ae31396f016f811e18a7255bf1311e0bfa471b2a3252a6f2eb4bd3ad04272",
"libasimmxconnectivity_bluetooth_iapproxy.so":"44883ed28e44a8f06b5308266510981e17b3ee59d737f73208cd76e11ffc1c80",
"dio_manager":"e40b5bf9df3f96221ac01bc0484e06493e6c58e60cca32d2547939ff1d56f63c",
"libairplay.so":"193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5",
"libiap2client.so.1":"065cdb1300a30e1068e04c30213b61e233197a95109181a37fbfef843fe369b5"}
lanes={
"bluetooth":re.compile(r"IapDeviceServices|BluetoothSmartphoneIntegration|CIapBTChannel|BluetoothiAP2Link|RF_OpenClientChannel|RF_RegisterServerChannel|BtJobQuerySdp|BtJobStartService",re.I),
"transport":re.compile(r"iap2_connect|iap2_disconnect|iap2_send|iap2_receive|transport_receive|transport_send_pkt|transport_init|transport_open|transport_close|BluetoothTransportComponent|ipod.transport|iap2transport",re.I),
"receiver":re.compile(r"AirPlayReceiverSessionSendCommand|AirPlayReceiverServer(Start|Create|Stop)|AirPlayReceiverSession(Start|Create)|APSMFiPlatform_(Initialize|Finalize|CopyCertificate|CreateSignature)|iAPSendMessage|AirPlayReceiverSessionScreen_SetIFName",re.I)}
rx=re.compile("|".join("(?:"+v.pattern+")" for v in lanes.values()),re.I)
def imm(w):
    n=w&255;s=((w>>8)&15)*2
    return ((n>>s)|(n<<(32-s)))&0xffffffff if s else n
def scan(p):
    try:
        with p.open("rb") as f:
            if f.read(4)!=b"\x7fELF":return None
            f.seek(0);e=ELFFile(f)
            if e.elfclass!=32 or not e.little_endian or e["e_machine"]!="EM_ARM":return None
            d=e.get_section_by_name(".dynsym")
            if d is None:return None
            syms=[]
            for s in d.iter_symbols():
                if not s.name or not rx.search(s.name):continue
                syms.append(dict(symbol=s.name,va=int(s["st_value"]),size=int(s["st_size"]),undefined=s["st_shndx"]=="SHN_UNDEF",bind=s["st_info"]["bind"],type=s["st_info"]["type"],visibility=s["st_other"]["visibility"]))
            if not syms and p.name not in pins:return None
            digest=hashlib.sha256(p.read_bytes()).hexdigest()
            dyn=e.get_section_by_name(".dynamic")
            needed=[t.needed for t in dyn.iter_tags() if t.entry.d_tag=="DT_NEEDED"] if dyn else []
            soname=[t.soname for t in dyn.iter_tags() if t.entry.d_tag=="DT_SONAME"] if dyn else []
            relocs=[]
            for sec in e.iter_sections():
                if not isinstance(sec,RelocationSection):continue
                st=e.get_section(sec["sh_link"])
                for r in sec.iter_relocations():
                    if not r["r_info_sym"]:continue
                    name=st.get_symbol(r["r_info_sym"]).name
                    if rx.search(name):
                        relocs.append(dict(symbol=name,va=int(r["r_offset"]),type=int(r["r_info_type"])))
            got={r["va"]:r["symbol"] for r in relocs if r["type"]==22}
            targets=defaultdict(set)
            for s in syms:
                if not s["undefined"] and s["type"]=="STT_FUNC" and s["va"] and not s["va"]&1:
                    targets[s["va"]].add(s["symbol"])
            plt=e.get_section_by_name(".plt")
            if plt:
                pd=plt.data();pv=int(plt["sh_addr"])
                for o in range(0,len(pd)-11,4):
                    a,b,c=struct.unpack_from("<III",pd,o)
                    if a&0xfffff000!=0xe28fc000 or b&0xfffff000!=0xe28cc000 or c&0xfffff000!=0xe5bcf000:continue
                    slot=(pv+o+8+imm(a)+imm(b)+(c&4095))&0xffffffff
                    if slot in got:targets[pv+o].add(got[slot])
            calls=[]
            if targets:
                sec=e.get_section_by_name(".text")
                if sec:
                    b=sec.data();v=int(sec["sh_addr"])
                    for off in range(0,len(b)-3,4):
                        w=struct.unpack_from("<I",b,off)[0]
                        if w&0x0f000000!=0x0b000000 or w>>28==15:continue
                        delta=(w&0xffffff)<<2
                        if delta&0x2000000:delta-=0x4000000
                        dest=(v+off+8+delta)&0xffffffff
                        if dest in targets:
                            calls.append(dict(site=hex(v+off),target=hex(dest),symbols=sorted(targets[dest])))
            return dict(path=str(p.relative_to(root)),basename=p.name,sha256=digest,needed=needed,soname=soname,symbols=syms,relocations=relocs,direct_arm_candidates=calls)
    except (OSError,ValueError,IndexError,KeyError,struct.error) as ex:
        return dict(path=str(p.relative_to(root)),parse_error=type(ex).__name__)
paths=[p for p in root.rglob("*") if p.is_file() and not p.is_symlink()]
with ThreadPoolExecutor(max_workers=12) as pool:
    rows=[r for r in pool.map(scan,paths) if r]
errors=[r for r in rows if "parse_error" in r]
rows=[r for r in rows if "sha256" in r]
matched={n:any(r["basename"]==n and r["sha256"]==sha for r in rows) for n,sha in pins.items()}
if not all(matched[n] for n in ("btstack","bluetooth","dio_manager","libairplay.so")):
    raise SystemExit("PINNED_BASE_FILES_NOT_CONFIRMED "+str(matched))
exports=defaultdict(list)
for r in rows:
    for s in r["symbols"]:
        if not s["undefined"] and s["bind"] in ("STB_GLOBAL","STB_WEAK") and s["visibility"] in ("STV_DEFAULT","STV_PROTECTED"):
            exports[s["symbol"]].append(r)
def report(lane,pattern):
    modules=[];edges=[]
    for r in rows:
        symbols=[s for s in r["symbols"] if pattern.search(s["symbol"])]
        if not symbols:continue
        modules.append(dict(path=r["path"],sha256=r["sha256"],needed=r["needed"],symbols=symbols,relocations=[x for x in r["relocations"] if pattern.search(x["symbol"])],direct_arm_candidates=[x for x in r["direct_arm_candidates"] if any(pattern.search(s) for s in x["symbols"])]))
        for s in symbols:
            if not s["undefined"]:continue
            for p in exports.get(s["symbol"],[]):
                if p is r:continue
                edges.append(dict(importer=r["path"],provider=p["path"],symbol=s["symbol"],direct_needed_match=bool(set(r["needed"])&{p["basename"],*p["soname"]})))
    result=dict(lane=lane,pinned_files=matched,modules=modules,exact_symbol_candidate_edges=edges,parse_errors=errors,scope="Static symbol, relocation and direct ARM branch evidence; not a live binding, service registration, or genuine authentication. Thumb, indirect and stripped callbacks not covered.",runtime_verified=False,installable=False)
    (out/(lane+"-interface.json")).write_text(json.dumps(result,indent=2)+"\n")
    print(lane,"MODULES",len(modules),"EDGES",len(edges),"DIRECT_CALL_CANDIDATES",sum(len(m["direct_arm_candidates"]) for m in modules),flush=True)
with ThreadPoolExecutor(max_workers=3) as pool:
    list(pool.map(lambda item:report(*item),lanes.items()))
print("R499_PINNED_FILES",json.dumps(matched),flush=True)
