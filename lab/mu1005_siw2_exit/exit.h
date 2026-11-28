/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_EXIT_H
#define MU1005_SIW2_EXIT_H
#include "stock_bind.h"
#include "si_mu1005_snapshot.h"
#define MU_SI_STATE_GETTER_VA 0x164ee0u
#define MU_SI_DISCONNECT_SLOT 32u
typedef void *(*MuSiGetState)(void*);
typedef void (*MuSiDisconnect)(void*,uint32_t,int);
typedef struct {
 void *ctx;
 struct mu_si_reader reader;
 struct mu_act_key key;
 int (*admit)(void*,const struct mu_act_key*);
 /* Prove actual live state object, original vtable and intended disconnect
  * entry for this current owner; executable mapping alone is insufficient. */
 int (*state_verified)(void*,const struct mu_act_key*,uint32_t,uint32_t,uint32_t);
 int (*retired)(void*,const struct mu_act_key*);
 MuSiGetState getter;
 /* Host tests use an explicit fixture dispatcher; real QNX calls exact slot. */
 int (*invoke)(void*,uint32_t,uint32_t,uint32_t);
 int attempted,uncertain;
} MuSiExit;
int mu_si_exit_bind(const MuSiStockProof*,MuSiGetState*);
int mu_si_exit_native_invoke(void*,uint32_t,uint32_t,uint32_t);
int mu_si_exit_request(MuSiExit*);
int mu_si_exit_observe(MuSiExit*);
#endif
