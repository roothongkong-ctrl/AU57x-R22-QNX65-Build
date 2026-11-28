/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_ACTIVATE_H
#define MU1005_SIW2_ACTIVATE_H
#include "stock_bind.h"
#include "si_mu1005_activation.h"
#define MU_SI_ACTIVATE_VA 0x166a70u
typedef struct {
 void *ctx;
 struct mu_si_reader reader;
 uint32_t controller;
 uint64_t epoch;
 /* Authorize exact registered wireless ID, current controller and session;
  * an arbitrary record ID or frame's self-declared session is insufficient. */
 int (*admit)(void*,const struct mu_act_key*);
 int (*receiver)(void*,const struct mu_act_key*);
 void (*activate)(void*,uint32_t,uint32_t);
 struct mu_act_state state;
} MuSiw2Activation;
int mu_siw2_stock_activation(const MuSiStockProof*,void (**)(void*,uint32_t,uint32_t));
int mu_siw2_activation_begin(MuSiw2Activation*,uint32_t,uint32_t);
int mu_siw2_activation_pending(MuSiw2Activation*,uint32_t);
int mu_siw2_activation_retired(MuSiw2Activation*,uint32_t,uint32_t,int (*)(void*,const struct mu_act_key*));
#endif
