/* R105.385: real native InboundR5 transport boundary, opt-in phone-initiated
 * mode. Connection ID originates from the actual RF generation; one socket
 * lifetime per original native link. No active open on this inbound object.
 * Caller certifies actual daemon FD and provides owner/wired/link guards.
 */
#ifndef MU1005_CONGO_NATIVE_WIRE_H
#define MU1005_CONGO_NATIVE_WIRE_H
#include "congo_socket.h"
#include "direct_bt_start.h"
typedef struct {
 CongoOwnerSession owner;
 CongoSocket socket;
 void *proof;
 int (*owner_live)(void*);
 int (*wired_idle)(void*);
 int (*daemon_fd)(void*,int);
 int (*link_live)(void*,uint32_t);
 int fd,initialized;
} CongoNativeWire;
static inline int cnw_owner(void*v){CongoNativeWire*w=v;return w->owner_live(w->proof);}
static inline int cnw_idle(void*v){CongoNativeWire*w=v;return w->wired_idle(w->proof);}
static inline int cnw_link(void*v,uint32_t acl,uint32_t conn,uint32_t gen){
 CongoNativeWire*w=v;uint32_t actual=0;
 return conn==gen&&mu_bt_native_link_identity(gen,&actual)==1&&actual==acl&&w->link_live(w->proof,gen)==1;
}
static inline int cnw_fd(void*v,int fd){CongoNativeWire*w=v;return w->fd==fd&&w->daemon_fd(w->proof,fd)==1;}
static inline int congo_native_witness(void*v,int fd){
 CongoNativeWire*w=v;
 return w&&w->owner_live&&w->wired_idle&&w->daemon_fd&&w->link_live&&
  w->owner_live(w->proof)==1&&w->wired_idle(w->proof)==1&&w->daemon_fd(w->proof,fd)==1;
}
/* Inbound-only mode does not consume any donor connect-out request: no
 * active request is submitted through an unrelated native descriptor.
 * Before original RF connection, detect socket loss and leave RX queued.
 * After original event, R381 announces the actual native generation. */
static inline int congo_native_wire_step(void*v,AuIpcStream*i,int fd){
 CongoNativeWire*w=v;
 if(!congo_native_witness(v,fd)||!i||!i->rf||i->failed||i->rf->failed||
    i->rf->completion_ack_enabled)return -1;
 if(!w->initialized){
  struct pollfd p={fd,0,0};
  if(poll(&p,1,0)<0&&errno!=EINTR)return -1;
  if(p.revents&(POLLERR|POLLHUP|POLLNVAL))return -1;
  if(!i->rf->connected)return i->rf->generation?-1:0;
  uint32_t g=i->rf->generation,association=0;
  if(!g||mu_bt_native_link_identity(g,&association)!=1||!association||w->link_live(w->proof,g)!=1)return -1;
  w->fd=fd;
  /* Use the real native inbound event as the bind witness. Do not invoke
   * congo_owner_init's outbound open path or fabricate a paired ACL. */
  w->owner.ops.ctx=w;w->owner.ops.on_owner=cnw_owner;w->owner.ops.wired_idle=cnw_idle;
  w->owner.ops.link_matches=cnw_link;w->owner.connect.generation=association;
  if(congo_bridge_init(&w->owner.data,i,g,g)||
     congo_socket_init(&w->socket,&w->owner,fd,cnw_fd,w))return -1;
  w->initialized=1;
 }
 if(w->owner.data.ipc!=i||w->fd!=fd)return -1;
 return congo_socket_step(&w->socket)<0?-1:0;
}
/* Caller retains this storage until certified native and queue retirement.
 * Reuse the existing worker and original AO startup; no new native hook.
 * Optional link_proof is supplemental; actual native association is required. */
typedef struct {
 MuDirectBtStart start;
 CongoNativeWire wire;
 MuBtNotifyBinding original;
 int (*link_proof)(void*,uint32_t);
 void *link_context;
} CongoDirectStart;
int mu_congo_direct_begin(CongoDirectStart*,const MuBtNotifyBinding*,
 const MuBtQueuePulseBinding*,int(*)(void*,uint32_t),void*,unsigned);
#endif
