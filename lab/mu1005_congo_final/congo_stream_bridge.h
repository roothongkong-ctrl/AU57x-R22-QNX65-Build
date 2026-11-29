/* SPDX-License-Identifier: GPL-3.0-only
 * DATA-only bridge for one independently established session.
 * Does not establish a Bluetooth link, claim MFi or handle control frames.
 */
#ifndef MU1005_CONGO_STREAM_BRIDGE_H
#define MU1005_CONGO_STREAM_BRIDGE_H
#include "congo_data.h"
#include "mu1005_ipc_stream.h"
typedef struct {
 CongoStream stream;
 CongoDataMap map;
 AuIpcStream *ipc;
} CongoDataBridge;
static inline int congo_bridge_live(const CongoDataBridge *b){
 return b&&b->ipc&&b->ipc->rf&&!b->stream.failed&&!b->ipc->failed&&
  !b->ipc->rf->failed&&b->ipc->rf->connected&&
  b->map.connection&&b->map.generation==b->ipc->rf->generation;
}
static inline int congo_bridge_init(CongoDataBridge *b,AuIpcStream *ipc,
 uint32_t connection,uint32_t generation){
 if(!b||b->ipc||!ipc||!ipc->rf||ipc->failed||ipc->rf->failed||
    !ipc->rf->connected||!connection||!generation||
    ipc->rf->generation!=generation||ipc->rf->completion_ack_enabled)return -1;
 b->map.connection=connection;b->map.generation=generation;b->ipc=ipc;
 return 0;
}
static inline int congo_bridge_sink(void *ctx,const CongoHeader *h,const uint8_t *p){
 CongoDataBridge *b=ctx;
 AuRfWire w;
 if(!congo_bridge_live(b)||congo_data_normalize(&b->map,h,p,&w))return -1;
 return au_ipc_feed(b->ipc,w.bytes,w.len);
}
/* A fragmented DATA frame stays bound to its initial generation.
 * Non-DATA is rejected, not interpreted as an ACK or a new connection. */
static inline int congo_bridge_feed(CongoDataBridge *b,const uint8_t *p,size_t n){
 if(!congo_bridge_live(b))return -1;
 if(congo_stream_feed(&b->stream,p,n,congo_bridge_sink,b)){
  au_ipc_socket_lost(b->ipc);return -1;
 }
 return 0;
}
#endif
