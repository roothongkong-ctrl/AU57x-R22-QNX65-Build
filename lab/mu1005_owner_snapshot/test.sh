#!/bin/sh
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT HUP INT TERM
cat > "$d/pidin" <<'EOF'
#!/bin/sh
if [ "$1" = ar ]; then
cat <<'DATA'
 PID Arguments
 10 /eso/bin/apps/btstack btstack 1
 11 ./bin/apps/smartphone_integrator
 12 /mnt/app/eso/bin/apps/dio_manager
 13 /mnt/app/armle/usr/sbin/mm-ipod -t usbdevice
 14 /bin/grep /eso/bin/apps/dio_manager
DATA
elif [ "$1" = -p ] && [ "$3" = fds ]; then
 case "$2" in
 12) printf '%s\n' '12 4 /dev/ipod0' '12 5 /dev/iapDevice-AA:BB:CC:DD:EE:FF' '12 6 /tmp/private-info';;
 13) printf '%s\n' '13 3 /dev/io-usb/otg_dev';;
 11) exit 1;;
 *) printf '%s\n' '10 2 /dev/null';;
 esac
else exit 1;fi
EOF
chmod +x "$d/pidin"
PATH="$d:$PATH" sh lab/mu1005_owner_snapshot/observe.sh > "$d/out"
grep -Fx 'OWNER_CANDIDATE 12 dio_manager' "$d/out"
grep -Fx 'OWNER_CANDIDATE 13 mm-ipod' "$d/out"
grep -Fx 'FD_PATH_CANDIDATE 12 dio_manager /dev/ipod0' "$d/out"
grep -Fx 'FD_PATH_CANDIDATE 12 dio_manager /dev/iapDevice-REDACTED' "$d/out"
grep -Fx 'FD_VIEW_UNAVAILABLE 11 smartphone_integrator' "$d/out"
grep -Fx 'R105324_OWNER_SNAPSHOT_END' "$d/out"
if grep -E 'AA:BB:CC|private-info|OWNER_CANDIDATE 14' "$d/out"; then exit 1; fi
printf '%s\n' 'R105324_READ_ONLY_SNAPSHOT_FILTER_PASS_FIXTURE_ONLY'
