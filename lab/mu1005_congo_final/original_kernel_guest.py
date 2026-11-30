#!/usr/bin/env python3
"""Try the exact target microkernel and libc only in an isolated guest."""
import hashlib,sys
from pathlib import Path
p=Path(sys.argv[1]);boot=Path(sys.argv[2]);s=p.read_text()
pins={"procnto-smp-instr":"61b0eec5495af01b31597bb3a98938d70da5047a9783f91d02361582ed8cf3a5","libc.so.3":"23c9fd7e190bb13ccb23314b5f67697f29ce52ff0e483f487c33c473e6aea418"}
for n,h in pins.items():assert hashlib.sha256((boot/n).read_bytes()).hexdigest()==h,n
def one(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
one('cp "$BIN" "$WORK/$NAME"','cp "$BIN" "$WORK/$NAME"\ncp "$QNX_OEM_BOOT/procnto-smp-instr" "$WORK/oem-procnto"\ncp "$QNX_OEM_BOOT/libc.so.3" "$WORK/oem-libc"')
one('export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/lib:$T/usr/lib','cp /w/oem-procnto /w/procnto-smp\ncp /w/oem-libc /w/libc.so.3\nexport MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/lib:$T/usr/lib')
one('libc.so.3\nlibm.so.2','[+raw +page_align perms=0555] libc.so.3\nlibm.so.2')
p.write_text(s)
