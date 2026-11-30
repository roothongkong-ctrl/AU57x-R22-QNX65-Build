"""Install unchanged public donor files at original paths in disposable IFS."""
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
def one(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
one('cp "${QNX_DONOR_LAB:?missing lab executable}" "$WORK/mu1005-donor-lab"\ncp "${QNX_DONOR_DIO_FIXTURE:?missing lab configuration}" "$WORK/dio_manager.json"', '\n'.join('cp "$QNX_OMONOB_STAGE/'+n+'" "$WORK/'+n+'"' for n in ('wcp_receiver','wireless-receiver-exec','libomonob-wireless-maps.so','libv75-transport.so')))
one('[+raw +page_align perms=0555] mu1005-donor-lab\n[perms=0444] dio_manager.json','\n'.join(('[+raw +page_align perms=0555] wcp_receiver','[type=dir] /mnt','[type=dir] /mnt/app','[type=dir] /mnt/app/carplaymaps','[+raw +page_align perms=0555] /mnt/app/carplaymaps/wireless-receiver-exec=wireless-receiver-exec','[+raw +page_align perms=0555] /mnt/app/carplaymaps/libomonob-wireless-maps.so=libomonob-wireless-maps.so','[+raw +page_align perms=0555] /mnt/app/carplaymaps/libv75-transport.so=libv75-transport.so')))
one('pending="io-pkt-v4-hc ifconfig slogger random mu1005-donor-lab"','pending="io-pkt-v4-hc ifconfig slogger random wcp_receiver wireless-receiver-exec libomonob-wireless-maps.so libv75-transport.so"')
one('seen=" libc.so.3 libm.so.2 libsocket.so.3 "','seen=" libc.so.3 libm.so.2 libsocket.so.3 libomonob-wireless-maps.so libv75-transport.so "')
# OEM kernel preparer uses an exact MKIFS_PATH anchor; preserve its variant.
one('export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/sbin:$T/lib:$T/usr/lib','export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/lib:$T/usr/lib')
p.write_text(s)
