"""Retain only exact library basenames on failure lines, no raw OEM logs."""
import json,re,sys
from pathlib import Path
data=Path(sys.argv[1]).read_text(errors="replace")
parts=re.findall(r"R469_PRIVATE_LOG_BEGIN\s*\n(.*?)\nR469_PRIVATE_LOG_END",data,re.S)
errors=[]
for block in parts:
    for line in block.splitlines():
        if re.search(r"(?i)fail|error|not found|cannot|could not|unable|unresolved|undefined",line):
            errors.extend(re.findall(r"(?<![A-Za-z0-9_.+-])(?:ipod-(?:acp|drvr|transport)-[A-Za-z0-9_-]+|lib[A-Za-z0-9_+-]+)\.so(?:\.\d+)*(?![A-Za-z0-9_.+-])",line))
out={"scope":"exact basenames on original error lines only","library_names":sorted(set(errors)),"stock_log_count":len(parts)}
Path(sys.argv[2]).write_text(json.dumps(out,indent=2)+"\n")
print("R471_STOCK_ERROR_NAMES",json.dumps(out,sort_keys=True))
