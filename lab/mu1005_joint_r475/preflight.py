"""Syntax/shape check of transformed pinned harness before costly firmware staging."""
from pathlib import Path
import subprocess,sys
p=Path(sys.argv[1]);s=p.read_text()
subprocess.run(["sh","-n",str(p)],check=True)
a=s.index(' "$IMG" sh -c ')+len(' "$IMG" sh -c ')
b=s.index(' >"$WORK/mkifs.log"',a)
inner=s[a:b]
assert inner.startswith("'") and inner.endswith("'") and "'" not in inner[1:-1]
subprocess.run(["sh","-n"],input=inner[1:-1],text=True,check=True)
for token in ("export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/lib:$T/usr/lib","/proc/boot/slogger &","waitfor /dev/slog 5","/proc/boot/io-pkt-v4-hc","/proc/boot/ifconfig lo0 127.0.0.1 up","[type=link] /usr/lib/ipod-transport-btstream.so=/proc/boot/ipod-transport-btstream.so","[type=link] /usr/lib/ipod-acp-i2c.so=/proc/boot/ipod-acp-i2c.so","-M virt -m 512"):
    assert token in s,token
assert s.count("    display_msg \"@@QNXRUN-START@@\"")==1
print("R477_TRANSFORMED_OUTER_AND_INNER_SHELL_SYNTAX_PASS")
