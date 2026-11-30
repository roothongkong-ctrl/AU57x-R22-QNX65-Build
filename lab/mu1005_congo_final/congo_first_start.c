#include "congo_first_start.h"
/* Preserve the original owner lifetime/cleanup witnesses even after
 * wireless admission is revoked. Only the wireless gate is latched shut.
 * No cross-thread access to daemon PID, phase or owner SDK storage. */
static int allowed(MuCongoFirstStart*s){return __sync_val_compare_and_swap(&s->admission,0u,0u)==1u;}
static void revoke(MuCongoFirstStart*s){__sync_lock_test_and_set(&s->admission,2u);}
static int fail(MuCongoFirstStart*s){revoke(s);s->phase=-1;return -1;}
static int first_safe(void*v){MuCongoFirstStart*s=v;return s->original_policy.safe_dispatch(s->original_policy.opaque);}
static int first_idle(void*v){MuCongoFirstStart*s=v;return allowed(s)&&s->original_policy.wired_idle(s->original_policy.opaque)==1;}
static int first_withdraw(void*v,const Inbound*i){MuCongoFirstStart*s=v;return s->original_policy.withdraw_barrier(s->original_policy.opaque,i);}
static int first_reclaimed(void*v,const Inbound*i){MuCongoFirstStart*s=v;return s->original_policy.reclaimed(s->original_policy.opaque,i);}
static int first_fd(void*v,int fd){
 MuCongoFirstStart*s=v;
 return allowed(s)&&s->notify.daemon_verified(s->notify.daemon_context,fd)==1&&allowed(s);
}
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
 s->notify=*n;s->queue=*q;s->original_policy=n->policy;s->ticks=ticks;s->phase=1;return 0;
}
int mu_congo_first_tick(MuCongoFirstStart*s,uint64_t now,int(*authorized)(void*),void*ctx){
 if(!s||!authorized||s->phase<1||s->phase>3)return -1;
 if(s->notify.policy.wired_idle(s->notify.policy.opaque)!=1)return fail(s);
 int auth=authorized(ctx);
 if(auth<0||auth>1)return fail(s);
 if(auth!=1){
  /* Pending authorization is only safe before either child starts. */
  if(s->phase!=1||s->daemon.phase!=1||s->daemon.pair>0||s->daemon.daemon>0||
     now>=s->daemon.deadline)return fail(s);
  return 0;
 }
 int r=mu_congo_daemon_tick(&s->daemon,now);
 if(r<0)return fail(s);
 /* The daemon tick can start a child or check listeners. Revalidate the
  * original authority before publishing or continuing that startup. */
 if(s->notify.policy.wired_idle(s->notify.policy.opaque)!=1||authorized(ctx)!=1)
  return fail(s);
 if(!r)return s->phase==1?0:fail(s);
 if(s->phase==1){
  /* Daemon witness remains independently bound to the exact accepted FD;
   * verified PID/listener alone does not grant native attachment. */
  MuBtNotifyBinding binding=s->notify;
  binding.policy=(Au98DispatchPolicy){s,first_safe,first_idle,first_withdraw,first_reclaimed};
  binding.daemon_verified=first_fd;binding.daemon_context=s;
  if(!__sync_bool_compare_and_swap(&s->admission,0u,1u))return fail(s);
  if(mu_congo_direct_begin(&s->bt,&binding,&s->queue,NULL,NULL,s->ticks))
   return fail(s);
  s->phase=2;
 }
 if(s->phase==3)return 1;
 if(now>=s->daemon.deadline)return fail(s);
 r=mu_direct_bt_poll(&s->bt.start,authorized,ctx);
 if(r<0)return fail(s);
 if(r==1)s->phase=3;
 return r;
}
int mu_congo_first_retire(MuCongoFirstStart*s,int(*retired)(void*),void*ctx){
 if(!s||!s->phase)return -1;
 revoke(s);s->phase=-1;
 if(s->bt.start.worker.running&&mu_direct_bt_retire(&s->bt.start,retired,ctx))return -1;
 return mu_congo_daemon_reap(&s->daemon);
}

/* Manual first-link stop: withdraw native transport before stopping the
 * exact wireless children. Never infer OEM release from a process snapshot.
 * Supervisor thread only; caller keeps all owner contexts alive. */
int mu_congo_first_stop_tick(MuCongoFirstStart*s,uint64_t now,
 int(*retired)(void*),int(*released)(void*),void*ctx){
 if(!s||!s->phase||!retired||!released)return -1;
 revoke(s);s->phase=-1;
 if(retired(ctx)!=1)return 1;
 if(s->bt.start.worker.running&&mu_direct_bt_retire(&s->bt.start,retired,ctx))return -1;
 /* Reaping only checks direct children; does not signal any process. */
 if(mu_congo_daemon_reap(&s->daemon)<0)return -1;
 if(released(ctx)!=1)return 1;
 return mu_congo_daemon_stop_tick(&s->daemon,now,released,ctx);
}
