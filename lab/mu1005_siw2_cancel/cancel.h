/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_CANCEL_H
#define MU1005_SIW2_CANCEL_H
#include "stock_bind.h"
#include "si_mu1005_snapshot.h"
#define MU_SI_DISCONNECT_WRAPPER_VA 0x1650e8u
#define MU_SI_STATE_INDEX_OFF 0x1120u
#define MU_SI_STATE_TABLE_OFF 0x1128u
typedef void (*MuSiDisconnectWrapper)(void*,uint32_t);
/* The original wrapper calls the current native state vtable, with
 * its own flag handling. Do not synthesize a removal flag or reset memory. */
typedef struct {
 void *ctx;
 struct mu_si_reader reader;
 struct mu_act_key key;
 int (*admit)(void*,const struct mu_act_key*);
 int (*wrapper_ready)(void*,const struct mu_act_key*,uint32_t);
 int (*retired)(void*,const struct mu_act_key*);
 MuSiDisconnectWrapper disconnect;
 int requested,issued,uncertain;
} MuSiCancel;
int mu_si_cancel_bind(const MuSiStockProof*,MuSiDisconnectWrapper*);
/* Read the exact getter's index/table without invoking any native function. */
int mu_si_cancel_state(const struct mu_si_reader*,uint32_t,uint32_t*);
int mu_si_cancel_request(MuSiCancel*);
/* Compatible with MuAutoProvider.stop; only 1 permits route restoration.
 * 0 = pending, -1 = unresolved/conflicting. No forced fallback. */
int mu_si_cancel_route_stop(void*,uint64_t);
#endif
