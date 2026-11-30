# R84 factory/R71 migration: only verified intermediate stages; no intermediate live write.
R84_STAGE="$APP/eso/content.kzb.musicskin-r84.intermediate"
r84_space(){
    avail=$(df -k "$APP" | awk 'NF>=5 && $4~/^[0-9]+$/ {v=$4} END{if(v=="")exit 1;print v}') || return 1
    [ "$avail" -ge 120000 ]
}
r84_preflight(){
    [ "$(kzb_hash "$KZB_MAN")" = "$KZB_OLD_MAN_HASH" ] || return 1
    [ "$(kzb_hash "$KZB_NATIVE_MAN")" = "$KZB_NATIVE_MAN_HASH" ] || return 1
    [ "$(kzb_hash "$KZB_R83_DIR/manifest")" = "$KZB_R83_MAN_HASH" ] || return 1
    [ "$(kzb_hash "$KZB_NATIVE_SLOT")" = "$KZB_NATIVE_PAYLOAD" ] || return 1
    [ "$(ms27_size "$KZB_LIVE")" = 53119874 ] || return 1
    if ! absent "$KZB_BACK"; then r81_old_backup || return 1
    elif [ "$KZB_HAVE" != "$KZB_BASE" ]; then return 1; fi
    if ! absent "$KZB_NATIVE_BACK"; then r81_native_backup || return 1; fi
    for p in "$KZB_TEMP" "$KZB_NATIVE_TEMP" "$R84_STAGE" "$KZB_R83_TEMP"; do
        absent "$p" || { echo "R84 existing stage: $p; no write"; return 1; }
    done
    r84_space || { echo 'R84 requires 120000 KiB free for verified staging'; return 1; }
    KZB_WANT=$KZB_R83
    KZB_R83_ROUTE=factory
    echo R84_FACTORY_OR_R71_ACCEPTED
}
r84_prepare(){
    [ "$(kzb_hash "$KZB_LIVE")" = "$KZB_HAVE" ] || return 1
    if absent "$KZB_BACK"; then
        kzb_java KzbUndoR63 backup "$KZB_LIVE" "$KZB_BACK" "$KZB_MAN" "$PKG/kzb/slots" || return 1
        sync || return 1
    fi
    r81_old_backup || return 1
    src=$KZB_LIVE
    if [ "$KZB_HAVE" = "$KZB_BASE" ]; then
        kzb_java KzbStageR63 "$KZB_LIVE" "$R84_STAGE" "$KZB_MAN" "$PKG/kzb/slots" || return 1
        [ "$(kzb_hash "$R84_STAGE")" = "$KZB_NEW" ] || return 1
        src=$R84_STAGE
    fi
    if absent "$KZB_NATIVE_BACK"; then
        kzb_java KzbNativeMigrationR77 backup "$src" "$KZB_NATIVE_BACK" "$KZB_NATIVE_MAN" "$KZB_BACK" "$KZB_NATIVE_BACK" "$KZB_NATIVE_SLOT" "$KZB_NATIVE" || return 1
        sync || return 1
    fi
    r81_native_backup || return 1
    kzb_java KzbNativeMigrationR77 upgrade "$src" "$KZB_NATIVE_TEMP" "$KZB_NATIVE_MAN" "$KZB_BACK" "$KZB_NATIVE_BACK" "$KZB_NATIVE_SLOT" "$KZB_NATIVE" || return 1
    [ "$(kzb_hash "$KZB_NATIVE_TEMP")" = "$KZB_NATIVE" ] || return 1
    if [ "$src" = "$R84_STAGE" ]; then rm "$R84_STAGE" || return 1; fi
    kzb_java KzbFinalR83 upgrade "$KZB_NATIVE_TEMP" "$KZB_R83_TEMP" "$KZB_R83_DIR/manifest" "$KZB_BACK" "$KZB_NATIVE_BACK" "$KZB_R83_DIR" "$KZB_R83_PNG_LEN" "$KZB_R83" "$KZB_R83_MAN_HASH" "$KZB_R83_PNG_HASH" || return 1
    [ "$(kzb_hash "$KZB_R83_TEMP")" = "$KZB_R83" ] || return 1
    rm "$KZB_NATIVE_TEMP" || return 1
    kzb_match_metadata "$KZB_LIVE" "$KZB_R83_TEMP" || return 1
    sync || return 1
    KZB_R83_ROUTE=new
    echo R84_FACTORY_STAGE_READY
}
