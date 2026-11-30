"""Keep the self-test launcher and raw server as separate guest image files."""
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
def once(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
once('cp "$BIN" "$WORK/$NAME"','cp "$BIN" "$WORK/$NAME"\ncp "$BIN" "$WORK/r485-vserver"')
once('devc-serdebug\n$NAME\nEOF','devc-serdebug\n[+raw +page_align perms=0555] r485-vserver\n$NAME\nEOF')
p.write_text(s)
