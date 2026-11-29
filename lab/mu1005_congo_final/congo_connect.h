/* SPDX-License-Identifier: GPL-3.0-only
 * R105.376: donor type4 -> existing stock RFCOMM open on certified owner.
 * R374 producer 0x10b3e0..0x10b440, consumer 0x79e8..0x7a18.
 * Wire MAC is reversed relative to donor internal array; its equivalence
 * to MU1005 SDK order must be established by the live paired-peer provider.
 */
#ifndef MU1005_CONGO_CONNECT_H
#define MU1005_CONGO_CONNECT_H
#include "congo_frame.h"
#include "stock_iap2_request.h"
#include "cp_wcp_autoconnect.h"
#include <string.h>
typedef struct {
 uint32_t generation;
 int attempted;
} CongoConnect;
typedef int (*CongoPeerMap)(void*,uint32_t,const uint8_t[6],uint8_t[6]);
static inline int congo_connect_peer(const CongoHeader*h,const uint8_t*p,uint8_t out[6]){
 unsigned any=0,all=255;
 if(!h||!p||!out||h->type!=4||h->flags||h->length!=6||h->connection)return -1;
 for(unsigned i=0;i<6;i++){any|=p[i];all&=p[i];}
 if(!any||all==255)return -1;
 memcpy(out,p,6);return 0;
}
/* Single-use per fresh owner/session. A native pending/uncertain request
 * may never be retried by receiving another type4 frame. Retirement stays
 * with existing original owner. No implicit MAC byte-order guess. */
static inline int congo_connect_dispatch(CongoConnect*s,const CongoHeader*h,const uint8_t*p,
 MuStockIap2*stock,CongoPeerMap map,void*ctx){
 uint8_t wire[6],sdk[6];
 if(!s||s->attempted||!s->generation||!stock||!map||
    congo_connect_peer(h,p,wire)||map(ctx,s->generation,wire,sdk)!=1)
  return CP_WCP_OPEN_REJECTED;
 s->attempted=1;
 return mu_stock_iap2_open_peer(stock,s->generation,sdk);
}
#endif
