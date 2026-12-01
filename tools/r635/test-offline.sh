#!/bin/sh
set -eu
SCRIPT="$1"
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
set +e
sh "$SCRIPT" "$D" > "$D/first.log"
rc=$?
set -e
[ "$rc" -eq 20 ] || exit 1
for p in app/armle/usr/lib/libiap2client.so.1 app/eso/bin/apps/smartphone_integrator app/eso/bin/apps/dio_manager app/eso/lib/libairplay.so; do
 mkdir -p "$D/${p%/*}"; : > "$D/$p"
done
set +e
sh "$SCRIPT" "$D" > "$D/second.log"
rc=$?
set -e
[ "$rc" -eq 21 ] || exit 1
grep -q R635_STOP_AUTH_RECEIVER_NOT_VERIFIED "$D/second.log"
echo R635_OFFLINE_TEST_PASS
