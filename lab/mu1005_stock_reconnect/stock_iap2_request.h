/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_STOCK_IAP2_REQUEST_H
#define MU1005_STOCK_IAP2_REQUEST_H
#include "rf_client.h"
/* Borrow the original selected ACL, actual SDP result and original native
 * RFCOMM descriptor. No pairing, no synthetic SDP or allocation of SDK objects.
 * The provider must retain the original owner lease across the native call. */
typedef struct {
 uint32_t generation,handler,descriptor;
 uint8_t peer[6];
 unsigned scn,profile;
} MuStockIap2Request;
typedef struct {
 void *ctx;
 MuRfClientOwner rf;
 int (*snapshot)(void*,uint32_t,MuStockIap2Request*);
 int (*wired_idle)(void*);
} MuStockIap2;
int mu_stock_iap2_request_snapshot(MuStockIap2*,uint32_t,MuStockIap2Request*);
/* cp_wcp_bt_ops.stock_open_iap2 callback; ctx is MuStockIap2 (or first member
 * of its original owner context). Exact QNX client-open, not new ACL. */
int mu_stock_iap2_open(void*,uint32_t);
/* Same verified snapshot used for comparison and native open; no second peer selection. */
int mu_stock_iap2_open_peer(MuStockIap2*,uint32_t,const uint8_t[6]);
#endif
