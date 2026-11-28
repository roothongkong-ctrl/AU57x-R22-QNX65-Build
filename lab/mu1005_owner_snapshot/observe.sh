#!/bin/sh
# Read-only parked-car observation. Does not install, connect, open device
# endpoints, restart services, or change the original configuration.
set -u
LC_ALL=C; export LC_ALL
echo R105324_OWNER_SNAPSHOT_BEGIN
if ! command -v pidin >/dev/null 2>&1; then echo PIDIN_UNAVAILABLE; exit 2; fi
if ! data=$(pidin ar 2>/dev/null); then echo PROCESS_QUERY_UNAVAILABLE; exit 2; fi
# Only exact process name and numeric PID, never publish arbitrary argv.
# Existing R106 showed the real program as either absolute or ./bin/apps.
names=$(printf '%s\n' "$data" | awk '
  $1 ~ /^[0-9]+$/ && NF>=2 {
    n=$2;sub(/^.*\//,"",n)
    if(n=="btstack"||n=="bluetooth"||n=="smartphone_integrator"||n=="dio_manager"||n=="mm-ipod"||n=="iap_nativeea"||n=="carlife"||n=="connectivity_launcher") {
      k=$1 " " n;if(!seen[k]++) print k
    }
  }')
unset data
if [ -z "$names" ]; then echo PROCESS_FORMAT_OR_OWNERS_UNAVAILABLE; exit 3; fi
printf '%s\n' "$names" | while read -r pid name; do
    echo "OWNER_CANDIDATE $pid $name"
    # pidin fds reports existing descriptors; never open /dev/ipod0.
    # Do not preserve raw output, paths, filenames or device identifiers.
    if fds=$(pidin -p "$pid" fds 2>/dev/null); then
        printf '%s\n' "$fds" | awk -v id="$pid" -v n="$name" '
        {
          for(i=1;i<=NF;i++){
            v=$i;sub(/[,:;]$/,"",v)
            if(v=="/dev/ipod0"||v=="/dev/iap2native"||v=="/dev/io-usb/otg_dev"){
              if(!seen[v]++)print "FD_PATH_CANDIDATE " id " " n " " v
            } else if(v ~ /^\/dev\/iapDevice-[A-Za-z0-9:._-]+$/){
              if(!seen["iapDevice"]++) print "FD_PATH_CANDIDATE " id " " n " /dev/iapDevice-REDACTED"
            }
          }
        }
        END{if(NR==0)print "FD_VIEW_EMPTY " id " " n}'
    else echo "FD_VIEW_UNAVAILABLE $pid $name"; fi
    unset fds
done
for path in /dev/ipod0 /dev/iap2native /dev/io-usb/otg_dev; do
    if [ -e "$path" ]; then echo "NODE_PRESENT $path"; else echo "NODE_NOT_OBSERVED $path"; fi
done
# Wildcard is only examined by test. Do not emit phone identifiers.
count=0
for path in /dev/iapDevice-*; do
    if [ -e "$path" ]; then count=$((count+1)); fi
done
echo "NATIVE_IAP_DEVICE_COUNT $count"
for path in /mnt/app/armle/usr/lib/dll/ipod-transport-bluetooth.so /mnt/app/armle/usr/lib/ipod-transport-bluetooth.so /mnt/app/armle/usr/lib/dll/ipod-transport-usbdevice.so /mnt/app/armle/usr/lib/ipod-transport-usbdevice.so; do
    if [ -f "$path" ]; then echo "PLUGIN_CANDIDATE_PRESENT $path"; fi
done
echo R105324_OWNER_SNAPSHOT_END
