/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_NATIVE_RECORDS_H
#define MU1005_SIW2_NATIVE_RECORDS_H
#include "si_controller.h"
#include "si_mu1005_registration.h"
#include "si_mu1005_snapshot.h"
/* Actual original SI owner must populate this context. No donor VAs.
 * prepare constructs MU1005 native UnicodeString8 objects, not char casts;
 * failed prepare cleans its own partial construction. release destroys only
 * successfully prepared objects. All providers are synchronous on SI owner. */
typedef struct {
 void *key,*info;
 size_t size;
} MuSiw2Prepared;
typedef struct {
 void *ctx;
 uint32_t controller,session;
 uint64_t epoch;
 struct mu_reg_ops reg;
 int (*prepare)(void*,const char*,const char*,MuSiw2Prepared*);
 void (*release)(void*,MuSiw2Prepared*);
 int (*owns)(void*,uint32_t,const char*);
 int (*rename)(void*,uint32_t,const char*,const char*);
 int (*publish)(void*);
 int uncertain;
} MuSiw2NativeRecords;
int mu_siw2_native_snapshot(void*,struct si_native_status*);
int mu_siw2_native_upsert(void*,uint32_t*,const char*,const char*);
#endif
