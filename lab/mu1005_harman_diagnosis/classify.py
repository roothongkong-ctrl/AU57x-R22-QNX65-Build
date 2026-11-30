"""Publish only bounded classification of private guest diagnostics."""
import json,re,sys
from pathlib import Path
data=Path(sys.argv[1]).read_text(errors="replace")
classes={
 "missing_library":r"(?i)(?:cannot|could not|unable to|failed to)\s+(?:load|find).{0,100}(?:\.so|library)|library.{0,80}(?:not found|cannot be found)",
 "undefined_symbol":r"(?i)unresolved symbols?|undefined symbols?|symbol not found",
 "acp_init_failure":r"(?i)(?:acp|authentication|i2c).{0,100}(?:fail|error|not found|no such|unavailable)|(?:fail|error).{0,100}(?:acp|authentication|i2c)",
 "driver_init_failure":r"(?i)(?:driver|drvr|iap2).{0,100}(?:init.{0,30}fail|failed to initialize|load.{0,30}fail)",
 "transport_init_failure":r"(?i)transport.{0,100}(?:init.{0,30}fail|not found|load.{0,30}fail)",
 "usage":r"(?i)usage:\s*(?:.*/)?mm-ipod",
}
out={k:len(re.findall(v,data)) for k,v in classes.items()}
out["scope"]="diagnostic matches only, not root cause confirmation"
out["module_init_observed"]=bool(re.search(r"(?m)^R468_STOCK_TRANSPORT_INIT_RETURN rc=0\s*$",data))
out["stock_log_present"]=bool(re.search(r"(?m)^R469_PRIVATE_LOG_END bytes=[1-9]\d*\s*$",data))
Path(sys.argv[2]).write_text(json.dumps(out,indent=2)+"\n")
print("R469_CLASSIFICATION",json.dumps(out))
