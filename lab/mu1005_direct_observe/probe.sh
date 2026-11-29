#!/bin/sh
# Parked vehicle only. Read-only; output on SD. Never start/stop OEM process,
# change Wi-Fi, query MFi keys, issue auth operations, or copy raw memory/logs.
set -eu
umask 077
LC_ALL=C; export LC_ALL
here=$(CDPATH= cd "$(dirname "$0")" && pwd -P)
case "$here" in /fs/sda0/*|/net/mmx/fs/sda0/*) ;; *) echo SD_PATH_NOT_CONFIRMED; exit 2;; esac
[ -f /eso/bin/apps/btstack ] || { echo MMX_REQUIRED; exit 2; }
for helper in bt-live-observe mu1005-radio-probe; do
 [ -x "$here/$helper" ] || { echo HELPER_UNAVAILABLE "$helper"; exit 2; }
done
if command -v sha256sum >/dev/null 2>&1; then (cd "$here" && sha256sum -c SHA256SUMS) || exit 2; fi
out="$here/direct-result.txt"
[ ! -e "$out" ] || { echo RESULT_ALREADY_EXISTS; exit 2; }
(
 set -C
 {
  echo R105352_DIRECT_FIRST_READONLY_BEGIN
  echo SCOPE_OBSERVATION_ONLY_NOT_RUNTIME_LEASE
  if command -v pidin >/dev/null 2>&1; then
   # First command token only; never include actual argv or PID in report.
   if list=$(pidin ar 2>/dev/null); then
    pids=$(printf '%s\n' "$list" | awk '$1 ~ /^[0-9]+$/ {v=$2;sub(/^.*\//,"",v);if(v=="btstack"&&!seen[$1]++)print $1}')
    set -- $pids
    if [ "$#" -eq 1 ]; then "$here/bt-live-observe" "$1" || echo BTSTACK_OBSERVATION_UNAVAILABLE; else echo BTSTACK_PID_NOT_UNIQUE; fi
    for name in btstack bluetooth smartphone_integrator dio_manager connectionmanager mm-ipod connectivity_launcher mdnsd mDNSResponder; do
     pids=$(printf '%s\n' "$list" | awk -v n="$name" '$1 ~ /^[0-9]+$/ {v=$2;sub(/^.*\//,"",v);if(v==n&&!seen[$1]++)print $1}')
     set -- $pids
     if [ "$#" -ne 1 ]; then printf 'PROCESS_NOT_UNIQUE %s count=%s\n' "$name" "$#"; continue; fi
     printf 'PROCESS_PRESENT %s\n' "$name"
     # Only allowlisted library names and fixed paths. Never print raw argv,
     # process addresses, network data or MFi credentials.
     if m=$(pidin -p "$1" mem 2>/dev/null); then
      printf '%s\n' "$m" | awk -v n="$name" '{for(i=1;i<=NF;i++){v=$i;sub(/^.*\//,"",v);sub(/[,:;]$/,"",v);if(v ~ /^(libairplay\.so|libirc_mmx_adapter\.so|libiap2client\.so\.1|libcomm\.so|libutil\.so|libdns_sd\.so\.1|libnvaudio\.so)$/&&!seen[v]++)print "LIB_MAPPED",n,v}}'
     else printf 'MAP_QUERY_UNAVAILABLE %s\n' "$name"; fi
     if m=$(pidin -p "$1" fds 2>/dev/null); then
      printf '%s\n' "$m" | awk -v n="$name" '{for(i=1;i<=NF;i++){v=$i;sub(/[,:;]$/,"",v);if(v ~ /^\/dev\/(i2c8|ipod[0-9]*|iap2[0-9]*|sdio0|socket\/mdns)$/&&!seen[v]++)print "FD_CANDIDATE",n,v}}'
     else printf 'FD_QUERY_UNAVAILABLE %s\n' "$name"; fi
     unset m
    done
    unset list
   else echo PIDIN_AR_UNAVAILABLE; fi
  else echo PIDIN_UNAVAILABLE; fi
  for iface in uap0 wlan0 mlan0; do
   printf 'RADIO_PROBE %s\n' "$iface"
   "$here/mu1005-radio-probe" "$iface" 2>/dev/null || echo RADIO_QUERY_UNAVAILABLE
  done
  # Only report allowlisted interface flags; don't print IP/MAC/SSID.
  if command -v ifconfig >/dev/null 2>&1; then
   for iface in uap0 wlan0 mlan0; do
    if v=$(ifconfig "$iface" 2>/dev/null); then
     printf '%s\n' "$v" | awk -v n="$iface" 'NR==1 {s=$0;sub(/^.*</,"",s);sub(/>.*/,"",s);print "IFACE_FLAGS",n,"UP=" (s ~ /(^|,)UP(,|$)/?1:0),"RUNNING=" (s ~ /(^|,)RUNNING(,|$)/?1:0)}'
    else printf 'IFACE_UNAVAILABLE %s\n' "$iface"; fi
    unset v
   done
  fi
  sh "$here/runtime_probe.sh" || echo RUNTIME_PROBE_INCOMPLETE
  echo R105352_DIRECT_FIRST_READONLY_END_NOT_INSTALL_AUTHORIZATION
 } > "$out"
)
echo "Read-only result: $out"
