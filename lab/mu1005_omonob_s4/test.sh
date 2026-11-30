#!/usr/bin/env bash
set -Eeuo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
mkdir -p "$ROOT/cloud12_result"
gcc -std=c99 -O1 -g -Wall -Wextra -Werror -rdynamic \
 -fsanitize=address,undefined -fno-omit-frame-pointer \
 -I"$ROOT/project/source/src" -I"$ROOT/project/source/legacy_mu1005/bluetooth" -I"$ROOT/lab/mu1005_omonob_session" -I"$ROOT/lab/mu1005_omonob_s4" \
 "$ROOT/project/source/src/cp_step04_link.c" \
 "$ROOT/project/source/src/cp_step04_session.c" \
 "$ROOT/project/source/src/cp_step04_stock_mfi.c" \
 "$ROOT/project/source/src/cp_step04_iap2_auth.c" \
 "$ROOT/project/source/src/cp_oem_boundary.c" \
 "$ROOT/project/source/src/cp_wireless.c" \
 "$ROOT/project/source/src/cp_event.c" \
 "$ROOT/project/source/src/cp_csm.c" \
 "$ROOT/project/source/legacy_mu1005/bluetooth/mu1005_rf_ingress.c" \
 "$ROOT/lab/mu1005_omonob_session/cp_omonob_session.c" \
 "$ROOT/lab/mu1005_omonob_s4/cp_omonob_s4.c" \
 "$ROOT/lab/mu1005_omonob_s4/test.c" -ldl \
 -o "$ROOT/cloud12_result/r446_session_test"
"$ROOT/cloud12_result/r446_session_test" | tee "$ROOT/cloud12_result/r446_session.log"
