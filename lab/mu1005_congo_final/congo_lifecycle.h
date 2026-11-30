/* SPDX-License-Identifier: GPL-3.0-only
 * R105.381 original CarPlay lifecycle output. R379 main queue_push calls
 * 0x55ac (type1, zero payload) and 0x5740 (type3, zero payload).
 * Do not confuse the Android Auto callback's six-byte type1 with CarPlay.
 * Serialized original owner only; no hardware proof is created here.
 */
#ifndef MU1005_CONGO_LIFECYCLE_H
#define MU1005_CONGO_LIFECYCLE_H
#include "congo_tx.h"
typedef struct {
 CongoTx data;
 uint8_t control[8];
 size_t offset,source_length;
 unsigned kind,phase;
} CongoLifecycleTx;
/* phase 0: not announced; 1: announced; 2: closed. */
static inline int congo_lifecycle_scope(const CongoDataBridge*b,int closed){
 if(!b||!b->ipc||!b->ipc->rf||b->ipc->failed||b->ipc->rf->failed||
    !b->map.connection||!b->map.generation)return 0;
 AuRfIngress*r=b->ipc->rf;
 if(closed)return !r->connected&&b->map.generation!=UINT32_MAX&&r->generation==b->map.generation+1u;
 return congo_bridge_live(b);
}
static inline int congo_lifecycle_peek(CongoLifecycleTx*t,CongoDataBridge*b,const uint8_t**p,size_t*n){
 if(!t||!p||!n||t->phase==2||
    (!congo_lifecycle_scope(b,0)&&!congo_lifecycle_scope(b,1)))return -1;
 AuIpcStream*i=b->ipc;
 if(t->kind==2)return congo_tx_peek(&t->data,b,p,n);
 if(!t->kind){
  const uint8_t*v;size_t len;CongoHeader h;
  int rc=au_ipc_peek(i,&v,&len);
  if(rc<=0)return rc;
  if(i->offset||congo_header_decode(v,len,&h)||h.flags||
     h.connection!=b->map.generation||len!=8u+h.length)return -1;
  if(h.type==2){
   if(t->phase!=1||!congo_lifecycle_scope(b,0))return -1;
   rc=congo_tx_peek(&t->data,b,p,n);
   if(rc==1)t->kind=2;
   return rc;
  }
  if(!((h.type==1&&h.length==6&&t->phase==0&&congo_lifecycle_scope(b,0))||
       (h.type==3&&h.length==0&&t->phase==1&&congo_lifecycle_scope(b,1))))return -1;
  t->kind=h.type;t->source_length=len;t->offset=0;
  h.length=0;h.connection=b->map.connection;
  if(congo_header_encode(&h,t->control,8))return -1;
 }
 if(!congo_lifecycle_scope(b,t->kind==3)||!i->out_pending||i->offset||
    i->outgoing.len!=t->source_length||t->offset>=8)return -1;
 *p=t->control+t->offset;*n=8-t->offset;return 1;
}
static inline int congo_lifecycle_commit(CongoLifecycleTx*t,CongoDataBridge*b,size_t n){
 if(!t||!t->kind||!congo_lifecycle_scope(b,t->kind==3))return -1;
 if(t->kind==2){
  int rc=congo_tx_commit(&t->data,b,n);
  if(!rc&&!t->data.staged)t->kind=0;
  return rc;
 }
 AuIpcStream*i=b->ipc;
 if(!i->out_pending||i->offset||i->outgoing.len!=t->source_length||
    t->offset>=8||n>8-t->offset)return -1;
 t->offset+=n;
 if(t->offset==8){
  if(au_ipc_commit(i,t->source_length))return -1;
  t->phase=t->kind==1?1:2;t->kind=0;t->offset=0;
 }
 return 0;
}
#endif
