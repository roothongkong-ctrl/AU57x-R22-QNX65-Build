#!/bin/sh
set -eu
SCRIPT="$1"
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
set +e
sh "$SCRIPT" "$D" > "$D/empty.log"
rc=$?
set -e
[ "$rc" -eq 20 ]
grep -q R634_STOP_MISSING_OEM_DEPENDENCY "$D/empty.log"
for p in app/armle/usr/lib/libiap2client.so.1 app/eso/bin/apps/smartphone_integrator app/eso/bin/apps/dio_manager app/eso/lib/libairplay.so; do
 mkdir -p "$D/$(dirname "$p")"; : > "$D/$p"
done
set +e
sh "$SCRIPT" "$D" > "$D/present.log"
rc=$?
set -e
[ "$rc" -eq 21 ]
grep -q R634_STOP_NO_VERIFIED_MU1005_AUTH_RECEIVER_ENTRYPOINT "$D/present.log"
echo "R634 PASS: both fail-closed scenarios"
