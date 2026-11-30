#!/bin/sh
# Research-only SD source resolver, based on stock K0384 finalScript.
# Input is a SWDL update.txt path. Output path only; no file writes.
set -eu
[ "$#" -eq 1 ] || exit 2
[ -f "$1" ] || exit 2
field() { awk -v key="$1" 'index($0,key)==1{n++;v=substr($0,length(key)+1)} END{if(n>1)exit 2; if(n==1)print v}' "$2"; }
src=$(field 'Source = ' "$1") || exit 2
case "$src" in SD1) root=/fs/sd0;; SD2) root=/fs/sd1;; *) exit 3;; esac
rel=$(field 'ReleasePath = ' "$1") || exit 2
sub=$(field 'UseSubDir = ' "$1") || exit 2
safe_part() {
    case "$1" in ''|/*|*//*|*/|*[!a-zA-Z0-9._/-]*) return 1;; esac
    case "/$1/" in */../*|*/./*) return 1;; esac
}
case "$rel" in '') ;; ./*) rel=${rel#./}; safe_part "$rel" || exit 4; root=$root/$rel;; *) exit 4;; esac
if [ -n "$sub" ]; then safe_part "$sub" || exit 4; root=$root/$sub; fi
printf '%s\n' "$root"
