#!/bin/sh
# R635 read-only MU1005 OEM dependency gate. Never writes to vehicle.
set -u
ROOT="${1:-/mnt}"
missing=0
for item in "IAP2:app/armle/usr/lib/libiap2client.so.1" "SI:app/eso/bin/apps/smartphone_integrator" "DIO:app/eso/bin/apps/dio_manager" "AIRPLAY:app/eso/lib/libairplay.so"; do
  label=${item%%:*}; path=${item#*:}
  if [ -f "$ROOT/$path" ]; then echo "PASS $label"; else echo "STOP $label MISSING"; missing=1; fi
done
if [ "$missing" -ne 0 ]; then echo R635_STOP_MISSING_DEPENDENCY; exit 20; fi
echo R635_STOP_AUTH_RECEIVER_NOT_VERIFIED
exit 21
