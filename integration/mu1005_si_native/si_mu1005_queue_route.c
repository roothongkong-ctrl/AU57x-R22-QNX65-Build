/* SPDX-License-Identifier: GPL-3.0-only */
#include "si_mu1005_queue_route.h"
#include <string.h>
enum { Q_IDLE,Q_BUILD,Q_PENDING,Q_EXEC,Q_DONE,Q_FAILED };
int mu_si_queue_init(MuSiQueueRoute*q,const MuSiQueueOps*o,MuAutoProvider p){
 if(!q||!o||!o->ready||!o->owner||!o->alloc||!o->enqueue||!o->dispose_unsubmitted||
    !p.start||!p.tick||!p.stop)return -1;
#if defined(__QNXNTO__) && defined(__arm__) && UINTPTR_MAX==UINT32_MAX
 if((uintptr_t)o->alloc!=MU_SI_JOB_ALLOC||(uintptr_t)o->enqueue!=MU_SI_JOB_ENQUEUE)return -1;
#endif
 memset(q,0,sizeof *q);q->ops=*o;q->route=p;
 return pthread_mutex_init(&q->lock,NULL)?-1:0;
}
int mu_si_queue_submit(MuSiQueueRoute*q,int op,uint64_t epoch){
 if(!q||!epoch||op<MU_SI_Q_START||op>MU_SI_Q_STOP||q->ops.ready(q->ops.ctx)!=1)return -1;
 pthread_mutex_lock(&q->lock);
 if(q->phase!=Q_IDLE||q->submitting||q->token==UINT32_MAX){pthread_mutex_unlock(&q->lock);return -1;}
 q->phase=Q_BUILD;q->submitting=1;q->token++;q->epoch=epoch;q->operation=op;
 pthread_mutex_unlock(&q->lock);
 uint32_t *job=q->ops.alloc();
 if(!job||job[0]!=MU_SI_JOB_VPTR||q->ops.ready(q->ops.ctx)!=1){
  if(job)q->ops.dispose_unsubmitted(job);
  pthread_mutex_lock(&q->lock);q->phase=Q_FAILED;q->submitting=0;pthread_mutex_unlock(&q->lock);return -1;
 }
 /* Reuse LuKa's exact native FakeConnect fields, R570 confirms same offsets.
  * Private opcode may only be submitted when actual dispatch is installed. */
 job[2]=1u;job[7]=q->token;job[8]=MU_SI_QUEUE_OPCODE;
 pthread_mutex_lock(&q->lock);q->job=job;q->phase=Q_PENDING;pthread_mutex_unlock(&q->lock);
 int rc=q->ops.enqueue(job,0);
 pthread_mutex_lock(&q->lock);
 q->submitting=0;
 if(rc!=1){q->phase=Q_FAILED;q->job=NULL;}
 pthread_mutex_unlock(&q->lock);
 return rc==1?0:-1;
}
int mu_si_queue_dispatch(MuSiQueueRoute*q,uint32_t*job){
 if(!q||!job)return 0;
 pthread_mutex_lock(&q->lock);
 if(q->phase!=Q_PENDING||q->job!=job){pthread_mutex_unlock(&q->lock);return 0;}
 int op=q->operation;uint64_t epoch=q->epoch;
 int matched=job[0]==MU_SI_JOB_VPTR&&job[2]==1u&&job[7]==q->token&&job[8]==MU_SI_QUEUE_OPCODE;
 q->phase=Q_EXEC;
 pthread_mutex_unlock(&q->lock);
 int result=-1;
 if(matched&&q->ops.ready(q->ops.ctx)==1&&q->ops.owner(q->ops.ctx)==1){
  if(op==MU_SI_Q_START)result=q->route.start(q->route.ctx,epoch);
  else if(op==MU_SI_Q_TICK)result=q->route.tick(q->route.ctx,epoch);
  else if(op==MU_SI_Q_STOP)result=q->route.stop(q->route.ctx,epoch);
 }
 pthread_mutex_lock(&q->lock);
 q->job=NULL;
 if(q->phase==Q_EXEC){q->result=result;q->phase=Q_DONE;}
 pthread_mutex_unlock(&q->lock);
 /* Never forward a private job into ordinary stock FakeConnect handling. */
 return 1;
}
int mu_si_queue_take(MuSiQueueRoute*q,int*out){
 if(!q||!out)return -1;
 pthread_mutex_lock(&q->lock);
 int rc=0;
 if(q->phase==Q_FAILED)rc=-1;
 else if(q->phase==Q_DONE&&!q->submitting){*out=q->result;q->phase=Q_IDLE;rc=1;}
 pthread_mutex_unlock(&q->lock);return rc;
}
