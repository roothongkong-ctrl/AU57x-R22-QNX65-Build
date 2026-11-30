#!/bin/sh
# R81 review only; 匆匆那年. Source AFTER original R71 functions have been
# renamed to r71_preflight, r71_prepare, r71_commit. No standalone use.
# Native main-menu update is intentionally restricted to an existing R71 install.
KZB_NATIVE=320631c09b5bbc68d1f4909cde9823e028e4597e3ff65bbbbed133ae619abc35
KZB_NATIVE_MAN="$PKG/kzb/native.manifest"
KZB_NATIVE_SLOT="$PKG/kzb/slots/MIB1_WizardRing.png.slot"
KZB_NATIVE_BACK="$APP/eso/content.kzb.musicskin-r81.backup"
KZB_NATIVE_TEMP="$APP/eso/content.kzb.musicskin-r81.staged"
KZB_NATIVE_OLD=db814fa7a3e6786ed6bcc5ffdf36da5f5a56c07cead7b170d8aaa5534e8831ec
KZB_NATIVE_PAYLOAD=75fc8347380c1238840039669ab052fbd86cb52bb50d7ed3e2921d35ce36e564
KZB_NATIVE_MAN_HASH=7e3a1a5a7e6a14401c76b55a2b9c5ce4a83b8c6c9371d68573f4f9c973d45fa0
KZB_OLD_MAN_HASH=8c1c95ec365ada962a7ab8f4a5e64a976d8629cd671fd7cb603506ae8bfcd844
KZB_R81_ROUTE=''
r81_old_backup(){
    [ "$(kzb_hash "$KZB_MAN")" = "$KZB_OLD_MAN_HASH" ] || return 1
    [ -d "$KZB_BACK" ] && [ ! -L "$KZB_BACK" ] || return 1
    kzb_java KzbVerifyBackupR64 "$KZB_MAN" "$KZB_BACK"
}
r81_native_backup(){
    [ -d "$KZB_NATIVE_BACK" ] && [ ! -L "$KZB_NATIVE_BACK" ] || return 1
    regular "$KZB_NATIVE_BACK/complete" || return 1
    [ "$(ms27_size "$KZB_NATIVE_BACK/complete")" = 1 ] || return 1
    [ "$(cat "$KZB_NATIVE_BACK/complete")" = M ] || return 1
    [ "$(kzb_hash "$KZB_NATIVE_BACK/MIB1_WizardRing.png.slot")" = "$KZB_NATIVE_OLD" ]
}
r81_helper(){
    kzb_java KzbNativeMigrationR77 "$1" "$KZB_LIVE" "$2" "$KZB_NATIVE_MAN" "$KZB_BACK" "$KZB_NATIVE_BACK" "$KZB_NATIVE_SLOT" "$KZB_NATIVE"
}
kzb_preflight(){
    KZB_HAVE=$(kzb_hash "$KZB_LIVE") || return 1
    case "$MODE:$KZB_HAVE" in
        remove:"$KZB_BASE"|remove:"$KZB_NEW") KZB_R81_ROUTE=old; r71_preflight; return $?;;
        add:"$KZB_BASE") echo 'R81 requires verified R71 first; no write'; return 1;;
        add:"$KZB_NEW"|add:"$KZB_NATIVE"|remove:"$KZB_NATIVE") KZB_R81_ROUTE=native;;
        *) echo 'R81 unknown source; no write'; return 1;;
    esac
    [ "$(ms27_size "$KZB_LIVE")" = 53119874 ] || return 1
    [ "$(kzb_hash "$KZB_NATIVE_MAN")" = "$KZB_NATIVE_MAN_HASH" ] || return 1
    r81_old_backup || return 1
    if [ "$MODE" = add ]; then
        KZB_WANT=$KZB_NATIVE
        [ "$(kzb_hash "$KZB_NATIVE_SLOT")" = "$KZB_NATIVE_PAYLOAD" ] || return 1
    else KZB_WANT=$KZB_BASE; fi
    if ! absent "$KZB_NATIVE_BACK"; then r81_native_backup || return 1
    elif [ "$KZB_HAVE" = "$KZB_NATIVE" ]; then return 1; fi
    ready=0
    if ! absent "$KZB_NATIVE_TEMP"; then
        r81_native_backup || return 1
        h=$(kzb_hash "$KZB_NATIVE_TEMP") || return 1
        case "$h" in "$KZB_BASE"|"$KZB_NATIVE") :;; *) echo 'R81 unknown stage; no write'; return 1;; esac
        [ "$h" != "$KZB_WANT" ] || ready=1
        # Preserve known but opposite target stages for review; never delete them.
        [ "$h" = "$KZB_WANT" ] || return 1
    fi
    [ "$KZB_HAVE" = "$KZB_WANT" ] || [ "$ready" = 1 ] || kzb_space
}
kzb_prepare(){
    if [ "$KZB_R81_ROUTE" = old ]; then r71_prepare; return $?; fi
    [ "$KZB_R81_ROUTE" = native ] || return 1
    [ "$(kzb_hash "$KZB_LIVE")" = "$KZB_HAVE" ] || return 1
    if [ "$KZB_HAVE" = "$KZB_WANT" ]; then return 0; fi
    if absent "$KZB_NATIVE_BACK"; then
        [ "$MODE" = add ] || return 1
        r81_helper backup "$KZB_NATIVE_BACK" || return 1
        sync || return 1
    fi
    r81_old_backup && r81_native_backup || return 1
    if absent "$KZB_NATIVE_TEMP"; then
        if [ "$MODE" = add ]; then r81_helper upgrade "$KZB_NATIVE_TEMP" || return 1
        else r81_helper restore "$KZB_NATIVE_TEMP" || return 1; fi
    fi
    [ "$(kzb_hash "$KZB_NATIVE_TEMP")" = "$KZB_WANT" ] || return 1
    kzb_match_metadata "$KZB_LIVE" "$KZB_NATIVE_TEMP" || return 1
    [ "$(kzb_hash "$KZB_NATIVE_TEMP")" = "$KZB_WANT" ] || return 1
    sync || return 1
    echo R81_NATIVE_PREPARED
}
kzb_commit(){
    if [ "$KZB_R81_ROUTE" = old ]; then r71_commit; return $?; fi
    [ "$KZB_R81_ROUTE" = native ] || return 1
    [ "$(kzb_hash "$KZB_LIVE")" = "$KZB_HAVE" ] || return 1
    r81_old_backup && r81_native_backup || return 1
    if [ "$KZB_HAVE" = "$KZB_WANT" ]; then return 0; fi
    [ "$(kzb_hash "$KZB_NATIVE_TEMP")" = "$KZB_WANT" ] || return 1
    m1=$(kzb_metadata "$KZB_LIVE") || return 1
    m2=$(kzb_metadata "$KZB_NATIVE_TEMP") || return 1
    [ "$m1" = "$m2" ] || return 1
    sync || return 1
    mv "$KZB_NATIVE_TEMP" "$KZB_LIVE" || return 1
    sync || return 1
    [ "$(kzb_hash "$KZB_LIVE")" = "$KZB_WANT" ] || return 1
    echo R81_NATIVE_COMMITTED
}
