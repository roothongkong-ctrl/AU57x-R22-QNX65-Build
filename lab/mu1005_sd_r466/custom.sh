#!/bin/sh
# Manual GEM/M.I.B. invocation only. No installation or hardware calls.
set -u
umask 077
SD=/net/mmx/fs/sda0
[ -d "$SD/mod/r466" ] || SD=/fs/sda0
P="$SD/mod/r466"
OUT="$SD/R466-result.txt"
L=/ramdisk/r466-observe
[ -d "$P" ] && [ -f "$P/bt-live-observe" ] && [ -f "$P/observe_stock.sh" ] || { echo PACKAGE_MISSING; exit 2; }
[ -f /eso/bin/apps/btstack ] || { echo MMX_REQUIRED; exit 2; }
[ ! -e "$OUT" ] || { echo RESULT_ALREADY_EXISTS; exit 2; }
(
 set -C
 {
  echo R466_READ_ONLY_BEGIN
  if command -v sha256sum >/dev/null 2>&1; then
   if ! (cd "$P" && sha256sum -c SHA256SUMS >/dev/null 2>&1); then
    echo PACKAGE_CHECKSUM_FAILED; exit 2
   fi
   echo PACKAGE_CHECKSUM_OK
  else
   echo PACKAGE_CHECKSUM_TOOL_UNAVAILABLE
  fi
  if ! mkdir "$L" 2>/dev/null; then echo RAM_DIRECTORY_UNAVAILABLE; exit 2; fi
  trap 'rm -f "$L/bt-live-observe"; rmdir "$L" 2>/dev/null || :' 0
  trap 'exit 2' 1 2 15
  if ! cp "$P/bt-live-observe" "$L/bt-live-observe" || ! chmod 700 "$L/bt-live-observe"; then
   echo RAM_STAGE_FAILED; exit 2
  fi
  if ! command -v pidin >/dev/null 2>&1; then echo PIDIN_UNAVAILABLE; exit 2; fi
  pids=$(pidin -p btstack ar 2>/dev/null | awk '$1 ~ /^[0-9]+$/ {if(!seen[$1]++)print $1}')
  set -- $pids
  if [ "$#" -eq 1 ]; then
   LD_PRELOAD= "$L/bt-live-observe" "$1" || echo BTSTACK_SNAPSHOT_UNAVAILABLE
  else
   echo BTSTACK_PID_NOT_UNIQUE
  fi
  sh "$P/observe_stock.sh" || echo STOCK_PROVIDER_OBSERVATION_UNAVAILABLE
  echo R466_READ_ONLY_END_NOT_INSTALL_AUTHORIZATION
 } > "$OUT"
)
rc=$?
echo "R466 result: $OUT (rc=$rc)"
exit "$rc"
