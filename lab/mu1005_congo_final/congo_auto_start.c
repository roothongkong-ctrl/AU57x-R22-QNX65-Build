/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#include "congo_auto_start.h"
#include "bt_startup_snapshot.h"
#include <time.h>
#include <errno.h>
static int valid(const MuCongoAutoConfig*c){
 return c&&c->daemon&&c->notify&&c->queue&&c->digest&&c->authorized&&
 c->retired&&c->released&&c->queue->enter&&c->queue->leave&&
 c->queue->owner.read_live&&c->notify->policy.wired_idle&&
 c->notify->proof.original_image_verified;
}
static int ready(const MuCongoAutoConfig*c){
 const MuBtQueuePulseBinding*q=c->queue;
 int r=c->authorized(c->ctx);
 if(r!=1)return r==0?0:-1;
 if(c->notify->proof.original_image_verified(c->notify->proof.opaque)!=1)return -1;
 r=c->notify->policy.wired_idle(c->notify->policy.opaque);
 if(r!=1)return r==0?0:-1;
 r=q->enter(q->lease_context);
 if(r!=1)return r==0?0:-1;
 uint32_t service=0;
 if(mu_bt_sdk_lifecycle_sites(q->owner.read_live,q->owner.opaque))
  service=mu_bt_sdk_service_address(q->owner.read_live,q->owner.opaque);
 q->leave(q->lease_context);
 if(!service||(q->owner.services_address&&service!=q->owner.services_address))return 0;
 r=c->authorized(c->ctx);
 return r==1?1:r==0?0:-1;
}
/* All terminal supervisor faults must close the already published wireless
 * gate, even when the clock or cleanup witnesses cannot be trusted.
 * Keep owner contexts and children intact for verified retirement. */
static void close_admission(MuCongoAutoStart*s){
 if(s->first.phase)__sync_lock_test_and_set(&s->first.admission,2u);
}
static int terminal(MuCongoAutoStart*s){
 close_admission(s);s->phase=-1;s->result=-1;return -1;
}
static int stopping(MuCongoAutoStart*s,uint64_t now,int why){
 close_admission(s);
 s->result=why;
 if(!s->first.phase){s->phase=why<0?-1:4;return why<0?-1:2;}
 if(now>UINT64_MAX-15000u)return terminal(s);
 s->phase=3;s->stop_deadline=now+15000u;return 0;
}
int mu_congo_auto_start_tick(MuCongoAutoStart*s,const MuCongoAutoConfig*c,uint64_t now,int stop){
 if(!s)return -1;
 if(s->phase==4)return 2;
 if(s->phase<0)return -1;
 if(!valid(c)||(stop!=0&&stop!=1)||(s->phase&&now<s->last_now))return terminal(s);
 s->last_now=now;
 if(!s->phase){
  if(now>UINT64_MAX-90000u)return terminal(s);
  s->deadline=now+90000u;s->phase=1;
 }
 if(stop&&s->phase!=3){int r=stopping(s,now,0);if(r)return r;}
 if(s->phase==1){
  if(now>=s->deadline)return terminal(s);
  int r=ready(c);
  if(r<0)return terminal(s);
  if(!r)return 0;
  /* This is the only begin call: fingerprint match and real daemon startup
   * use the already integrated R515 controller. */
  if(mu_congo_first_begin_auto(&s->first,c->daemon,c->notify,c->queue,
    500u,now,c->digest,c->digest_ctx,&s->failed_image)!=0)return terminal(s);
  s->phase=2;
 }
 if(s->phase==2){
  int r=mu_congo_first_tick(&s->first,now,c->authorized,c->ctx);
  if(r>=0){if(r==1)s->result=1;return r;}
  if(stopping(s,now,-1)<0)return -1;
 }
 if(s->phase!=3||now>=s->stop_deadline)return terminal(s);
 int r=mu_congo_first_stop_tick(&s->first,now,c->retired,c->released,c->ctx);
 if(r<0)return terminal(s);
 if(r)return 0;
 if(s->result<0)return terminal(s);
 s->phase=4;return 2;
}
static int millis(uint64_t*out){
 struct timespec t;
 if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;
 /* QNX 6.5 time_t is unsigned 32-bit; the cast also rejects negative
  * seconds on signed-time_t hosts without a target-specific comparison. */
 uint64_t sec=(uint64_t)t.tv_sec;
 uint64_t ns=(uint64_t)t.tv_nsec;
 if(sec>(UINT64_MAX-999u)/1000u||ns>=1000000000u)return -1;
 *out=sec*1000u+ns/1000000u;return 0;
}
int mu_congo_auto_start_run(MuCongoAutoStart*s,const MuCongoAutoConfig*c,int(*stop)(void*),void*ctx){
 if(!s)return -1;
 if(!stop)return terminal(s);
 for(;;){
  uint64_t now;int request=stop(ctx);
  if(millis(&now)||request<0||request>1)return terminal(s);
  int r=mu_congo_auto_start_tick(s,c,now,request);
  if(r<0||r==2)return r;
  struct timespec delay={0,20000000L},left;
  while(nanosleep(&delay,&left)!=0){
   if(errno!=EINTR)return terminal(s);
   delay=left;
  }
 }
}
