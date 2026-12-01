/* SPDX-License-Identifier: GPL-3.0-only
 * LuKa si_adapter.c enqueue_adapter_job, pinned 20c94f51: native allocation,
 * AO at +8, token at +28, opcode at +32, native mediator owns disposal.
 * MU1005 addresses from R570/R567, not donor addresses. REVIEW ONLY. */
#ifndef MU1005_SI_QUEUE_ROUTE_H
#define MU1005_SI_QUEUE_ROUTE_H
#include <pthread.h>
#include "si_mu1005_discovered_route.h"
#define MU_SI_JOB_ALLOC 0x1299d8u
#define MU_SI_JOB_ENQUEUE 0x1417ccu
#define MU_SI_JOB_DISPATCH 0x129234u
#define MU_SI_JOB_DELETE 0x1295e8u
#define MU_SI_JOB_VPTR 0x1c0060u
#define MU_SI_JOB_BYTES 40u
#define MU_SI_QUEUE_OPCODE 0x1001u
enum { MU_SI_Q_START=1,MU_SI_Q_TICK=2,MU_SI_Q_STOP=3 };
typedef struct {
 void *ctx;
 /* Independently verify exact live image, genuine queue ABI, dispatch
  * registration, original owner lifetime and mediator rejection disposal.
  * No default provider or fake production attestation. */
 int (*ready)(void*);
 int (*owner)(void*);
 uint32_t *(*alloc)(void);
 int (*enqueue)(uint32_t*,int);
 void (*dispose_unsubmitted)(uint32_t*);
} MuSiQueueOps;
typedef struct {
 pthread_mutex_t lock;
 MuSiQueueOps ops;
 MuAutoProvider route;
 uint32_t *job,token;
 uint64_t epoch;
 int operation,phase,result,submitting;
} MuSiQueueRoute;
/* Caller keeps queue and route alive through all native callbacks.
 * Producer and native dispatch must be separate verified contexts.
 * The mutex protects mailbox state, not native object lifetime. */
int mu_si_queue_init(MuSiQueueRoute*,const MuSiQueueOps*,MuAutoProvider);
int mu_si_queue_submit(MuSiQueueRoute*,int,uint64_t);
/* Called only by the original dispatcher; 0 means stock pass-through. */
int mu_si_queue_dispatch(MuSiQueueRoute*,uint32_t*);
int mu_si_queue_take(MuSiQueueRoute*,int*);
#endif
