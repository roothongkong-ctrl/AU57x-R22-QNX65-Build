from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
a=s.index("( printf '\\n'; sleep 4")
b=s.index("\nif ! grep -q '@@QNXRUN-START@@'",a)
s=s[:a]+'''python3 "$QNX_CONGO_BOOT_DRIVER" "$Q/u-boot.bin" "$WORK/fat" "$LOG" || true
[ -z "${QEMU_KEEP_LOG:-}" ] || cp "$LOG" "$QEMU_KEEP_LOG"
'''+s[b:]
p.write_text(s)
