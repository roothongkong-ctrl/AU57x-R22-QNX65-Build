#!/bin/sh
# 匆匆那年 | R67 REVIEW ONLY. Source from verified R52 adapter after writable mount.
# The existing adapter owns firmware/JXE checks, journal, sync and remount.
# Do NOT run this file standalone.
KZB_BASE=c5206df5814e48e5f521203ac18cc72ed136afaa06f7fef8f285e64a42a2111e
KZB_NEW=6c3bfe5710aa0d056f7580ea320f2fc8d7ec9d38b27e5b7c8a06da5bb7d75404
KZB_LIVE="$APP/eso/content.kzb"
KZB_BACK="$APP/eso/content.kzb.musicskin-r64.backup"
KZB_TEMP="$APP/eso/content.kzb.musicskin-r64.staged"
KZB_MAN="$PKG/kzb/manifest"
KZB_WANT=''
KZB_HAVE=''
kzb_java(){
    LD_LIBRARY_PATH=/ifs/jre/bin:/eso/hmi/graphics:/armle/lib:/armle/usr/lib:/eso/lib /ifs/jre/bin/j9 -Xbootclasspath:/ifs/lsd.jxe -classpath "$PKG/kzb/KzbR64.jar" "$@"
}
kzb_hash(){
    regular "$1" || return 1
    v=$(kzb_java LegacySha256R63 "$1") || return 1
    [ "${#v}" = 64 ] || return 1
    case "$v" in *[!0123456789abcdef]*) return 1;; esac
    echo "$v"
}
kzb_space(){
    # Require enough temporary space; unknown output fails closed.
    avail=$(df -k "$APP" | awk 'NF>=5 && $4~/^[0-9]+$/ {v=$4} END{if(v=="")exit 1;print v}') || return 1
    [ "$avail" -ge 60000 ]
}
kzb_metadata(){
    # Ensure rename does not change owner, group, permission bits.
    ls -ln "$1" | awk 'NR==1 && NF>=5 && $1~/^-/ {print $1,$3,$4;ok=1}END{exit !ok}'
}
kzb_preflight(){
    regular "$KZB_LIVE" && regular "$KZB_MAN" && regular "$PKG/kzb/KzbR64.jar" || return 1
    [ "$(ms27_size "$KZB_LIVE")" = 53119874 ] || return 1
    KZB_HAVE=$(kzb_hash "$KZB_LIVE") || return 1
    case "$KZB_HAVE" in "$KZB_BASE"|"$KZB_NEW") :;; *) echo 'R64 unknown KZB; no write'; return 1;; esac
    case "$MODE" in add) KZB_WANT=$KZB_NEW;; remove) KZB_WANT=$KZB_BASE;; *) return 1;; esac
    if ! absent "$KZB_BACK"; then
        [ -d "$KZB_BACK" ] && [ ! -L "$KZB_BACK" ] || return 1
        kzb_java KzbVerifyBackupR64 "$KZB_MAN" "$KZB_BACK" || return 1
    elif [ "$KZB_HAVE" = "$KZB_NEW" ]; then
        echo 'R64 original backup missing; no write'; return 1
    fi
    kzb_stage_ready=0
    if ! absent "$KZB_TEMP"; then
        # A previously completed stage may be reused, but never overwrite unknown data.
        h=$(kzb_hash "$KZB_TEMP") || return 1
        case "$h" in "$KZB_BASE"|"$KZB_NEW") :;; *) echo 'R64 incomplete staging file; no write'; return 1;; esac
        [ -d "$KZB_BACK" ] || return 1
        if [ "$h" = "$KZB_WANT" ]; then kzb_stage_ready=1; fi
    fi
    # A verified existing target stage occupies the required space already.
    # Recheck metadata and fingerprint in prepare/commit as before.
    [ "$KZB_HAVE" = "$KZB_WANT" ] || [ "$kzb_stage_ready" = 1 ] || kzb_space
}
kzb_prepare(){
    # Call only after existing adapter mounts APP writable. Never touch the live file.
    if [ "$KZB_HAVE" = "$KZB_WANT" ]; then return 0; fi
    if absent "$KZB_BACK"; then
        [ "$MODE" = add ] || return 1
        kzb_java KzbUndoR63 backup "$KZB_LIVE" "$KZB_BACK" "$KZB_MAN" "$PKG/kzb/slots" || return 1
        sync || return 1
    fi
    kzb_java KzbVerifyBackupR64 "$KZB_MAN" "$KZB_BACK" || return 1
    if ! absent "$KZB_TEMP"; then
        h=$(kzb_hash "$KZB_TEMP") || return 1
        if [ "$h" != "$KZB_WANT" ]; then
            [ "$h" = "$KZB_HAVE" ] || return 1
            rm "$KZB_TEMP" || return 1
        fi
    fi
    if absent "$KZB_TEMP"; then
        if [ "$MODE" = add ]; then
            kzb_java KzbStageR63 "$KZB_LIVE" "$KZB_TEMP" "$KZB_MAN" "$PKG/kzb/slots" || return 1
        else
            kzb_java KzbUndoR63 restore "$KZB_LIVE" "$KZB_TEMP" "$KZB_MAN" "$KZB_BACK" || return 1
        fi
    fi
    chmod 644 "$KZB_TEMP" || return 1
    m1=$(kzb_metadata "$KZB_LIVE") || return 1
    m2=$(kzb_metadata "$KZB_TEMP") || return 1
    [ "$m1" = "$m2" ] || { echo 'R64 file metadata mismatch; no write'; return 1; }
    [ "$(kzb_hash "$KZB_TEMP")" = "$KZB_WANT" ] || return 1
    sync || return 1
    echo R64_KZB_PREPARED
}
kzb_commit(){
    # Call after R32 journal, disable and asset verification, before receipt/enable.
    [ "$(kzb_hash "$KZB_LIVE")" = "$KZB_HAVE" ] || return 1
    if [ "$KZB_HAVE" = "$KZB_WANT" ]; then return 0; fi
    kzb_java KzbVerifyBackupR64 "$KZB_MAN" "$KZB_BACK" || return 1
    [ "$(kzb_hash "$KZB_TEMP")" = "$KZB_WANT" ] || return 1
    sync || return 1
    mv "$KZB_TEMP" "$KZB_LIVE" || return 1
    sync || return 1
    [ "$(kzb_hash "$KZB_LIVE")" = "$KZB_WANT" ] || return 1
    echo R64_KZB_COMMITTED
}
# The compact original backup is intentionally retained even after restore.
# An incomplete backup/stage or unknown fingerprint stops the operation rather than deleting evidence.
# Review only: real QNX df/metadata behavior, restart points and actual J9 remain unverified.
