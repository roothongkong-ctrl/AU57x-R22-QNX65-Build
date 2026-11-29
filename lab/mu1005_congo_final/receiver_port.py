#!/usr/bin/env python3
"""Exact Congo 1.0 donor reuse decision for MU1005.
No execution, binary modification, guard bypass, SDK substitute or secret output.
"""
import collections,hashlib,json,pathlib,re,struct,subprocess,sys,tarfile,tempfile
archive,original,out=map(pathlib.Path,sys.argv[1:])
H={
"dio_manager":"e40b5bf9df3f96221ac01bc0484e06493e6c58e60cca32d2547939ff1d56f63c",
"libairplay.so":"193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5",
"wcpd":"c02192fa89ec193bae4d5b6c5075d6918abf3d7c5a15afc7f43bd5ce5011ac98",
"wcppaird":"9fba9efeac89dee3357c400a540cb77df7b3c05187691ab02590688cb48ed406",
"libwcpstart.so":"f3615330bfe433f46248381a9b73ab4358eddeba918cbe8a4dec23b40e9979f6"}
# The hashes are exact previous R87 archive results; all five inputs must match.
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def elf(p):
    try:
        with p.open("rb") as f:b=f.read(20)
        return b[:6]==b"\x7fELF\x01\x01" and b[18:20]==b"\x28\x00"
    except OSError:return False
def readelf(p,*args):
    return subprocess.check_output(["readelf",*args,str(p)],text=True,stderr=subprocess.DEVNULL)
def symbols(p,dyn=True,demangle=False):
    args=["--dyn-syms" if dyn else "-s","-W"]
    if demangle:args.append("--demangle")
    rows=[]
    for l in readelf(p,*args).splitlines():
        a=l.split(None,7)
        if len(a)!=8 or not re.fullmatch(r"\d+:",a[0]):continue
        name=re.sub(r" \(\d+\)$","",a[7])
        if not name:continue
        rows.append((int(a[1],16),a[3],a[4],a[5],a[6],name))
    return rows
def dyn(p):
    s=readelf(p,"-dW")
    return {"needed":re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",s),
            "soname":re.findall(r"\(SONAME\).*?\[([^\]]+)\]",s),
            "search_paths":re.findall(r"\((?:RPATH|RUNPATH)\).*?\[([^\]]+)\]",s)}
def exports(p):
    names=set()
    for _,_,bind,vis,ndx,n in symbols(p):
        if ndx=="UND" or bind not in ("GLOBAL","WEAK") or vis not in ("DEFAULT","PROTECTED"):continue
        names.add(n.replace("@@","@"))
        if "@@" in n:names.add(n.split("@@",1)[0])
    return names
def imports(p):
    return {n.replace("@@","@") for _,_,bind,_,ndx,n in symbols(p) if ndx=="UND" and bind=="GLOBAL"}
def exact(root,name):
    hits=[p for p in root.rglob(name) if p.is_file() and elf(p) and sha(p)==H[name]]
    if not hits:raise SystemExit("Exact original missing: "+name)
    return hits[0]
