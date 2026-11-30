/* R396: single first-connect startup supervisor. NO INSTALL.
 * Native owner and exact daemon FD witnesses remain mandatory.
 * All input contexts are immutable and remain alive through retirement. */
#ifndef MU1005_CONGO_FIRST_START_H
#define MU1005_CONGO_FIRST_START_H
#include "congo_daemon_start.h"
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
#endif
