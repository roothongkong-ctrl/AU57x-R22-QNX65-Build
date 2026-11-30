from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
def once(a,b):
    global s
    if s.count(a)!=1:raise ValueError("unexpected harness anchor")
    s=s.replace(a,b)
once('cp "$BIN" "$WORK/$NAME"','cp "$BIN" "$WORK/$NAME"\ncp "\${QNX_FIXED_MODULE:?}" "$WORK/fixed.so"'.replace("\\$","$"))
once('devc-serdebug\n$NAME\nEOF','devc-serdebug\n[+raw +page_align perms=0555] fixed.so\n$NAME\nEOF')
once("if ! grep -q '@@QNXRUN-START@@' \"$LOG\"; then",'[ -z "\${QEMU_KEEP_LOG:-}" ] || cp "$LOG" "$QEMU_KEEP_LOG"\n'.replace("\\$","$")+"if ! grep -q '@@QNXRUN-START@@' \"$LOG\"; then")
p.write_text(s)
