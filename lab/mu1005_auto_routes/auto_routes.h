/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_AUTO_ROUTES_H
#define MU1005_AUTO_ROUTES_H
#include "route_select.h"
enum { MU_AUTO_PENDING=0, MU_AUTO_READY=1, MU_AUTO_INCOMPATIBLE=-1 };
/* Both route providers share the same OEM receiver and MFi. Original
 * SI activation first, adapted LuKa daemon + original DIO direct second.
 * All callbacks run on the one verified owner, never parallel on vehicle.
 * probe must be read-only. stop pumps original teardown, not force-kill. */
typedef struct {
 void *ctx;
 int (*probe)(void*);
 int (*start)(void*,uint64_t);
 int (*tick)(void*,uint64_t);
 int (*stop)(void*,uint64_t);
} MuAutoProvider;
typedef struct {
 void *ctx;
 int (*owner)(void*);
 int (*wired_idle)(void*);
 int (*clean)(void*);
 int (*connected)(void*,unsigned,uint64_t);
 MuAutoProvider stock,backup;
} MuAutoOps;
typedef struct {
 MuRouteSelect select;
 MuAutoOps ops;
 uint64_t last,deadline,loss_since,stopped_epoch;
 unsigned timeout_ms,loss_grace_ms;
 int initialized;
} MuAutoRoutes;
int mu_auto_init(MuAutoRoutes*,const MuAutoOps*,unsigned);
/* First-connect development policy: explicitly select original DIO direct
 * only. The blocked SI provider is not probed or required at all.
 * Existing dual-route original-first policy remains available separately. */
int mu_auto_init_direct(MuAutoRoutes*,const MuAutoOps*,unsigned);
/* 2 seconds by default; only change while idle. No live status is
 * asserted without current evidence. Explicit failures/USB bypass grace. */
int mu_auto_set_loss_grace(MuAutoRoutes*,unsigned);
int mu_auto_tick(MuAutoRoutes*,uint64_t,uint64_t);
#endif
