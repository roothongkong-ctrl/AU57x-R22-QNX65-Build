/* SPDX-License-Identifier: GPL-3.0-only
 * R105.380: outgoing DATA queue adapter. Existing IPC credit accounting is
 * advanced only after the complete converted frame is written. Serialized
 * owner only; control frames deliberately remain pending for lifecycle code.
 */
#ifndef MU1005_CONGO_TX_H
#define MU1005_CONGO_TX_H
#include "congo_stream_bridge.h"
typedef struct {AuRfWire wire;size_t offset;int staged;} CongoTx;
static inline int congo_tx_peek(CongoTx*t,CongoDataBridge*b,const uint8_t**p,size_t*n){
 if(!t||!p||!n||!congo_bridge_live(b))return -1;
 AuIpcStream *ipc=b->ipc;
 if(!t->staged){
  const uint8_t *src;size_t len;
  int r=au_ipc_peek(ipc,&src,&len);
  if(r<=0)return r;
  if(ipc->offset||src!=ipc->outgoing.bytes||len!=ipc->outgoing.len||len<8)return -1;
  if(src[0]!=2)return 2; /* lifecycle frame stays unconsumed */
  if(congo_data_denormalize(&b->map,&ipc->outgoing,&t->wire))return -1;
  t->staged=1;t->offset=0;
 }
 if(!ipc->out_pending||ipc->offset||ipc->outgoing.len!=t->wire.len||
    t->offset>=t->wire.len)return -1;
 *p=t->wire.bytes+t->offset;*n=t->wire.len-t->offset;return 1;
}
static inline int congo_tx_commit(CongoTx*t,CongoDataBridge*b,size_t n){
 if(!t||!t->staged||!congo_bridge_live(b)||!b->ipc->out_pending||
    b->ipc->offset||b->ipc->outgoing.len!=t->wire.len||
    t->offset>=t->wire.len||n>t->wire.len-t->offset)return -1;
 t->offset+=n;
 if(t->offset==t->wire.len){
  if(au_ipc_commit(b->ipc,t->wire.len))return -1;
  t->staged=0;t->offset=0;
 }
 return 0;
}
#endif
