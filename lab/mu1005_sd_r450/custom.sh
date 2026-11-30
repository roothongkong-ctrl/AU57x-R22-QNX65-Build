#!/bin/sh
# Manual M.I.B. Run Custom Script only. Do not run as a boot script.
SD=/net/mmx/fs/sda0
OUT="$SD/R450-result.txt"
umask 077
if [ ! -d "$SD/mod/r450" ]; then
 echo "R450: SD1 package missing"
 exit 1
fi
# Preserve a previous result; reboot and rename it before another run.
if [ -e "$OUT" ]; then echo "R450: result exists; rename it before retry";exit 1;fi
if ! echo "R450 RECEIVER ONLY - START" > "$OUT"; then
 echo "R450: SD not writable"
 exit 1
fi
echo "R450: disconnect all phones, keep parked. Receiver-only trial."
L=/ramdisk/r450-launch
if ! mkdir "$L" >> "$OUT" 2>&1; then echo "R450: RAM unavailable or previous run; reboot" >> "$OUT";exit 2;fi
if ! cp "$SD/mod/r450/receiver-trial" "$L/receiver-trial" >> "$OUT" 2>&1; then echo "R450: copy failed" >> "$OUT";exit 2;fi
if ! chmod 700 "$L/receiver-trial" >> "$OUT" 2>&1; then echo "R450: chmod failed" >> "$OUT";exit 2;fi
LD_PRELOAD= "$L/receiver-trial" >> "$OUT" 2>&1
RC=$?
echo "R450 EXIT=$RC" >> "$OUT"
echo "R450 DONE; see SD1 R450-result.txt. Reboot before retry."
exit "$RC"
