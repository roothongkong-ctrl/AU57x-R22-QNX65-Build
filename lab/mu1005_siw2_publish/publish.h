/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_PUBLISH_H
#define MU1005_SIW2_PUBLISH_H
#include "stock_bind.h"
#include "si_mu1005_activation.h"
/* Exact R105.334 native discovery notification, not a general app-state
 * setter. Native caller at 0x17c90c uses publisher child, ID, record+8. */
#define MU_SI_DISCOVERY_NOTICE_VA 0x180de0u
typedef void (*MuSiNoticeFn)(void*,uint32_t,const void*);
typedef struct {
 void *ctx;
 struct mu_si_reader reader;
 uint32_t controller,session;
 uint64_t epoch;
 /* Must verify current original owner, matching wireless record, and the
  * actual publisher child from the original discovery call path. */
 int (*admit)(void*,uint32_t,uint64_t,uint32_t,uint32_t);
 int (*publisher)(void*,uint32_t*);
 int (*notice_needed)(void*,uint32_t,uint32_t);
 int (*notice_observed)(void*,uint32_t);
 MuSiNoticeFn notify;
 uint32_t attempted_id;
 int uncertain;
} MuSiNotice;
int mu_si_notice_bind(const MuSiStockProof*,MuSiNoticeFn*);
int mu_si_notice_record(MuSiNotice*,uint32_t);
#endif
