#!/bin/ksh
# CCNN R5 image-only trial. No JXE edits or HMI process control.
MODE=install
SD=${1:-${SDPATH:-}}
case "$SD" in /mnt/sdcard*|/fs/sd*) ;; *) exit 1;; esac
case "$SD" in *..*) exit 1;; esac
cd "$SD" || exit 1
exec >> "$SD/test.log" 2>&1
printf '\n=== CCNN P0708 R5 %s ===\n' "$MODE"
ROOT=/mnt/efs-system
PERSIST=/mnt/efs-persist
I="$PERSIST/CCNN-P0708-R4"
B="$SD/P0708-backup-R4"
F="$ROOT/lsd/images/HMISystemD4/8088.png"
LIVE=/lsd/images/HMISystemD4/8088.png
NEW="$SD/skin/8088.png"
TMP="$F.ccnn-r5-stage"
LOCK=/tmp/CCNN-P0708-R4.lock
WR=0
PW=0
LOCKED=0
match() { cmp -s "$1" "$2"; }
regular() { [ -f "$1" ] && [ ! -L "$1" ] && [ -s "$1" ]; }
exists() { [ -e "$1" ] || [ -L "$1" ]; }
valid() { [ -d "$1" ] && [ ! -L "$1" ] && regular "$1/READY" && regular "$1/8088.png"; }
close_flash() { sync && mount -ur "$ROOT" || return 1; WR=0; }
cleanup() {
  if [ "$WR" = 1 ]; then close_flash || echo 'WARN: system remount failed'; fi
  if [ "$PW" = 1 ]; then sync && mount -ur "$PERSIST" || echo 'WARN: persist remount failed'; fi
  if [ "$LOCKED" = 1 ]; then rmdir "$LOCK" || echo 'WARN: lock cleanup failed'; fi
}
stop() { echo "STOP: $*"; exit 1; }
for c in cp cmp cat mv rm mkdir rmdir mount sync; do command -v "$c" >/dev/null 2>&1 || stop "Missing command: $c"; done
mkdir "$LOCK" || stop 'Another run or stale lock; no writes'
LOCKED=1
trap cleanup 0
if [ "$MODE" = install ]; then
  regular "$F" && [ -f "$LIVE" ] && match "$F" "$LIVE" || stop 'Expected 8088.png or runtime alias not available'
fi

choose_backup() {
  SRC=
  if valid "$I"; then SRC="$I"; fi
  if valid "$B"; then
    if [ -n "$SRC" ]; then match "$I/8088.png" "$B/8088.png" || return 1; else SRC="$B"; fi
  fi
  [ -n "$SRC" ]
}
backup_sd() {
  mkdir "$B" && cp "$F" "$B/8088.png" && match "$F" "$B/8088.png" && sync && echo READY > "$B/READY" && sync && valid "$B"
}
backup_internal() {
  [ -d "$PERSIST" ] || return 1
  if ! mkdir "$I"; then
    ! exists "$I" || return 1
    mount -uw "$PERSIST" || return 1
    PW=1
    mkdir "$I" || return 1
  fi
  cp -p "$F" "$I/8088.png" && match "$F" "$I/8088.png" && sync && echo READY > "$I/READY" && sync && valid "$I"
}
open_flash() { mount -uw "$ROOT" || return 1; WR=1; }
# Copy original metadata into temporary file; never truncate the live file.
stage() {
  ! exists "$TMP" && regular "$1" || return 1
  if regular "$F"; then cp -p "$F" "$TMP" || return 1; else cp -p "$1" "$TMP" || return 1; fi
  cat "$1" > "$TMP" && match "$1" "$TMP" && sync
}
replace() { mv -f "$TMP" "$F" && match "$1" "$F" && match "$1" "$LIVE" && sync; }
rollback() {
  echo "WRITE_FAILED: $*"
  rm -f "$TMP" || stop 'ROLLBACK_FAILED: stage cleanup'
  if ! match "$SRC/8088.png" "$F"; then
    stage "$SRC/8088.png" && replace "$SRC/8088.png" || stop 'ROLLBACK_FAILED: use restore SD'
  fi
  match "$SRC/8088.png" "$LIVE" && close_flash || stop 'ROLLBACK_FAILED: readback/remount; inspect log'
  echo 'ROLLBACK_OK: original picture restored'
  exit 1
}
if [ "$MODE" = install ]; then
  ! exists "$TMP" || stop 'Interrupted stage; use restore SD first'
  regular "$NEW" || stop 'Replacement picture missing'
  if exists "$I" || exists "$B"; then
    valid "$I" && valid "$B" && choose_backup || stop 'Incomplete or conflicting backups; preserve them'
    if match "$F" "$NEW"; then echo 'ALREADY_INSTALLED: original backups preserved'; exit 0; fi
    match "$F" "$SRC/8088.png" || stop 'Current picture differs from backup and payload'
  else
    backup_sd || stop 'SD backup failed; no image writes'
    backup_internal || stop 'Internal backup failed; no image writes'
    choose_backup || stop 'Backup comparison failed; no image writes'
  fi
  echo 'BACKUP_OK: internal and SD copies'
  open_flash || stop 'System writable mount failed'
  if ! stage "$NEW"; then rm -f "$TMP"; stop 'Staging failed; original not replaced'; fi
  replace "$NEW" || rollback 'picture rename/readback failed'
  if ! close_flash; then open_flash && rollback 'remount failed'; stop 'Remount failed; use restore SD'; fi
  echo 'INSTALL_OK: image only; remove SD; refresh on next normal MMI start'
else
  choose_backup || stop 'No usable backup or conflicting copies'
  echo "RESTORE_FROM=$SRC"
  if match "$F" "$SRC/8088.png" && match "$LIVE" "$SRC/8088.png" && ! exists "$TMP"; then echo 'RESTORE_OK: already original'; exit 0; fi
  open_flash || stop 'System writable mount failed'
  if exists "$TMP"; then rm -f "$TMP" || stop 'Restore cannot remove interrupted stage'; fi
  if match "$F" "$SRC/8088.png" && match "$LIVE" "$SRC/8088.png"; then close_flash || stop 'Remount failed'; echo 'RESTORE_OK: original retained, stage cleared'; exit 0; fi
  if ! stage "$SRC/8088.png"; then rm -f "$TMP"; stop 'Restore staging failed; retry after inspecting log'; fi
  replace "$SRC/8088.png" || stop 'RESTORE_FAILED: retry with backup; inspect log'
  close_flash || stop 'Restore written but remount failed; inspect log'
  echo 'RESTORE_OK: remove SD; refresh on next normal MMI start'
fi
exit 0
