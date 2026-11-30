import json,sys
from pathlib import Path
p=Path(sys.argv[1])
lanes=["usb-driver","receiver","integrator","configuration"]
data={x:json.loads((p/(x+".json")).read_text()) for x in lanes}
assert all(x["lane"]==k and not x["runtime_pairing_verified"] for k,x in data.items())
r={"lanes":lanes,"static_review_complete":True,"usb_assisted_pairing_supported":"requires review of actual call chain and configuration; not proven by strings","runtime_verified":False,"installable":False}
(p/"summary.json").write_text(json.dumps(r,indent=2)+"\n")
print("R490_STATIC_AUDIT_COMPLETE",json.dumps(r))
