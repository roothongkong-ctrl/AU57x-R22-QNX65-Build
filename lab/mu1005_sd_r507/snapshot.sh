#!/bin/sh
# Fixed allowlist only. No raw fd table, command line, IP/MAC, keys or configuration.
set -u
LC_ALL=C; export LC_ALL
if ! command -v pidin >/dev/null 2>&1; then echo PIDIN_UNAVAILABLE; exit 2; fi
for name in btstack bluetooth mm-ipod dio_manager smartphone_integrator; do
 if rows=$(pidin -p "$name" fds 2>/dev/null); then
  printf 'FD_QUERY_OK %s\n' "$name"
  printf '%s\n' "$rows" | awk -v n="$name" '
  {for(i=1;i<=NF;i++){x=$i;sub(/[,:;]$/,"",x)
   if(x=="/dev/i2c8" || x=="/dev/ipod0" || x=="/dev/eso/broker")
    if(!seen[x]++)print "FD_CANDIDATE",n,x
  }}'
 else printf 'FD_QUERY_UNAVAILABLE %s\n' "$name"; fi
 if rows=$(pidin -p "$name" mem 2>/dev/null); then
  printf 'MEM_QUERY_OK %s\n' "$name"
  printf '%s\n' "$rows" | awk -v n="$name" '
  {for(i=1;i<=NF;i++){x=$i;sub(/[,:;]$/,"",x);sub(/^.*\//,"",x)
   if(x=="libairplay.so" || x=="libiap2client.so.1" || x=="ipod-drvr-iap2.so" || x=="libasimmxconnectivity_bluetooth_iapproxy.so")
    if(!seen[x]++)print "MAPPING_CANDIDATE",n,x
  }}'
 else printf 'MEM_QUERY_UNAVAILABLE %s\n' "$name"; fi
 unset rows
done
if command -v netstat >/dev/null 2>&1 && rows=$(netstat -an 2>/dev/null); then
 printf '%s\n' "$rows" | awk '
  $1 ~ /^tcp/ && $NF=="LISTEN" {for(i=1;i<NF;i++){
   if($i ~ /[.:]5000$/)a=1
   if($i ~ /[.:]7000$/)b=1
   if($i ~ /[.:]15000$/)c=1
  }} END {print "TCP_LISTEN_CANDIDATE_5000=" (a?1:0);print "TCP_LISTEN_CANDIDATE_7000=" (b?1:0);print "TCP_LISTEN_CANDIDATE_15000=" (c?1:0)}'
else echo NETSTAT_UNAVAILABLE; fi
for p in /dev/i2c8 /dev/ipod0; do
 if [ -e "$p" ]; then printf 'PATH_PRESENT %s\n' "$p"; else printf 'PATH_NOT_OBSERVED %s\n' "$p"; fi
done
echo SAMPLE_ONLY_NOT_AUTH_OR_OWNER_PROOF
