#!/usr/bin/env bash
# Same revision ARM libraries. No historical artifact is linked, no install.
set -euo pipefail
mkdir -p output
test "${1:-}" != ""
source_commit="$1"
[[ "$source_commit" =~ ^[0-9a-f]{40}$ ]]
C=arm-unknown-nto-qnx6.5.0eabi-gcc
R=arm-unknown-nto-qnx6.5.0eabi-readelf
b=project/source/legacy_mu1005/bluetooth
s=project/source/src
l=lab/mu1005_route4_5
p=lab/mu1005_paired_start
u=lab/mu1005_usb_exit
a=lab/mu1005_stock_paired
k=lab/mu1005_stock_reconnect
"$C" -std=gnu99 -D_QNX_SOURCE -O2 -Wall -Wextra -Werror -fPIC -shared -Wl,--no-undefined -Wl,--hash-style=sysv -I"$b" -I"$s" -I"$l" -I"$p" -I"$u" -I"$a" -I"$k" \
  "$b"/{native_binding,native_event,inbound,inbound_r5,mu1005_rf_ingress,mu1005_ipc_stream,mu1005_socket_pump,rf_arg_experiment,native_eir_bridge,au102_eir_advertisement,bt_iap2_owner_handoff,bt_route_gate,bt_startup_snapshot,bt_owner_identity,bt_notify_bridge,bt_socket_worker,bt_queue_pulse,bt_self_reader,bt_trace_latch,bt_startup_watch,bt_preload_probe,bt_thread_owner,bt_got_observer,bt_trace_attach}.c \
  lab/mu1005_congo_final/congo_native_wire.c "$b/bt_trace_tail_arm.S" tools/review_txn/sha256.c third_party/luka-dev/mib2q-carplay-rgi/wireless/graft/eir.c \
  "$l"/{daemon_supervisor,supervised_notify,supervised_startup,wcp_start,direct_bt_start}.c "$p"/{paired_start,cmgr_peer,rf_client}.c "$a/stock_paired.c" "$k"/{stock_reconnect,stock_iap2_request}.c "$u/usb_exit_watch.c" "$s/cp_wcp_autoconnect.c" \
  -lsocket -lc -o output/libmu1005_bt_runtime_review.so
"$R" -h -l -dW -sW output/libmu1005_bt_runtime_review.so > output/bt-elf.txt
grep -Eq "Machine:.*ARM" output/bt-elf.txt
grep -Eq "Type:.*DYN" output/bt-elf.txt
for sym in mu_bt_native_link_identity mu_congo_direct_begin mu_congo_native_wire_adopt au98_drive_stock_native_wire mu_congo_native_inbound_attach mu_bt_native_attach_wire ir5_set_wire mu_notify_worker_stage au98_prepared_socket_alive mu_direct_bt_poll mu_wcp_start_begin_private mu_stock_iap2_open mu_stock_iap2_request_snapshot mu1005_rf_client_open mu1005_cmgr_remote mu_notify_handoff_ready mu_stock_reconnect_bind mu_stock_reconnect_step mu_bt_notify_set_reconnect mu_stock_paired_snapshot mu_wcp_start_begin mu_wcp_start_poll mu_wcp_start_cancel_unpublished mu_supervised_notify_prepare mu_bt_queue_bootstrap mu_bt_notify_bind_queue_only mu_bt_notify_periodic_dispatch mu_bt_self_reader_open au57x_r92_stock_image_verified mu_bt_trace_attach mu_paired_start_tick mu_paired_start_usb_ended mu_usb_exit_arm mu_usb_exit_tick cp_wcp_bt_resume_wired au98_drive_stock_native_ack; do
  awk -v name="$sym" '$7!="UND" && $8==name {found=1} END {exit !found}' output/bt-elf.txt || { echo "Missing defined Bluetooth symbol: $sym"; exit 1; }
done
C=arm-unknown-nto-qnx6.5.0eabi-gcc
R=arm-unknown-nto-qnx6.5.0eabi-readelf
b=project/source/legacy_mu1005/bluetooth
s=project/source/src
l=lab/mu1005_congo_final
"$C" -std=gnu99 -D_QNX_SOURCE -O2 -Wall -Wextra -Werror "$l/congo_child_exec.c" -lc -o output/mu1005-congo-exec
"$C" -std=gnu99 -D_QNX_SOURCE -O2 -Wall -Wextra -Werror -fPIC -shared -Wl,--no-undefined -I"$b" -I"$s" -Ilab/mu1005_route4_5 -Ilab/mu1005_stock_reconnect -Ilab/mu1005_paired_start "$l/congo_daemon_start.c" "$l/congo_first_start.c" "$l/congo_profile_entry.c" "$l/congo_auto_start.c" "$l/congo_boot_entry.c" -Loutput -lmu1005_bt_runtime_review -lsocket -lc -o output/libmu1005_congo_first_start_review.so
"$R" -h -d -sW output/libmu1005_congo_first_start_review.so > output/start-elf.txt
for sym in mu_congo_boot_bind mu_congo_boot_status mu_congo_boot_request_stop mu_congo_auto_start_run mu_congo_auto_start_tick mu_congo_first_begin_auto mu_congo_first_begin mu_congo_first_tick mu_congo_first_retire mu_congo_first_stop_tick mu_congo_daemon_stop_tick; do grep -F "$sym" output/start-elf.txt; done
grep -F libmu1005_bt_runtime_review.so output/start-elf.txt
C=arm-unknown-nto-qnx6.5.0eabi-gcc
s=project/source/src
a=project/source/legacy_mu1005/airplay
b=project/source/legacy_mu1005/bluetooth
"$C" -std=gnu99 -D_QNX_SOURCE -O2 -Wall -Wextra -Werror -fPIC -shared -Wl,--no-undefined -I"$s" -I"$a" -I"$b" "$s"/{cp_wcp_r45_cloud,cp_wcp_r45_remote,cp_wcp_handoff,cp_cloud_pipeline,cp_wcp_autoconnect,cp_radio_policy,cp_session_handoff,cp_step04_socket_io,cp_step04_tcp_bridge,cp_step04_session,cp_step04_link,cp_step04_iap2_auth,cp_step04_stock_mfi,cp_wireless,cp_oem_boundary,cp_csm,cp_event}.c "$a"/{mu1005_r34_ap_server,native_exports,cprx_service,semantic}.c "$b/mu1005_rf_ingress.c" lab/mu1005_si_dio_owner/{si_dio_owner,si_dio_cloud}.c lab/mu1005_dio_launch/dio_launch.c -lsocket -lc -o output/libmu1005_stock_unified_review.so
arm-unknown-nto-qnx6.5.0eabi-readelf -h -sW output/libmu1005_stock_unified_review.so > output/stock-elf.txt
grep -F cp_wcp_r45_cloud_tick output/stock-elf.txt
grep -F mu_si_dio_cloud_tick output/stock-elf.txt
grep -F mu_dio_launch_wireless output/stock-elf.txt
printf '%s\n' "$source_commit" > output/SOURCE_COMMIT.txt
printf '%s\n' 'ARM LINK ONLY; NOT INSTALLABLE' 'Original runtime owner bindings absent; do not claim wireless connection.' > output/STATUS.txt
(cd output && sha256sum mu1005-congo-exec libmu1005*.so SOURCE_COMMIT.txt STATUS.txt > SHA256SUMS)
echo R518_SAME_REVISION_ARM_LINK_PASS
