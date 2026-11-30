#!/bin/sh
# Candidate for the already pinned OEM launcher executable field.
# Deployment and exact library manifest must be validated in step 4.
# Without the installed activation marker or both libraries, run OEM alone.
root=/mnt/app/eso/lib/mu1005-wcp
if [ -f "$root/enabled" ] && [ -r "$root/libmu1005_bt_runtime_review.so" ] && [ -r "$root/libmu1005_congo_first_start_review.so" ]; then
    AU57X_R92_PROBE=1
    AU57X_MU1005_AUTO_START=1
    LD_LIBRARY_PATH="$root${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    LD_PRELOAD="$root/libmu1005_congo_first_start_review.so${LD_PRELOAD:+:$LD_PRELOAD}"
    export AU57X_R92_PROBE AU57X_MU1005_AUTO_START LD_LIBRARY_PATH LD_PRELOAD
fi
exec /eso/bin/apps/btstack "$@"
