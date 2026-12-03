#!/bin/sh
# SD1 only; read existing OEM logs. No configuration or service changes.
set -u
unset LD_PRELOAD
PATH=/proc/boot:/bin:/usr/bin:/usr/sbin:/sbin:/mnt/app/armle/bin:/mnt/app/armle/usr/bin:/mnt/app/armle/sbin:/mnt/app/armle/usr/sbin
export PATH
[ "$(uname -s 2>/dev/null)" = QNX ] || { echo 'STOP: QNX only'; exit 2; }
case "$0" in */*) D=${0%/*} ;; *) D=. ;; esac
D=$(cd "$D" && pwd) || exit 2
case "$D" in /fs/sda0/mod|/net/mmx/fs/sda0/mod) ;; *) echo 'STOP: use SD1'; exit 2;; esac
[ -f "${D%/mod}/AU57X_WCP_SESSION_V2" ] || { echo 'STOP: marker missing'; exit 2; }
if [ ! -d /mnt/app/eso/hmi/lsd ]; then
    if [ "${1:-}" != mmx ] && [ -d /net/mmx/mnt/app/eso/hmi/lsd ] && command -v on >/dev/null 2>&1; then
        exec on -f mmx /bin/sh "$D/custom.sh" mmx
    fi
    echo 'STOP: MMX runtime not confirmed'
    exit 3
fi
D=/fs/sda0/mod
[ -r "$D/wcp-session-worker.sh" ] &&
[ -f /fs/sda0/AU57X_WCP_SESSION_V2 ] || { echo 'STOP: incomplete SD1 package'; exit 3; }
. "$D/wcp-session-worker.sh"
wcp_capture /fs/sda0
