/* SPDX-License-Identifier: GPL-3.0-only */
#include "stock_iap2_request.h"
#include "cp_wcp_autoconnect.h"
#include "native_event.h"
#include <string.h>
static int equal(const MuStockIap2Request*a,const MuStockIap2Request*b){
 return a->generation==b->generation&&a->handler==b->handler&&
  a->descriptor==b->descriptor&&a->scn==b->scn&&a->profile==b->profile&&
  !memcmp(a->peer,b->peer,6);
}
int mu_stock_iap2_request_snapshot(MuStockIap2*s,uint32_t gen,MuStockIap2Request*out){
 MuStockIap2Request a={0},b={0};
 if(!out)return 0;
 memset(out,0,sizeof *out);
 if(!s||!gen||!s->snapshot||!s->wired_idle||!s->rf.cmgr.read_live||
    !s->rf.cmgr.certify||!s->rf.client_ready||s->wired_idle(s->ctx)!=1||
    s->snapshot(s->ctx,gen,&a)!=1||a.generation!=gen||!a.handler||
    (a.handler&3u)||!a.descriptor||(a.descriptor&3u)||
    a.scn<1||a.scn>30||a.profile<1||a.profile>7||
    s->rf.cmgr.certify(s->rf.cmgr.ctx,a.handler)!=1||
    !mu38_stock_bond_present(a.peer,s->rf.cmgr.read_live,s->rf.cmgr.ctx)||
    s->snapshot(s->ctx,gen,&b)!=1||!equal(&a,&b)||
    s->wired_idle(s->ctx)!=1||
    s->rf.cmgr.certify(s->rf.cmgr.ctx,a.handler)!=1)return 0;
 *out=a;return 1;
}
int mu_stock_iap2_open(void*v,uint32_t gen){
 MuStockIap2*s=v;MuStockIap2Request r;
 if(!mu_stock_iap2_request_snapshot(s,gen,&r))return CP_WCP_OPEN_REJECTED;
 /* Existing pinned OEM CMGR getter and RF_OpenClientChannel equivalent
  * verify the actual device and descriptor before issuing native request. */
 return mu1005_rf_client_open(&s->rf,r.handler,r.peer,r.descriptor,r.scn,r.profile);
}

int mu_stock_iap2_open_peer(MuStockIap2*s,uint32_t gen,const uint8_t peer[6]){
 MuStockIap2Request r;
 if(!peer||!mu_stock_iap2_request_snapshot(s,gen,&r)||memcmp(peer,r.peer,6)||
    s->wired_idle(s->ctx)!=1)return CP_WCP_OPEN_REJECTED;
 return mu1005_rf_client_open(&s->rf,r.handler,r.peer,r.descriptor,r.scn,r.profile);
}
