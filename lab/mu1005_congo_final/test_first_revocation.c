/* R397 only: supervisor revocation must reach the existing AO binding.
 * Stubbed lifecycle witnesses, no native SDK calls or hardware claims. */
#include "congo_first_start.h"
#include <assert.h>
#include <string.h>
static MuBtNotifyBinding published;
static int owner_retired,hardware_released,worker_stops,stop_calls,reap_calls;
static int auth=1,daemon_result=1,idle=1,withdraw_calls,child_started,revoke_during_tick;
static int yes(void*p){(void)p;return 1;}
static int actual_idle(void*p){(void)p;return idle;}
static int authorized(void*p){(void)p;return auth;}
static int read_no(void*p,uint32_t a,void*b,size_t n){(void)p;(void)a;(void)b;(void)n;return 0;}
static int barrier(void*p,const Inbound*i){(void)p;(void)i;withdraw_calls++;return 1;}
static int fd_ok(void*p,int fd){(void)p;return fd==17;}
static void leave(void*p){(void)p;}
int mu_congo_daemon_begin(MuCongoDaemonStart*s,const MuCongoDaemonConfig*c,uint64_t n){(void)c;s->deadline=n+90000;s->phase=1;return 0;}
int mu_congo_daemon_tick(MuCongoDaemonStart*s,uint64_t n){(void)n;if(child_started){s->phase=2;s->pair=42;}if(revoke_during_tick)auth=0;return daemon_result;}
int mu_congo_daemon_reap(MuCongoDaemonStart*s){s->phase=-1;reap_calls++;return 0;}
static int retired(void*p){(void)p;return owner_retired;}
static int released(void*p){(void)p;return hardware_released;}
int mu_congo_daemon_stop_tick(MuCongoDaemonStart*s,uint64_t now,int(*r)(void*),void*p){(void)now;assert(s->phase==-1&&r(p)==1);stop_calls++;return stop_calls==1?1:0;}
int mu_congo_direct_begin(CongoDirectStart*s,const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,int(*l)(void*,uint32_t),void*p,unsigned t){(void)s;(void)q;(void)l;(void)p;(void)t;published=*n;return 0;}
int mu_direct_bt_poll(MuDirectBtStart*s,int(*a)(void*),void*p){(void)s;(void)a;(void)p;return 1;}
int mu_direct_bt_retire(MuDirectBtStart*s,int(*r)(void*),void*p){assert(r(p)==1);s->worker.running=0;worker_stops++;return 0;}
int main(void){
 MuCongoFirstStart s={0};MuCongoDaemonConfig c={0};Au98Handoff hand={0};
 MuBtNotifyBinding n={0};MuBtQueuePulseBinding q={0};
 n.handoff=&hand;n.policy=(Au98DispatchPolicy){0,yes,actual_idle,barrier,barrier};
 n.proof.original_image_verified=yes;n.proof.on_original_iap2_owner=yes;
 n.owner.owner_ready=yes;n.daemon_verified=fd_ok;
 q.enter=yes;q.leave=leave;q.owner.read_live=read_no;q.owner.owner_ready=yes;
 assert(mu_congo_first_begin(&s,&c,&n,&q,10,100)==0);
 assert(mu_congo_first_tick(&s,101,authorized,0)==1);
 assert(published.policy.wired_idle(published.policy.opaque)==1);
 assert(published.daemon_verified(published.daemon_context,17)==1);
 auth=0;
 assert(mu_congo_first_tick(&s,102,authorized,0)==-1);
 assert(published.policy.wired_idle(published.policy.opaque)==0);
 assert(published.daemon_verified(published.daemon_context,17)==0);
 assert(published.policy.safe_dispatch(published.policy.opaque)==1);
 assert(published.policy.withdraw_barrier(published.policy.opaque,0)==1&&withdraw_calls==1);
 auth=1;
 assert(mu_congo_first_tick(&s,103,authorized,0)==-1);
 assert(published.policy.wired_idle(published.policy.opaque)==0);
 memset(&s,0,sizeof s);auth=0;
 assert(mu_congo_first_begin(&s,&c,&n,&q,10,100)==0);
 assert(mu_congo_first_tick(&s,90100,authorized,0)==-1);
 /* Before any child starts, authorization can legitimately be pending. */
 memset(&s,0,sizeof s);auth=0;daemon_result=0;
 assert(mu_congo_first_begin(&s,&c,&n,&q,10,100)==0);
 assert(mu_congo_first_tick(&s,101,authorized,0)==0);
 /* After pair spawn, losing authority must immediately revoke admission. */
 auth=1;child_started=1;
 assert(mu_congo_first_tick(&s,102,authorized,0)==0);
 assert(s.daemon.pair==42&&s.daemon.phase==2);
 auth=0;
 assert(mu_congo_first_tick(&s,103,authorized,0)==-1);
 assert(s.admission==2u);
 auth=1;
 assert(mu_congo_first_tick(&s,104,authorized,0)==-1);
 /* Authority can also disappear inside the daemon step before publication. */
 memset(&s,0,sizeof s);auth=1;daemon_result=1;child_started=1;revoke_during_tick=1;
 assert(mu_congo_first_begin(&s,&c,&n,&q,10,100)==0);
 assert(mu_congo_first_tick(&s,101,authorized,0)==-1);
 assert(s.admission==2u&&s.bt.start.worker.running==0);
 /* Manual first-link retirement integrates both existing supervisors. */
 s.bt.start.worker.running=1;
 assert(mu_congo_first_stop_tick(&s,105,retired,released,0)==1);
 assert(s.admission==2u&&!worker_stops&&!reap_calls&&!stop_calls);
 owner_retired=1;
 assert(mu_congo_first_stop_tick(&s,106,retired,released,0)==1);
 assert(worker_stops==1&&reap_calls==1&&!stop_calls);
 hardware_released=1;
 assert(mu_congo_first_stop_tick(&s,107,retired,released,0)==1);
 assert(mu_congo_first_stop_tick(&s,108,retired,released,0)==0);
 assert(worker_stops==1&&stop_calls==2);
 return 0;
}
