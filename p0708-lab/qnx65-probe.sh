#!/bin/ksh
# QNX 6.5 ARM guest only. RAM disk, no OEM data, no vehicle.
set -e
export PATH=/proc/boot:/bin:/usr/bin
export LD_LIBRARY_PATH=/proc/boot
for c in ksh cp cmp cat mv rm mkdir rmdir mount sync printf devb-ram; do
  command -v "$c" || exit 10
done
ksh -n /proc/boot/install.sh
ksh -n /proc/boot/restore.sh
echo QNX65_R5_SYNTAX_OK
devb-ram ram capacity=8192 blk cache=512k &
i=0
while [ ! -e /dev/hd0t77 ]; do
  sleep 1
  i=$((i+1))
  [ "$i" -lt 15 ] || exit 11
done
mount -t qnx4 /dev/hd0t77 /p0708ram
cd /p0708ram
mkdir backupA backupB stage
printf '%s\n' original > original
printf '%s\n' replacement > new
[ -f original ] && [ -s original ] && [ ! -L original ]
cp -p original backupA/original
cp original backupB/original
cmp -s original backupA/original
cmp -s original backupB/original
cp -p original stage/next
cat new > stage/next
cmp -s new stage/next
mv -f stage/next original
cmp -s original new
sync
cp -p backupA/original stage/next
mv -f stage/next original
cmp -s original backupB/original
rm -f backupA/original backupB/original
rmdir backupA backupB stage
sync
cd /
echo QNX65_R5_FILE_COMMANDS_OK
mount -ur /p0708ram
if (printf '%s\n' unexpected > /p0708ram/readonly-check); then
  echo QNX65_RAM_READONLY_FAILED
  exit 12
fi
mount -uw /p0708ram
printf '%s\n' writable > /p0708ram/write-check
rm -f /p0708ram/write-check
sync
echo QNX65_R5_RAM_REMOUNT_OK
echo QNX65_R5_PROBE_PASS
