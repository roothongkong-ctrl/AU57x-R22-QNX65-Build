"""Strict result classification of the actual three-way execution."""
import json,re,sys
from pathlib import Path
s=Path(sys.argv[1]).read_bytes().replace(b"\r",b"").decode(errors="replace")
markers=["R475_EXACT_ORIGINAL_BYTES_OK","R475_THREE_PROCESSES_STARTED","R475_BRIDGE_LISTENING","R475_PHONE_BRIDGE_CONNECTED_TEST_ONLY","R475_ORIGINAL_TRANSPORT_ENDPOINT_CONNECTED","R475_PHONE_BYTES_FORWARDED_TO_ORIGINAL","R475_ORIGINAL_BYTES_FORWARDED_TO_PHONE","R475_BIDIRECTIONAL_RAW_PATH_OBSERVED","R475_SUPERVISOR_COMPLETE"]
seen={k:k in s.splitlines() for k in markers}
seen["original_init_ok"]=bool(re.search(r"(?m)^R475_STOCK_TRANSPORT_INIT_RETURN rc=0$",s))
seen["original_rx"]=bool(re.search(r"(?m)^R475_STOCK_RX bytes=[1-9]\d*$",s))
seen["original_tx"]=bool(re.search(r"(?m)^R475_STOCK_TX bytes=[1-9]\d*$",s))
seen["supervisor_exit_zero"]=bool(re.search(r"(?m)^Process \d+ \(r475-supervisor\) exited status=0\.?$",s))
seen["phone_link"]=bool(re.search(r"(?mi)^\[phone-qemu\].*link.*(?:normal|=1)",s))
seen["phone_start"]=("[phone-qemu] CarPlayStartSession=1" in s.splitlines())
blocks=re.findall(r"R475_PRIVATE_LOG_BEGIN\n(.*?)\nR475_PRIVATE_LOG_END",s,re.S)
patterns={"library":r"(?i)(?:cannot|could not|unable to|failed to)\s+(?:load|find).{0,100}(?:\.so|library)","symbol":r"(?i)unresolved symbols?|undefined symbols?|symbol not found","i2c_acp":r"(?i)\b(?:i2c|acp|authentication)\b","driver":r"(?i)\b(?:driver|drvr|iap2)\b","transport":r"(?i)\btransport\b","device_unavailable":r"(?i)no such|not found|unavailable|does not exist|could not open|cannot open"}
counts={k:sum(len(re.findall(v,b)) for b in blocks) for k,v in patterns.items()}
# No private raw original logs or identifiers in published output.
result={"scope":"three processes actual original mm-ipod + new local bridge + independent synthetic phone, no physical RF/MFi","markers":seen,"original_log_categories":counts,"original_log_blocks":len(blocks),"raw_path_pass":all(seen[k] for k in markers+["original_init_ok","original_rx","original_tx","supervisor_exit_zero"]),"physical_auth_verified":False,"installable":False}
Path(sys.argv[2]).write_text(json.dumps(result,indent=2)+"\n")
print("R475_JOINT_RESULT",json.dumps(result,sort_keys=True))
# Only claim a raw transport boundary when both original callbacks and both directions were seen.
sys.exit(0 if result["raw_path_pass"] else 1)
