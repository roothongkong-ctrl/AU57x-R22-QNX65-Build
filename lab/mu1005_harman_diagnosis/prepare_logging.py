from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
def once(a,b):
 global s
 if s.count(a)!=1: raise ValueError("unexpected boot anchor "+a)
 s=s.replace(a,b,1)
once('    display_msg "@@QNXRUN-START@@"','''    /proc/boot/slogger &
    waitfor /dev/slog 5
    display_msg "@@QNXRUN-START@@"''')
once('\n$NAME\nEOF','\n[+raw +page_align perms=0555] slogger\n$NAME\nEOF')
once('export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/lib:$T/usr/lib','''
P=arm-unknown-nto-qnx6.5.0eabi
cp "$T/usr/sbin/slogger" /w/slogger
pending="slogger"
seen=" libc.so.3 libm.so.2 libsocket.so.3 "
while [ -n "$pending" ]; do
    next=""
    for exe in $pending; do
        for lib in $($P-readelf -d "/w/$exe" | sed -n "s/.*Shared library: \\\\[\\\\(.*\\\\)\\\\]/\\\\1/p"); do
            case "$seen" in *" $lib "*) continue;; esac
            case "$lib" in */*|..*) exit 1;; esac
            if [ ! -f "/w/$lib" ]; then
              cp "$T/lib/$lib" "/w/$lib" 2>/dev/null || cp "$T/usr/lib/$lib" "/w/$lib" || exit 1
              echo "[+raw +page_align perms=0555] $lib" >> /w/test.build
            fi
            seen="$seen$lib "
            next="$next $lib"
        done
    done
    pending="$next"
done
export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/lib:$T/usr/lib'''.strip())
p.write_text(s)
