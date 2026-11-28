/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#include "stock_reconnect.h"
#include "bt_notify_bridge.h"
#include <time.h>
int mu_stock_reconnect_step(MuPairedStart*s,int ready,uint64_t now){
 if(!s||!s->snapshot||!s->bt.ops.wired_idle_verified)return CP_WCP_INVALID;
 struct cp_wcp_autoconnect*b=&s->bt;
 /* Always service original USB priority and any outstanding cancel. */
 if(b->state==CP_WCP_RESTORE_PENDING||
    b->ops.wired_idle_verified(s->ctx)!=1)
  return mu_paired_start_tick(s,now);
 if(ready!=1){
  if(b->state!=CP_WCP_IDLE&&b->state!=CP_WCP_BLOCKED){
   uint32_t gen=0;
   /* A confirmed withdrawal of the iAP2 transport is not an ACL
    * disconnect. Preserve the current bonded ACL as a retry candidate.
    * An unknown publication status never grants a fresh retry. The
    * existing paired-start path checks actual old release, wired idle,
    * peer generation and absence of a still-connected iAP2 channel. */
   if(ready==0&&s->snapshot(s->ctx,&gen)==1&&gen&&gen==b->generation)
    s->resume_generation=gen;
   else
    s->resume_generation=0;
   return cp_wcp_bt_abort(b,b->generation,1);
  }
  return CP_WCP_WAIT;
 }
 /* No stock ACL connect call: wait for the existing paired phone.
  * Only then can the original iAP2 client workflow run. */
 return mu_paired_start_tick(s,now);
}
static void dispatch(void*v,int ready){
 struct timespec t;
 if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return;
 /* QNX6.5 time_t is unsigned 32-bit; convert before range checks.
  * A negative signed host value also fails the unsigned bound. */
 uint64_t sec=(uint64_t)t.tv_sec,nsec=(uint64_t)t.tv_nsec;
 if(sec>UINT64_MAX/1000u-1u||nsec>=1000000000u)return;
 (void)mu_stock_reconnect_step(v,ready,sec*1000u+nsec/1000000u);
}
int mu_stock_reconnect_bind(MuPairedStart*s){
 if(!s||!s->snapshot||!s->take||!s->released)return -1;
 return mu_bt_notify_set_reconnect(dispatch,s);
}
