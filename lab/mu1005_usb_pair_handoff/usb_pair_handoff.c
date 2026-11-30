/* SPDX-License-Identifier: GPL-3.0-only */
#include "usb_pair_handoff.h"
static int same(MuPairedStart*s,uint32_t g){
 uint32_t cur=0;
 return s->snapshot(s->ctx,&cur)==1&&cur==g&&g&&
  s->bt.ops.stock_owner_verified(s->ctx,g)==1&&
  s->bt.ops.paired_acl_verified(s->ctx,g)==1;
}
static int valid(MuPairedStart*s){
 return s&&s->snapshot&&s->released&&s->bt.ops.stock_owner_verified&&
  s->bt.ops.paired_acl_verified&&s->bt.ops.wired_idle_verified;
}
static void retire(MuUsbPairHandoff*h){h->last_cycle=h->cycle;h->armed=0;}
int mu_usb_pair_arm(MuUsbPairHandoff*h,MuPairedStart*s,uint64_t cycle,
 int(*saved)(void*,uint64_t,uint32_t)){
 uint32_t g=0;
 if(!h||!valid(s)||!saved||!cycle)return CP_WCP_INVALID;
 if(h->armed||cycle<=h->last_cycle||cycle<=s->last_usb_cycle)return CP_WCP_STALE;
 if(s->snapshot(s->ctx,&g)!=1||!same(s,g)||
    s->bt.ops.wired_idle_verified(s->ctx)!=0||
    saved(s->ctx,cycle,g)!=1||!same(s,g)||
    s->bt.ops.wired_idle_verified(s->ctx)!=0)return CP_WCP_DENIED;
 h->cycle=cycle;h->generation=g;h->armed=1;
 return CP_WCP_OK;
}
int mu_usb_pair_finish(MuUsbPairHandoff*h,MuPairedStart*s,uint64_t now,
 int(*saved)(void*,uint64_t,uint32_t),int(*ended)(void*,uint64_t,uint32_t)){
 if(!h||!valid(s)||!saved||!ended)return CP_WCP_INVALID;
 if(!h->armed)return CP_WCP_WAIT;
 if(!same(s,h->generation)||saved(s->ctx,h->cycle,h->generation)!=1||
    !same(s,h->generation)){retire(h);return CP_WCP_DENIED;}
 if(s->bt.ops.wired_idle_verified(s->ctx)!=1)return CP_WCP_WAIT;
 int rc=mu_paired_start_usb_ended_for_generation(s,h->cycle,now,h->generation,ended);
 if(rc==CP_WCP_DENIED&&!same(s,h->generation)){retire(h);return rc;}
 if(rc==CP_WCP_OK||rc==CP_WCP_STALE)retire(h);
 return rc;
}
