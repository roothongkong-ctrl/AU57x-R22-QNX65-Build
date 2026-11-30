"""Accept only actual retained guest output with clean child exit.
Never infer a successful original authentication or I2C transfer."""
import json,re,sys
from pathlib import Path
lines=Path(sys.argv[1]).read_bytes().replace(b"\r",b"").decode(errors="replace").splitlines()
required=["R482_VIRTUAL_DEVICE_READY","R482_VIRTUAL_TEST_COMMAND_OK","R482_NATIVE_COMMAND_REJECTED","R485_DEVCTL_RESULT ping=0 unsupported=48","R482_QNX_VIRTUAL_DEVICE_CONTRACT_PASS"]
for marker in required:
    if lines.count(marker)!=1: raise SystemExit("missing/ambiguous runtime marker: "+marker)
if not any(re.fullmatch(r"Process \d+ \(r482-vdev\) exited status=0\.?",x) for x in lines):
    raise SystemExit("no actual zero exit")
print(json.dumps({"retained_run":46485640721,"artifact":15410396212,"virtual_device_contract":True,"actual_authentication":False,"installable":False}))
