#!/bin/sh
# Read-only research probe. No mounts, no writes, no restart.
# Run through a separately validated diagnostic mechanism; stdout only.
ROOT=${1:-}
printf '%s\n' 'K0384_READ_ONLY_BEGIN'
uname -a 2>/dev/null || :
for relative in /lsd/lsd.jxe /mnt/efs-system/lsd/lsd.jxe /lsd/images/HMIMediaD4/29997.png /mnt/efs-system/lsd/images/HMIMediaD4/29997.png /lsd/lsd.sh; do
    p="$ROOT$relative"
    printf 'PATH=%s\n' "$relative"
    if [ ! -f "$p" ]; then printf '%s\n' 'STATE=missing'; continue; fi
    if [ ! -r "$p" ]; then printf '%s\n' 'STATE=unreadable'; continue; fi
    n=$(wc -c < "$p" 2>/dev/null) || { printf '%s\n' 'STATE=read_failed'; continue; }
    printf 'SIZE=%s\n' "$n"
    if command -v od >/dev/null 2>&1; then
        h=$(dd if="$p" bs=8 count=1 2>/dev/null | od -An -tx1 | tr -d ' \n')
        printf 'MAGIC=%s\n' "$h"
        case "$h" in
          69776c79666d6270) printf '%s\n' 'FORMAT=wrapped';;
          504b0304*) printf '%s\n' 'FORMAT=zip';;
          89504e470d0a1a0a) printf '%s\n' 'FORMAT=png';;
          *) printf '%s\n' 'FORMAT=other';;
        esac
    else printf '%s\n' 'FORMAT=unknown_no_od'; fi
    if command -v sha256sum >/dev/null 2>&1; then sha256sum "$p"; elif command -v cksum >/dev/null 2>&1; then cksum "$p"; else printf '%s\n' 'HASH=unavailable'; fi
done
if [ -z "$ROOT" ]; then mount; df -k /mnt/efs-system /HBpersistence 2>/dev/null || :; fi
printf '%s\n' 'K0384_READ_ONLY_END'
