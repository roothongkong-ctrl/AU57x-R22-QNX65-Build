from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
a="\n$NAME\nEOF"
assert s.count(a)==1
s=s.replace(a,"\n[type=link] /usr/lib/ipod-transport-btstream.so=/proc/boot/ipod-transport-btstream.so"+a)
p.write_text(s)
