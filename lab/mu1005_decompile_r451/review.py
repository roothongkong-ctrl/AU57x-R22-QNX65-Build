"""Extract bounded evidence from completed R451 decompilations, without executing firmware."""
import re, sys
from pathlib import Path
root=Path(sys.argv[1]); mode=sys.argv[2]
# These addresses refer to actual R451 Ghidra image bases, not raw ELF offsets.
groups={
 "startup": {"donor":["00023770","00023a78","00023d34","00023c14","00023e24"],"stock":["0011e9b0","002365b8","00236b48"]},
 "rfcomm": {"donor":["0002bcac","00023c14","00029e9c"],"stock":["001e47cc","00278448","00279d44","0012b930"]},
 "mfi": {"donor":["00032ee4","00032d08","00034f2c","0002bcac"],"stock":[]}
}
for source, addresses in groups[mode].items():
    if not addresses: continue
    files=list(root.rglob(source+"-review.txt"))
    assert len(files)==1,(source,files)
    report=files[0].read_text()
    assert re.search(r"^DECOMPILED_FUNCTIONS [1-9]\d*$",report,re.M)
    chunks=re.split(r"(?m)^FUNCTION ",report)[1:]
    by_addr={c.split()[0]:c for c in chunks}
    for addr in addresses:
        assert addr in by_addr, (source,addr)
        block=by_addr[addr].splitlines()
        print(f"\n=== {mode} {source} {addr} ===")
        print(block[0])
        # Include enough local pseudocode for the next engineering review, no full dump.
        lines=[x for x in block[1:] if not x.startswith((" CALL "," CALLER ","DECOMPILED_FUNCTIONS "))]
        if any("DECOMPILE_UNAVAILABLE" in x for x in lines):
            print("DECOMPILATION_INCOMPLETE")
        print("\n".join(lines[:65]))
        print("CALLS", " | ".join(x.strip() for x in block if x.startswith((" CALL "," CALLER "))))
print("R452_EXISTING_REPORT_REVIEW",mode,"STATIC_ONLY")
