/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_STOCK_ROUTE_H
#define MU1005_SIW2_STOCK_ROUTE_H
#include <stddef.h>
#include "auto_routes.h"
#include "activation.h"
#include "cancel.h"
#include "publish.h"
/* One authenticated phone and owner lease per trial. This provider is
 * driven by the route selector, never simultaneously by another SI starter.
 * The original owner supplies actual metadata and teardown witnesses. */
typedef struct {
 void *ctx;
 int (*probe)(void*);
 int (*configure)(void*,uint64_t,MuSiw2NativeRecords*,MuSiNotice*,MuSiw2Activation*,MuSiCancel*);
 /* Must restore only this epoch's record and resources; id=0 if
  * registration was ambiguous. Returns 1 only when independently clean. */
 int (*cleanup)(void*,uint64_t,uint32_t);
} MuStockRouteOps;
typedef struct {
 MuStockRouteOps ops;
 MuSiw2NativeRecords records;
 MuSiNotice notice;
 MuSiw2Activation activation;
 MuSiCancel cancel;
 char key[SI_PHONE_KEY_SIZE],name[SI_PHONE_NAME_SIZE];
 uint64_t epoch,last_epoch;
 uint32_t id;
 int phase,started;
} MuStockRoute;
int mu_stock_route_init(MuStockRoute*,const MuStockRouteOps*,const char*,const char*);
MuAutoProvider mu_stock_route_provider(MuStockRoute*);
#endif
