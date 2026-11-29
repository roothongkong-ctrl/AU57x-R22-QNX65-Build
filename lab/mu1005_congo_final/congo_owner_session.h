/* SPDX-License-Identifier: GPL-3.0-only
 * R105.377: serialized owner dispatcher for one independently verified
 * Congo peer session. No socket thread may call this directly. No hardware
 * authentication, pairing, or native retirement is synthesized here.
 */
#ifndef MU1005_CONGO_OWNER_SESSION_H
#define MU1005_CONGO_OWNER_SESSION_H
#include "congo_connect.h"
#include "congo_stream_bridge.h"
typedef struct {
 void *ctx;
 int (*on_owner)(void *);
 int (*wired_idle)(void *);
 int (*link_matches)(void *,uint32_t,uint32_t,uint32_t);
 CongoPeerMap map;
 MuStockIap2 *stock;
} CongoOwnerOps;
typedef struct {
 CongoOwnerOps ops;
 CongoConnect connect;
 CongoStream stream;
 CongoDataBridge data;
 int pending,revoked;
} CongoOwnerSession;
static inline int congo_owner_ok(const CongoOwnerSession *s){
 return s&&s->ops.on_owner&&s->ops.on_owner(s->ops.ctx)==1;
}
static inline int congo_owner_revoke(CongoOwnerSession *s){
 if(!congo_owner_ok(s))return -1;
 s->revoked=1;
 /* Only abort this exact session's software queue. Native retirement is
  * still the original owner's responsibility; never reuse an SDK buffer. */
 if(s->data.ipc&&s->data.ipc->rf&&
    s->data.map.generation==s->data.ipc->rf->generation)
  au_ipc_socket_lost(s->data.ipc);
 return -1;
}
static inline int congo_owner_init(CongoOwnerSession *s,const CongoOwnerOps *o,uint32_t acl){
 if(!s||s->ops.on_owner||!o||!acl||!o->on_owner||!o->wired_idle||
    !o->link_matches||!o->map||!o->stock||
    o->on_owner(o->ctx)!=1||o->wired_idle(o->ctx)!=1)return -1;
 s->ops=*o;s->connect.generation=acl;return 0;
}
/* ACL generation and actual RF generation are separate namespaces.
 * Only a real native link observation may bind the DATA path. */
static inline int congo_owner_bind(CongoOwnerSession *s,AuIpcStream *ipc,
 uint32_t connection,uint32_t rf_generation){
 if(!congo_owner_ok(s)||s->revoked||!s->pending||
    s->ops.wired_idle(s->ops.ctx)!=1||
    s->ops.link_matches(s->ops.ctx,s->connect.generation,connection,rf_generation)!=1)return -1;
 return congo_bridge_init(&s->data,ipc,connection,rf_generation);
}
static inline int congo_owner_sink(void *v,const CongoHeader *h,const uint8_t *p){
 CongoOwnerSession *s=v;
 if(!congo_owner_ok(s)||s->revoked||s->ops.wired_idle(s->ops.ctx)!=1)return -1;
 if(h->type==4){
  if(s->pending||s->data.ipc)return -1;
  int r=congo_connect_dispatch(&s->connect,h,p,s->ops.stock,s->ops.map,s->ops.ctx);
  if(r==CP_WCP_OPEN_PENDING||r==CP_WCP_OPEN_UNCERTAIN)s->pending=1;
  return r==CP_WCP_OPEN_PENDING?0:-1;
 }
 if(h->type!=2||!s->data.ipc||
    s->ops.link_matches(s->ops.ctx,s->connect.generation,s->data.map.connection,s->data.map.generation)!=1)return -1;
 return congo_bridge_sink(&s->data,h,p);
}
static inline int congo_owner_feed(CongoOwnerSession *s,const uint8_t*p,size_t n){
 if(!congo_owner_ok(s)||s->revoked)return -1;
 if(s->ops.wired_idle(s->ops.ctx)!=1||
    (s->data.ipc&&s->ops.link_matches(s->ops.ctx,s->connect.generation,
       s->data.map.connection,s->data.map.generation)!=1))return congo_owner_revoke(s);
 if(congo_stream_feed(&s->stream,p,n,congo_owner_sink,s))return congo_owner_revoke(s);
 return 0;
}
#endif
