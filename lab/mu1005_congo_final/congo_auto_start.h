/* SPDX-License-Identifier: GPL-3.0-only
 * Automatic startup worker for the actual Congo first-start controller.
 * Stable storage in the original btstack process. No synthetic OEM owner.
 */
#ifndef MU1005_CONGO_AUTO_START_H
#define MU1005_CONGO_AUTO_START_H
#include "congo_first_start.h"
typedef struct {
 const MuCongoDaemonConfig *daemon;
 const MuBtNotifyBinding *notify;
 const MuBtQueuePulseBinding *queue;
 MuCongoImageDigest digest;
 void *digest_ctx;
 int (*authorized)(void*);
 int (*retired)(void*);
 int (*released)(void*);
 void *ctx;
} MuCongoAutoConfig;
typedef struct {
 MuCongoFirstStart first;
 uint64_t deadline,last_now,stop_deadline;
 size_t failed_image;
 int phase; /* 0 new; 1 waiting; 2 starting/queued; 3 stopping; 4 stopped; -1 retained failure */
 int result; /* 1 queued; -1 failure; 0 pending/normal stop */
} MuCongoAutoStart;
/* Serialized supervisor: run automatically from original startup worker.
 * 0 pending, 1 native queue published (NOT connected), 2 safely stopped,
 * -1 failed; retain context on failure. stop=1 requests real owner withdrawal
 * via the supplied owner retirement/release witnesses, never fake them.
 * Clock is monotonic milliseconds. No external re-initialization mid-run. */
int mu_congo_auto_start_tick(MuCongoAutoStart*,const MuCongoAutoConfig*,uint64_t,int);
/* Worker-only: drives the above at 20ms until stopped or terminal failure.
 * No busy wait, no second child on repeated readiness. The original loader
 * supplies the genuine bindings and stop signal, not a fixture. */
int mu_congo_auto_start_run(MuCongoAutoStart*,const MuCongoAutoConfig*,int(*)(void*),void*);
#endif
