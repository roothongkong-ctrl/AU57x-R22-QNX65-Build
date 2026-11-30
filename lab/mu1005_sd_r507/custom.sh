#!/bin/sh
# Dedicated parked SD, manual GEM/M.I.B custom.sh invocation. No install.
set -u
umask 077
LC_ALL=C; export LC_ALL
SD=/net/mmx/fs/sda0
[ -d "$SD/mod/r507" ] || SD=/fs/sda0
P="$SD/mod/r507"
OUT="$SD/R507-result.txt"
L=/ramdisk/r507-observe
[ -d "$P" ] && [ -f "$P/bt-live-observe" ] && [ -f "$P/snapshot.sh" ] && [ -f "$P/SHA256SUMS" ] || { echo PACKAGE_MISSING; exit 2; }
[ -f /eso/bin/apps/btstack ] || { echo MMX_REQUIRED; exit 2; }
[ ! -e "$OUT" ] || { echo RESULT_ALREADY_EXISTS; exit 2; }
(
 set -C
 {
  echo R507_READ_ONLY_BEGIN
  if ! command -v sha256sum >/dev/null 2>&1 || ! (cd "$P" && sha256sum -c SHA256SUMS >/dev/null 2>&1); then
   echo PACKAGE_CHECKSUM_NOT_VERIFIED; exit 2
  fi
  echo PACKAGE_CHECKSUM_OK
  if ! mkdir "$L" 2>/dev/null; then echo RAM_DIRECTORY_UNAVAILABLE; exit 2; fi
  trap 'rm -f "$L/bt-live-observe"; rmdir "$L" 2>/dev/null || :' 0
  trap 'exit 2' 1 2 15
  if ! cp "$P/bt-live-observe" "$L/bt-live-observe" || ! chmod 700 "$L/bt-live-observe"; then echo RAM_STAGE_FAILED; exit 2; fi
  if ! command -v pidin >/dev/null 2>&1; then echo PIDIN_UNAVAILABLE; exit 2; fi
  for sample in 0 5 10 20; do
   case "$sample" in 0) ;; 5|10) sleep 5;; 20) sleep 10;; esac
   printf 'R507_SAMPLE %s\n' "$sample"
   if [ "$sample" = 0 ] || [ "$sample" = 20 ]; then
    pids=$(pidin -p btstack ar 2>/dev/null | awk '$1 ~ /^[0-9]+$/ {if(!seen[$1]++)print $1}')
    set -- $pids
    if [ "$#" -eq 1 ]; then LD_PRELOAD= "$L/bt-live-observe" "$1" || echo BTSTACK_SNAPSHOT_UNAVAILABLE
    else echo BTSTACK_PID_NOT_UNIQUE; fi
   fi
   sh "$P/snapshot.sh" || echo SAMPLE_UNAVAILABLE
  done
  echo R507_READ_ONLY_END_NOT_INSTALL
 } > "$OUT" 2>&1
)
rc=$?
echo "R507 result: $OUT (rc=$rc)"
exit "$rc"
