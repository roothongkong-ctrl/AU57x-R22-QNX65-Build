"""Four-process diagnostic: explicit virtual bus rejection, never auth acceptance."""
import json,re,sys
from pathlib import Path
s=Path(sys.argv[1]).read_bytes().replace(b"\r",b"").decode(errors="replace")
lines=s.splitlines()
a=s.find("R482_OEM_WINDOW_BEGIN\n")
b=s.find("R475_SUPERVISOR_COMPLETE\n",a)
window=s[a:b] if a>=0 and b>a else ""
result={
 "scope":"QNX ARM original driver with separate virtual test endpoint; no MFi emulation",
 "virtual_ready":"R482_VIRTUAL_DEVICE_READY" in lines,
 "fixture_command_ok":"R482_VIRTUAL_TEST_COMMAND_OK" in lines,
 "four_processes":"R482_FOUR_PROCESSES_STARTED" in lines,
 "original_bytes_ok":"R475_EXACT_ORIGINAL_BYTES_OK" in lines,
 "phone_bridge":"R475_PHONE_BRIDGE_CONNECTED_TEST_ONLY" in lines,
 "original_native_command_rejected":"R482_NATIVE_COMMAND_REJECTED" in window.splitlines(),
 "original_transport_initialized":bool(re.search(r"(?m)^R475_STOCK_TRANSPORT_INIT_RETURN rc=0$",s)),
 "original_transport_rx":bool(re.search(r"(?m)^R475_STOCK_RX bytes=[1-9]\d*$",s)),
 "original_transport_tx":bool(re.search(r"(?m)^R475_STOCK_TX bytes=[1-9]\d*$",s)),
 "supervisor_exit_zero":bool(re.search(r"(?m)^Process \d+ \(r482-supervisor\) exited status=0\.?$",s)),
 "physical_auth_verified":False,"installable":False}
result["diagnostic_pass"]=all(result[k] for k in ("virtual_ready","fixture_command_ok","four_processes","original_bytes_ok","phone_bridge","original_native_command_rejected","supervisor_exit_zero")) and not result["original_transport_initialized"]
Path(sys.argv[2]).write_text(json.dumps(result,indent=2)+"\n")
print("R482_FOUR_WAY_DIAGNOSTIC",json.dumps(result,sort_keys=True))
sys.exit(0 if result["diagnostic_pass"] else 1)
