/* SPDX-License-Identifier: GPL-3.0-only
 * Host fixture only; no OEM memory, MFi proof or installed hook. */
#include "si_mu1005_queue_route.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint32_t job[10],stock[10],*posted;
static int allowed=1,owner=1,called,disposed,accept=1;
static int ready(void*c){(void)c;return allowed;}
static int own(void*c){(void)c;return owner;}
static uint32_t *allocate(void){memset(job,0,sizeof job);job[0]=MU_SI_JOB_VPTR;return job;}
static int enqueue(uint32_t*p,int oob){assert(!oob);posted=p;return accept;}
static void dispose(uint32_t*p){assert(p==job);disposed++;}
static int run(void*c,uint64_t e){(void)c;assert(e==7);called++;return 17;}
int main(void){
 MuSiQueueRoute q;
 MuSiQueueOps ops={NULL,ready,own,allocate,enqueue,dispose};
 MuAutoProvider route={NULL,NULL,run,run,run};
 assert(!mu_si_queue_init(&q,&ops,route));
 int result=0;
 allowed=0;assert(mu_si_queue_submit(&q,MU_SI_Q_START,7)==-1);
 allowed=1;assert(!mu_si_queue_submit(&q,MU_SI_Q_START,7));
 assert(posted==job&&job[2]==1&&job[7]==1&&job[8]==MU_SI_QUEUE_OPCODE);
 assert(mu_si_queue_submit(&q,MU_SI_Q_TICK,7)==-1);
 assert(!mu_si_queue_dispatch(&q,stock)&&!called);
 assert(!mu_si_queue_take(&q,&result));
 assert(mu_si_queue_dispatch(&q,job)==1&&called==1);
 assert(mu_si_queue_take(&q,&result)==1&&result==17);
 assert(!mu_si_queue_submit(&q,MU_SI_Q_TICK,7));
 owner=0;assert(mu_si_queue_dispatch(&q,job)==1&&called==1);
 assert(mu_si_queue_take(&q,&result)==1&&result==-1);
 owner=1;assert(!mu_si_queue_submit(&q,MU_SI_Q_STOP,7));
 assert(mu_si_queue_dispatch(&q,job)==1&&called==2);
 assert(mu_si_queue_take(&q,&result)==1&&result==17);
 accept=0;assert(mu_si_queue_submit(&q,MU_SI_Q_START,7)==-1);
 assert(mu_si_queue_take(&q,&result)==-1);
 assert(mu_si_queue_submit(&q,MU_SI_Q_START,7)==-1&&!disposed);
 puts("R571_NEW_QUEUE_ADAPTER_HOST_FIXTURE_PASS_NOT_OEM");
 return 0;
}
