from pathlib import Path
import re,sys
p=Path(sys.argv[1]);s=p.read_text()
a="\n$NAME\nEOF"
assert s.count(a)==1
links=[]
for n in Path(sys.argv[2]).read_text().splitlines():
    assert re.fullmatch(r"/(?:[A-Za-z0-9_.+-]+/)*ipod-acp-i2c\.so",n) and ".." not in n.split("/")
    links.append("[type=link] "+n+"=/proc/boot/ipod-acp-i2c.so")
p.write_text(s.replace(a,"\n"+"\n".join(links)+a))
