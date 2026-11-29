/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_DIRECT_BT_START_H
#define MU1005_DIRECT_BT_START_H
#include <stddef.h>
#include "bt_startup_watch.h"
/* Direct R45 receiver consumes existing port 57342. No donor child, SIW2
 * or inherited ACK protocol. All referenced OEM proof contexts remain
 * valid through retirement. Supervisor functions never run on the AO. */
typedef struct {
 MuBtSocketWorker worker;
 MuBtStartupWatch watch;
 MuBtNotifyBinding notify;
 MuBtQueuePulseBinding queue;
 int prepared_fd,phase;
 unsigned remaining;
} MuDirectBtStart;
/* Caller supplies real OEM startup and receiver identity. No claim of a
 * paired phone is required to open the control connection. */
int mu_direct_bt_begin(MuDirectBtStart*,const MuBtNotifyBinding*,const MuBtQueuePulseBinding*,unsigned);
int mu_direct_bt_poll(MuDirectBtStart*,int(*)(void*),void*);
/* If queue was attempted, retire only after real original AO withdrawal
 * and queue producer/SharedPtr retirement. Proof also excludes callbacks
 * accessing the worker. No process kill and no closing a transferred FD. */
int mu_direct_bt_retire(MuDirectBtStart*,int(*)(void*),void*);
#endif
