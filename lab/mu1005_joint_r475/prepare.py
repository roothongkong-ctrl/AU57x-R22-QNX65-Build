"""Extend the already tested original boot harness with real loopback networking."""
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
def once(a,b):
    global s
    if s.count(a)!=1:raise ValueError("unexpected anchor "+a)
    s=s.replace(a,b)
once('    display_msg "@@QNXRUN-START@@"','''    /proc/boot/slogger &
    waitfor /dev/slog 5
    /proc/boot/random -t &
    waitfor /dev/random 5
    CACHE_NOP=1 /proc/boot/io-pkt-v4-hc -v -ptcpip &
    waitfor /dev/socket 15
    /proc/boot/ifconfig lo0 127.0.0.1 up
    display_msg "@@QNXRUN-START@@"''')
once('\n$NAME\nEOF','\n[+raw +page_align perms=0555] slogger\n[+raw +page_align perms=0555] random\n[+raw +page_align perms=0555] io-pkt-v4-hc\n[+raw +page_align perms=0555] ifconfig\n[type=link] /dev/urandom=/dev/random\n$NAME\nEOF')
once('export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/lib:$T/usr/lib','''
P=arm-unknown-nto-qnx6.5.0eabi
cp "$T/sbin/io-pkt-v4-hc" "$T/sbin/ifconfig" "$T/usr/sbin/random" "$T/usr/sbin/slogger" /w/
pending="io-pkt-v4-hc ifconfig random slogger"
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
once("if ! grep -q '@@QNXRUN-START@@' \"$LOG\"; then",'[ -z "${QEMU_KEEP_LOG:-}" ] || cp "$LOG" "$QEMU_KEEP_LOG"\n'+"if ! grep -q '@@QNXRUN-START@@' \"$LOG\"; then")
p.write_text(s)
