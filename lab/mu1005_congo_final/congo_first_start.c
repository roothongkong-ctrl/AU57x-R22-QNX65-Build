#include "congo_first_start.h"
static int fail(MuCongoFirstStart*s){s->phase=-1;return -1;}
int mu_congo_first_begin(MuCongoFirstStart*s,const MuCongoDaemonConfig*c,
 const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,unsigned ticks,uint64_t now){
 if(!s||s->phase||!n||!q||!ticks||ticks>10000u||
    n->wire_attach||n->ack_daemon_verified||n->worker||n->prepared_fd||
    !n->handoff||n->handoff->state!=AU98_EMPTY||
    !n->daemon_verified||!n->policy.wired_idle||!n->policy.safe_dispatch||
    !n->policy.withdraw_barrier||!n->policy.reclaimed||
    !n->proof.original_image_verified||!n->proof.on_original_iap2_owner||
    !n->owner.owner_ready||!q->enter||!q->leave||!q->owner.read_live||
    !q->owner.owner_ready||n->proof.original_image_verified(n->proof.opaque)!=1||
    n->policy.wired_idle(n->policy.opaque)!=1)return -1;
 if(mu_congo_daemon_begin(&s->daemon,c,now))return -1;
 s->notify=*n;s->queue=*q;s->ticks=ticks;s->phase=1;return 0;
}
int mu_congo_first_tick(MuCongoFirstStart*s,uint64_t now,int(*authorized)(void*),void*ctx){
 if(!s||!authorized||s->phase<1||s->phase>3)return -1;
 if(s->notify.policy.wired_idle(s->notify.policy.opaque)!=1)return fail(s);
 int auth=authorized(ctx);
 if(auth<0||auth>1)return fail(s);
 if(auth!=1)return s->phase==3?fail(s):0;
 int r=mu_congo_daemon_tick(&s->daemon,now);
 if(r<0)return fail(s);
 if(!r)return s->phase==1?0:fail(s);
 if(s->phase==1){
  /* Daemon witness remains independently bound to the exact accepted FD;
   * verified PID/listener alone does not grant native attachment. */
  if(mu_congo_direct_begin(&s->bt,&s->notify,&s->queue,NULL,NULL,s->ticks))
   return fail(s);
  s->phase=2;
 }
 if(s->phase==3)return 1;
 r=mu_direct_bt_poll(&s->bt.start,authorized,ctx);
 if(r<0)return fail(s);
 if(r==1)s->phase=3;
 return r;
}
int mu_congo_first_retire(MuCongoFirstStart*s,int(*retired)(void*),void*ctx){
 if(!s||!s->phase)return -1;
 s->phase=-1;
 if(s->bt.start.worker.running&&mu_direct_bt_retire(&s->bt.start,retired,ctx))return -1;
 return mu_congo_daemon_reap(&s->daemon);
}