# Compare only receiver offsets author names in technical reference section 14.
# Symbol and relocation names are candidates, never inferred object layout or ABI.
targets={
"startService":"CDSICarplayImpl::startService",
"startAirPlay":"CDIOManager::onEvent_startAirPlay",
"airplay_thread_ctor":"CAirPlayMainThread::CAirPlayMainThread",
"startupTimer":"CDIOManager::s_sessionStartupTimerHandler",
"iap2Connect":"CDIOManager::iAP2Connect",
"serverCreate":"AirPlayReceiverServerCreate",
"sessionSetup":"AirPlayReceiverSessionSetup",
"sessionStart":"AirPlayReceiverSessionStart",
"sessionTearDown":"AirPlayReceiverSessionTearDown",
"modeState":"AirPlayReceiverSessionMakeModeStateFromDictionary",
"audioProperty":"_AudioStreamSetProperty",
"requestSetup":"_requestProcessSetupPlist"}
donor_addresses={
"3638":{"startService":0x15D658,"startAirPlay":0x150018,"airplay_thread_ctor":0x14D3EC,"startupTimer_GOT":0x1937a0,"serverCreate_PLT":0x111660,"sessionSetup":0x26D48,"sessionStart":0x24DF0,"sessionTearDown":0x265B0,"modeState":0x22EE4,"audioProperty":0x4A0C0},
"5092":{"startAirPlay":0x15AF40,"airplay_thread_ctor":0x158B10,"startupTimer_GOT":0x1A6BE8,"iap2Connect":0x155560,"sessionStart":0x25278,"sessionTearDown":0x26B60}}
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp)
    donor={}
    with tarfile.open(archive,"r:gz") as t:
        for m in t:
            if not m.isfile() or not 0<m.size<12_000_000:continue
            n=pathlib.PurePosixPath(m.name).name
            # No arbitrary archive extraction. Only bounded individual ELF bytes.
            f=t.extractfile(m)
            data=f.read()
            if data[:6]!=b"\x7fELF\x01\x01" or data[18:20]!=b"\x28\x00":continue
            q=root/(str(len(donor))+"-"+n);q.write_bytes(data)
            if n in donor:
                if sha(donor[n])!=sha(q):raise SystemExit("Ambiguous donor ELF "+n)
                q.unlink()
            else:donor[n]=q
    for n in ("wcpd","wcppaird","libwcpstart.so"):
        if n not in donor or sha(donor[n])!=H[n]:raise SystemExit("Donor mismatch: "+n)
    dio=exact(original,"dio_manager");air=exact(original,"libairplay.so")
    stock=collections.defaultdict(list)
    # Existing extracted app70 only; absence here is not absence on the vehicle.
    for q in original.rglob("*"):
        if not q.is_file() or not (".so" in q.name or q.name in ("dio_manager","mm-ipod")):continue
        if elf(q):stock[q.name].append(q)
    def provider(n):
        if n in donor:return donor[n],"donor"
        hits=stock.get(n,[])
        by_hash={sha(q):q for q in hits}
        if len(by_hash)==1:return next(iter(by_hash.values())),"original_app70"
        return None,"ambiguous_original" if hits else "not_in_app70_or_donor"
    def closure(n):
        found={};missing={};exports_all=set();imported=set();todo=[n]
        while todo:
            dep=todo.pop()
            if dep in found or dep in missing:continue
            q,origin=provider(dep)
            if q is None:missing[dep]=origin;continue
            d=dyn(q)
            found[dep]={"origin":origin,"sha256":sha(q),**d}
            exports_all.update(exports(q))
            imported.update(imports(q))
            todo.extend(d["needed"])
        return {"components":found,"unresolved_libraries":missing,
                "unresolved_required_imports":sorted(imported-exports_all),
                "status":"static_candidate_only" if not missing and not imported-exports_all else "dependency_evidence_incomplete"}
    receiver_map={}
    for label,needle in targets.items():
        results=[]
        for q in (dio,air):
            for va,typ,bind,vis,ndx,n in symbols(q,False,True):
                if ndx=="UND" or typ!="FUNC" or not va:continue
                if needle not in n:continue
                results.append({"file":q.name,"va":hex(va),"name":n})
        results=list({(r["file"],r["va"],r["name"]):r for r in results}.values())
        receiver_map[label]={"name":needle,"matches":results,"status":"symbol_candidate" if results else "needs_original_callsite"}
    # Locate exact documented donor table words, not nearest guessed address.
    # Non-unique hits and no hits remain unresolved; do not write any donor code.
    blob=donor["libwcpstart.so"].read_bytes()
    locations={}
    for build,addrs in donor_addresses.items():
        locations[build]={}
        for label,va in addrs.items():
            pattern=struct.pack("<I",va)
            hits=[hex(m.start()) for m in re.finditer(re.escape(pattern),blob)]
            locations[build][label]={"value":hex(va),"file_offsets":hits}
    # Source-specific transport distinction: stock symbol imports, not assumption.
    dio_import=sorted(n for n in imports(dio) if "iap2" in n.lower())
    report={"scope":"exact donor reuse / original app70 static evidence only","installable":False,
            "target":"MU1005","donor_commit":"223b42f90bf7c15fbbbef23259da36caa9bd4994",
            "pinned_inputs":{n:H[n] for n in ("dio_manager","libairplay.so","wcpd","wcppaird","libwcpstart.so")},
            "unmodified_daemon_dependency_closure":{n:closure(n) for n in ("wcpd","wcppaird")},
            "receiver_dependency_closure":closure("libwcpstart.so"),
            "receiver_address_candidates":receiver_map,"donor_build_table_word_locations":locations,
            "original_dio_iap2_imports":dio_import,
            "not_proven":["actual loader search order","struct offsets","calling convention/lifecycle","MFi and USB exclusivity","phone session"],
            "decision":"Do not modify donor addresses or run binaries until relevant ABI is confirmed. Reuse exact original daemon binaries where dependency and runtime compatibility permit."}
    out.write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps({"daemons":{k:{"status":v["status"],"missing":v["unresolved_libraries"],"imports_missing":len(v["unresolved_required_imports"])} for k,v in report["unmodified_daemon_dependency_closure"].items()},"receiver_symbols":{k:len(v["matches"]) for k,v in receiver_map.items()},"scope":"STATIC_ONLY"},indent=2))
