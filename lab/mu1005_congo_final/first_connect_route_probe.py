"""R393: exact target presence of newly identified MU0678 IAP RPC boundary.
Literal locations are candidates, never call or install a native function.
"""
import hashlib,json,pathlib,sys
root=pathlib.Path(sys.argv[1])
names={"iap","bluetooth","btstack","dio_manager","libasimmxconnectivity_bluetooth_iapproxy.so","libairplay.so","libiap2client.so.1","ipod-drvr-iap2.so"}
tokens=("CIapBTChannel","openiAPDevice","connectToiAPDevice","IapDeviceServices","/dev/ipod0","/dev/iapDevice","MDNS_DIRECTLINK_IFACE","SocketSetPacketReceiveInterface","SocketSetMulticastInterface","IsWiFiNetworkInterface","AirPlayReceiverSessionScreen_SetIFName","iAPSendMessage","/tmp/mvloaded","enableIap")
out=[]
for p in root.rglob("*"):
    if p.name not in names or not p.is_file() or p.is_symlink():
        continue
    b=p.read_bytes()
    if b[:4]!=b"\x7fELF":
        continue
    rows={}
    for t in tokens:
        off=[]; i=0
        while len(off)<32:
            n=b.find(t.encode(),i)
            if n<0: break
            off.append(hex(n)); i=n+len(t)
        if off: rows[t]=off
    out.append({"path":str(p.relative_to(root)),"sha256":hashlib.sha256(b).hexdigest(),"literals":rows})
print(json.dumps({"scope":"MU1005 exact app70, new MU0678 reference, no callsite or endpoint authority claimed","files":out,"not_found":sorted(names-{pathlib.Path(v["path"]).name for v in out}),"installable":False},indent=2))
if not any(pathlib.Path(v["path"]).name=="btstack" for v in out):raise SystemExit("Target app extraction not proven")
