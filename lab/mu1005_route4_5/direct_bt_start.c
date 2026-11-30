/* SPDX-License-Identifier: GPL-3.0-only */
#include "direct_bt_start.h"
#include <string.h>
int mu_direct_bt_begin(MuDirectBtStart*s,const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,unsigned ticks){
 if(!s||s->phase||s->worker.running||!n||!q||!ticks||ticks>10000u||
 !n->handoff||n->handoff->state!=AU98_EMPTY||n->worker||n->prepared_fd||
 !n->daemon_verified||n->ack_daemon_verified||
 !n->policy.safe_dispatch||!n->policy.wired_idle||!n->policy.withdraw_barrier||!n->policy.reclaimed||
 !n->proof.original_image_verified||n->proof.original_image_verified(n->proof.opaque)!=1||
 n->policy.wired_idle(n->policy.opaque)!=1||
 !q->enter||!q->leave||!q->owner.read_live||!q->owner.owner_ready)return -1;
 memset(s,0,sizeof *s);s->prepared_fd=-1;s->notify=*n;s->queue=*q;s->remaining=ticks;
 s->notify.worker=&s->worker;s->notify.prepared_fd=&s->prepared_fd;
 /* Original notify after() already calls mu_bt_worker_poll and
  * au98_drive_stock_native on the real owner. The worker makes the
  * legacy nonblocking loopback connection, before RFCOMM registration.
  * Do not use the donor's inherited type-4 ACK mode with R45. */
 if(mu_bt_worker_start(&s->worker,57342u)!=0)return -1;
 s->phase=1;return 0;
}
int mu_direct_bt_poll(MuDirectBtStart*s,int(*authorized)(void*),void*ctx){
 if(!s||!authorized||!s->worker.running)return -1;
 if(s->phase==2){
  /* Queue publication is historical. Keep retirement phase intact so
   * the original owner barrier is still mandatory after revocation. */
  return authorized(ctx)==1&&
   s->notify.policy.wired_idle(s->notify.policy.opaque)==1?1:-1;
 }
 if(s->phase!=1)return -1;
 int r=authorized(ctx);
 if(r<0||r>1||s->notify.policy.wired_idle(s->notify.policy.opaque)!=1||!s->remaining){s->phase=3;return -1;}
 --s->remaining;
 if(r==0)return 0;
 r=mu_bt_startup_bootstrap_tick(&s->watch,NULL,1,&s->queue,&s->notify,authorized,ctx);
 if(r==1){s->phase=2;return 1;}
 if(r<0){s->phase=-1;return -1;} /* queue mutation may be ambiguous */
 if(!s->remaining){s->phase=3;return -1;}
 return 0;
}
int mu_direct_bt_retire(MuDirectBtStart*s,int(*retired)(void*),void*ctx){
 if(!s||!s->phase||!s->worker.running)return -1;
 if(s->phase==2||s->phase==-1){
  if(!retired||retired(ctx)!=1)return -1;
  /* Only after the real owner/queue retirement barrier may this supervisor
   * inspect the mailbox. Never release an SDK-owned descriptor here. */
  if(s->notify.handoff->state!=AU98_EMPTY||s->prepared_fd>=0)return -1;
 }
 if(mu_bt_worker_stop(&s->worker)!=0)return -1;
 s->phase=4;return 0; /* original queue is one-shot per process; no rearm */
}
