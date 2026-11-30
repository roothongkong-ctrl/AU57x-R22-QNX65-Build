"""Static exact firmware interoperability review; never exports firmware bytes or pairing records."""
import hashlib,json,re,sys
from pathlib import Path
from collections import defaultdict
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"mu1005_first_link_matrix"))
from probe import Binary,prel_branch
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
from capstone.arm import ARM_OP_IMM
root=Path(sys.argv[1]).resolve(strict=True)
lane=sys.argv[2];out=Path(sys.argv[3])
pins={
 "ipod-drvr-iap2.so":"42fd984ebbdccd11595bd45909683829565147c8cbc8a482618d6dd8e564d3bf",
 "libairplay.so":"193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5",
 "smartphone_integrator":"2c61e7a17d5c77df2f97023284b948b66dc4052010acad74be9bfa63b339de0b",
 "dio_manager":"e40b5bf9df3f96221ac01bc0484e06493e6c58e60cca32d2547939ff1d56f63c",
 "mm-ipod":"4b87cd2d41ddcee2f38800feafe8b4b340e4f23e1d86c7e97af303522aa15d09"}
groups={"usb-driver":["ipod-drvr-iap2.so","mm-ipod"],"receiver":["libairplay.so"],"integrator":["smartphone_integrator","dio_manager"]}
markers=["CarPlayStartSession","CarPlayAvailability","WirelessCarPlay","WirelessCarPlayPairing","WirelessCarPlaySupported","SupportsWirelessCarPlay","TransportSupportsCarPlay","BluetoothTransportComponent","WiFiTransportComponent","USBDeviceTransportComponent","PairingIdentity","PairingIdentifier","PairingStore","PairingSave","PairingCopyIdentity","PairingSession","PairingSessionCreate","PairingSessionExchange","PairingSessionSetIdentity","WiFiConfiguration","AccessoryWiFiConfigurationInformation"]
pattern=re.compile(r"wireless|carplay|pairing|pair.?setup|pair.?verify|ident_info_tspusb|ident_info_(send|recv)msgs|wifi_acc_config|link_handle_iap2pkt",re.I)
def load(name):
 for p in root.rglob(name):
  if p.is_file() and p.resolve().is_relative_to(root):
   d=p.read_bytes()
   if hashlib.sha256(d).hexdigest()==pins[name]:return Binary(d)
 raise ValueError("missing pinned OEM "+name)
def binary(name):
 b=load(name)
 # Named functions and direct call edges only; no claim from indirect code.
 funcs=sorted(set(b.funcs));selected=[(v,n,s) for v,n,s in funcs if pattern.search(s) and n<=200000]
 md=Cs(CS_ARCH_ARM,CS_MODE_ARM);md.detail=True;md.skipdata=True
 edges=[];imms=[]
 import struct
 for v,n,s in selected:
  if not b.va<=v<v+n<=b.va+len(b.code) or v%4:continue
  code=b.code[v-b.va:v-b.va+n]
  for off in range(0,len(code)-3,4):
   target=prel_branch(struct.unpack_from("<I",code,off)[0],v+off)
   if target is None:continue
   labels=b.labels(target)
   if labels and any(pattern.search(x) for x in labels):
    edges.append({"caller":s,"site":hex(v+off),"target":hex(target),"callee":labels})
  # Immediate matches are leads only, not proof that the value is a message ID.
  if name=="ipod-drvr-iap2.so":
   for i in md.disasm(code,v):
    if i.id==0:continue
    for op in i.operands:
     if op.type==ARM_OP_IMM and op.imm in (0x4300,0x4301,0x5702,0x5703):
      imms.append({"function":s,"site":hex(i.address),"candidate":hex(op.imm),"instruction":i.mnemonic})
      break
 return {"sha256":pins[name],"named_functions":[{"name":s,"va":hex(v),"size":n} for v,n,s in selected],"direct_call_candidates":edges[:400],"immediate_candidates":imms[:200],"marker_presence":{m:m.encode() in b.d for m in markers},"scope":"symbol and direct-call leads only; no USB transition or persisted pairing proven"}
def config():
 # Report only relevant key identifiers, booleans, and filenames, never values
 # of passwords, device identity, or pairing state. Unrecognized values omitted.
 keypat=re.compile(r"\b(?:[A-Za-z0-9_.-]*(?:wireless.?carplay|carplay.?wireless|enableIap|wireless.?pair|pair.?over.?usb|usb.?pair|carplay.?pair|enableCarPlay|support.?carplay)[A-Za-z0-9_.-]*)\b",re.I)
 reports=[];inventory=set()
 for p in root.rglob("*"):
  if not p.is_file() or not p.resolve().is_relative_to(root):continue
  if p.name.startswith("ipod-transport-") and p.name.endswith(".so"):inventory.add(p.name)
  if p.suffix.lower() not in (".cfg",".ini",".json",".xml",".conf",".properties",".txt",".sh") or p.stat().st_size>2*1024*1024:continue
  if not re.search(r"iap|bluetooth|carplay|airplay|smartphone|connectivity|startup|launch|mm-ipod|dio",p.name,re.I):continue
  raw=p.read_bytes()
  if b"\0" in raw:continue
  hits=set()
  for line in raw.decode(errors="replace").splitlines():
   for m in keypat.finditer(line):
    tail=line[m.end():]
    value=re.match(r'["\s]*[:=]\s*["\s]*(true|false|0|1)\b',tail,re.I)
    hits.add((m.group(0),value.group(1).lower() if value else "not_boolean_or_unknown",line.lstrip().startswith(("#",";","//"))))
  if hits:reports.append({"path":str(p.relative_to(root)),"sha256":hashlib.sha256(raw).hexdigest(),"keys":[{"name":k,"boolean":v,"commented":c} for k,v,c in sorted(hits)]})
 return {"transport_modules":sorted(inventory),"config_key_candidates":reports,"scope":"static selected config files only; absence not proof unsupported; not live settings"}
result={"lane":lane,"target":"MHI2_CN_AU57x_K1006_2/MU1005","installable":False,"runtime_pairing_verified":False}
if lane=="configuration":result["evidence"]=config()
else:result["evidence"]={n:binary(n) for n in groups[lane]}
out.write_text(json.dumps(result,indent=2)+"\n")
print("R490_LANE_COMPLETE",lane,"STATIC_ONLY")
