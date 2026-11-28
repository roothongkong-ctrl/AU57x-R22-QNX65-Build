#!/bin/sh
# Exact R28 batch preflight, read-only.
ms29_verify_payload() (
    set -eu
    msdir=$1/payload
    msmanifest=$1/rotation.manifest
    [ -d "$msdir" ] && [ ! -L "$msdir" ] && [ -f "$msmanifest" ] && [ ! -L "$msmanifest" ] || exit 1
    [ "$(ms27_size "$msmanifest")" -le 4096 ] || exit 1
    awk '
      NR==1 {
        if(NF!=3 || $1!="MUSICSKIN_ROTATION_V1" || $2 !~ /^[0-9]+$/ || length($2)>2 || $2+0<1 || $2+0>30 || $3 !~ /^(10|30|60|300|600|1800)$/) bad=1
        count=$2+0; next
      }
      {
        want=(NR==2 ? "MusicSkinR21.jar" : (29002-NR) ".png");
        if(NF!=3 || $1!=want || $2 !~ /^[0-9]+$/ || $3 !~ /^[0-9]+$/ || length($2)>10 || length($3)>10 || $2+0<1 || $2+0>(NR==2 ? 131072 : 3145728) || $3+0>4294967295) bad=1
        if(NR>2) total+=$2
      }
      END {exit !(NR==count+2 && !bad && total<=33554432)}
    ' "$msmanifest" || exit 1
    {
        IFS=' ' read -r mstag mscount msseconds || exit 1
        while IFS=' ' read -r msname mssize mscrc; do
            msfile=$msdir/$msname
            [ -f "$msfile" ] && [ ! -L "$msfile" ] || exit 1
            [ "$(ms27_size "$msfile")" = "$mssize" ] || exit 1
            [ "$(ms27_hash "$msfile")" = "$mscrc" ] || exit 1
        done
    } < "$msmanifest"
    msactual=0
    for msfile in "$msdir"/* "$msdir"/.[!.]* "$msdir"/..?*; do
        if [ ! -e "$msfile" ] && [ ! -L "$msfile" ]; then continue; fi
        [ -f "$msfile" ] && [ ! -L "$msfile" ] || exit 1
        msactual=$((msactual+1))
    done
    [ "$msactual" -eq "$((mscount+1))" ] || exit 1
    echo "MUSICSKIN_BATCH_PREFLIGHT_OK count=$mscount seconds=$msseconds"
)
