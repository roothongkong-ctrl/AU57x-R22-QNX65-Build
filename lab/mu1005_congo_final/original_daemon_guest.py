#!/usr/bin/env python3
"""Reuse known QNX network guest preparation; substitute only original files."""
from pathlib import Path
import sys,re
p=Path(sys.argv[1]);stage=Path(sys.argv[2]);name=sys.argv[3]
s=p.read_text()
assert name in ("wcpd","wcppaird")
def one(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
# Existing preparer already adds real QNX network manager and SDK libraries.
s=s.replace("mu1005-donor-lab",name)
one('cp "${QNX_DONOR_DIO_FIXTURE:?missing lab configuration}" "$WORK/dio_manager.json"','\n'.join('cp "${QNX_CONGO_STAGE:?}/'+f.name+'" "$WORK/'+f.name+'"' for f in sorted(stage.iterdir()) if f.name!=name))
one("[perms=0444] dio_manager.json","\n".join("[+raw +page_align perms=0555] "+f.name for f in sorted(stage.iterdir()) if f.name!=name))
# No external QEMU networking; actual guest loopback only.
one("-display none -serial stdio","-nic none -display none -serial stdio")
p.write_text(s)
