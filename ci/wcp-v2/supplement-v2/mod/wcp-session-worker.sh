# Read existing logs and process names. Do not access hardware or change OEM state.
# Written for a small POSIX sh: no printf, awk, grep, sed, or GNU extensions.
wcp_events() (
    wcp_tab='	'
    IFS=" ${wcp_tab}"
    wcp_count=0
    while read -r month day clock line; do
        case "$month" in
        Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec) ;;
        *) continue ;;
        esac
        case "$day" in ''|*[!0-9]|???) continue ;; esac
        case "$clock" in [0-9][0-9]:[0-9][0-9]:[0-9][0-9]) ;; *) continue ;; esac
        tag=
        case "$line" in
        *[Uu][Ss][Bb]*[Uu]nplug*|*[Uu][Ss][Bb]*[Dd]isconnect*|*[Uu][Ss][Bb]*[Rr]emoved*|*[Uu]nplug*[Uu][Ss][Bb]*|*[Dd]isconnect*[Uu][Ss][Bb]*)
            tag=USB_DISCONNECT_SIGNAL ;;
        *AirPlayReceiverSessionStart*) tag=RECEIVER_START_SIGNAL ;;
        *CARPLAYVERIFIED*) tag=CARPLAY_STATE_SIGNAL ;;
        esac
        if [ -z "$tag" ]; then
            case "$line" in
            *[Ii][Aa][Pp]2*|*[Mm][Ff][Ii]*|*[Cc]ar[Pp]lay*)
                case "$line" in
                *[Aa]uth*[Ff]ail*|*[Aa]uth*[Tt]imeout*|*[Aa]uth*[Rr]eject*|*[Aa]uth*[Dd]enied*) tag=AUTH_FAILURE_SIGNAL ;;
                *[Aa]uth*[Ss]uccess*|*[Aa]uth*[Ss]ucceed*|*[Aa]uth*[Vv]erified*|*[Aa]uth*[Cc]omplete*) tag=AUTH_PROGRESS_SIGNAL ;;
                *[Aa]uth*|*[Oo]wner*) tag=AUTH_OR_OWNER_SIGNAL ;;
                *[Rr][Ff][Cc][Oo][Mm][Mm]*|*[Ss][Dd][Pp]*) tag=IAP2_BT_TRANSPORT_SIGNAL ;;
                *[Ww]ireless*[Cc]ar[Pp]lay*) tag=WIRELESS_ATTEMPT_SIGNAL ;;
                esac ;;
            esac
        fi
        [ -n "$tag" ] || continue
        case "$line" in
        *smartphone_integrator*|*'[SI]'*|*'[si]'*) origin=SI ;;
        *dio_manager*|*'[DIO]'*|*'[dio]'*) origin=DIO ;;
        *AirPlayReceiver*|*'[AirPlay]'*) origin=AirPlay ;;
        *btstack*|*'[bluetooth]'*) origin=Bluetooth ;;
        *mm-ipod*) origin=mm-ipod ;;
        *) origin=unknown ;;
        esac
        # Keep the finite log-ring order. If output exceeds cap, stop cleanly
        # rather than claiming that the data is a full session.
        wcp_count=$((wcp_count + 1))
        if [ "$wcp_count" -le 2000 ]; then
            echo "$month $day $clock|$origin|$tag"
        fi
    done
    echo "COUNT=$wcp_count"
    if [ "$wcp_count" -gt 2000 ]; then echo TRUNCATED; fi
)
wcp_processes() (
    IFS=' 	'
    while read -r pid rest; do
        case "$pid" in ''|*[!0-9]*) continue ;; esac
        case "$rest" in
        *mm-ipod*'-t usbdevice'*) echo "PROC|$pid|USB_IAP2" ;;
        *mm-ipod*) echo "PROC|$pid|mm-ipod" ;;
        *smartphone_integrator*) echo "PROC|$pid|SI" ;;
        *dio_manager*) echo "PROC|$pid|DIO" ;;
        *btstack*) echo "PROC|$pid|btstack" ;;
        *bluetooth*) echo "PROC|$pid|bluetooth" ;;
        *[Aa]ir[Pp]lay*) echo "PROC|$pid|AirPlay" ;;
        esac
    done
)
wcp_capture() (
    if ! command -v sloginfo >/dev/null 2>&1 || ! command -v mkdir >/dev/null 2>&1; then
        echo 'STOP: read-only log commands unavailable'
        return 4
    fi
    umask 077
    root=$1/AU57X_WCP_SESSION_V2_LOG
    if [ -L "$root" ] || [ -L "$root/before" ]; then echo 'STOP: invalid SD1 result path'; return 4; fi
    if [ ! -d "$root" ]; then mkdir "$root" || return 4; fi
    if [ -f "$root/before/complete" ]; then
        phase=after
    elif [ ! -d "$root/before" ]; then
        phase=before
    else
        echo 'STOP: incomplete baseline preserved'
        return 5
    fi
    dest=$root/$phase
    mkdir "$dest" 2>/dev/null || { echo 'STOP: existing capture preserved'; return 5; }
    # Capture exit status through an SD-only marker, not from raw log text.
    ( if sloginfo 2>/dev/null; then : > "$dest/log.ok"; fi ) |
        wcp_events > "$dest/events.txt" || return 6
    [ -f "$dest/log.ok" ] || { echo 'STOP: system log unavailable'; return 6; }
    if command -v pidin >/dev/null 2>&1; then
        ( if pidin ar 2>/dev/null; then : > "$dest/process.ok"; fi ) |
            wcp_processes > "$dest/process.txt" || return 6
    fi
    : > "$dest/complete" || return 7
    if [ "$phase" = before ]; then
        echo 'WCP V2 BASELINE SAVED'
    else
        echo 'WCP V2 CAPTURE SAVED'
    fi
)
