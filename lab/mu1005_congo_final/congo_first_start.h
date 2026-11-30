/* R396: single first-connect startup supervisor. NO INSTALL.
 * Native owner and exact daemon FD witnesses remain mandatory.
 * All input contexts are immutable and remain alive through retirement. */
#ifndef MU1005_CONGO_FIRST_START_H
#define MU1005_CONGO_FIRST_START_H
#include "congo_daemon_start.h"
#include "congo_profile.h"
#include "congo_native_wire.h"
typedef struct {
 MuCongoDaemonStart daemon;
 CongoDirectStart bt;
 MuBtNotifyBinding notify;
 MuBtQueuePulseBinding queue;
 Au98DispatchPolicy original_policy;
 unsigned admission; /* atomic: once revoked, never re-enable */
 unsigned ticks;
 int phase;
} MuCongoFirstStart;
int mu_congo_first_begin(MuCongoFirstStart*,const MuCongoDaemonConfig*,
 const MuBtNotifyBinding*,const MuBtQueuePulseBinding*,unsigned,uint64_t);
/* 0 pending, 1 queued to real AO (NOT connected), -1 terminal. */
int mu_congo_first_tick(MuCongoFirstStart*,uint64_t,int(*)(void*),void*);
/* Caller must arrange actual controlled child shutdown after owner retirement.
 * No forced kill or reset. 1 children still live, 0 retired, -1 uncertain. */
int mu_congo_first_retire(MuCongoFirstStart*,int(*)(void*),void*);
/* Manual stop: real native owner retired first, then independently proven
 * hardware/receiver quiescence, then bounded direct child stop. 0 means
 * children gone only, never OEM restore or authenticated session. */
int mu_congo_first_stop_tick(MuCongoFirstStart*,uint64_t,int(*)(void*),int(*)(void*),void*);
/* Exact build selection before either child starts. Existing native
 * admission and hardware/receiver lifetime gates remain mandatory.
 * Automatic entry for a caller with a genuine original-image provider. */
static inline int mu_congo_first_begin_auto(MuCongoFirstStart*s,
 const MuCongoDaemonConfig*c,const MuBtNotifyBinding*n,
 const MuBtQueuePulseBinding*q,unsigned ticks,uint64_t now,
 MuCongoImageDigest digest,void*ctx,size_t*failed){
 if(!mu_congo_select_profile(digest,ctx,failed))return -1;
 return mu_congo_first_begin(s,c,n,q,ticks,now);
}
#endif
