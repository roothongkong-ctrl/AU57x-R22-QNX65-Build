#!/bin/sh
# Read-only OEM presence gate. Does not install wireless CarPlay.
set -u
ROOT="${1:-/mnt}"
fail=0
check() {
 label="$1"; path="$2"
 if [ -f "$ROOT$path" ]; then echo "PASS $label $path"
 else echo "STOP $label MISSING $path"; fail=1; fi
}
check IAP2_LIB /app/armle/usr/lib/libiap2client.so.1
check SI /app/eso/bin/apps/smartphone_integrator
check DIO /app/eso/bin/apps/dio_manager
check AIRPLAY /app/eso/lib/libairplay.so
if [ "$fail" -ne 0 ]; then echo R634_STOP_MISSING_OEM_DEPENDENCY; exit 20; fi
echo R634_OEM_FILES_PRESENT_NOT_AUTHENTICATION_PROOF
echo R634_STOP_NO_VERIFIED_MU1005_AUTH_RECEIVER_ENTRYPOINT
exit 21
