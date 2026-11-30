#include "congo_native_wire.h"
#include "native_binding.h"
/* A concrete ARM link from original resident binder to the new transport.
 * Actual stock owner and exact daemon proof still supplied by caller. */
int mu_congo_native_inbound_attach(const MuBtOwner*o,int fd,CongoNativeWire*w){
 if(!o||!w||w->initialized||congo_native_witness(w,fd)!=1)return -1;
 return mu_bt_native_attach_wire(o,fd,congo_native_witness,congo_native_wire_step,w);
}

/* Existing original owner dispatch adopts the exact prepared socket. */
int mu_congo_native_wire_adopt(const MuBtOwner*o,int fd,int(*verified)(void*,int),void*ctx){
 CongoNativeWire*w=ctx;
 if(!w||w->initialized||!verified||verified(ctx,fd)!=1||congo_native_witness(w,fd)!=1)return -1;
 return mu_bt_native_attach_wire(o,fd,verified,congo_native_wire_step,w);
}

/* Preserve original caller-owned proof contexts, selecting the alternate
 * protocol exactly once before the supervisor publishes a prepared FD. */
static int direct_owner(void*v){
 CongoDirectStart*s=v;
 return s->original.policy.safe_dispatch(s->original.policy.opaque)==1&&
        s->original.owner.owner_ready(s->original.owner.opaque)==1&&
        s->original.proof.on_original_iap2_owner(s->original.proof.opaque)==1;
}
static int direct_idle(void*v){
 CongoDirectStart*s=v;return s->original.policy.wired_idle(s->original.policy.opaque);
}
static int direct_daemon(void*v,int fd){
 CongoDirectStart*s=v;return s->original.daemon_verified(s->original.daemon_context,fd);
}
static int direct_link(void*v,uint32_t g){
 CongoDirectStart*s=v;return s->link_proof?s->link_proof(s->link_context,g):1;
}
/* Same exact FD witness is usable during supervisor staging and owner
 * adoption; owner-thread verification is separately enforced on adoption. */
static int direct_wire_daemon(void*v,int fd){
 CongoNativeWire*w=v;return w&&w->daemon_fd&&w->daemon_fd(w->proof,fd)==1;
}
int mu_congo_direct_begin(CongoDirectStart*s,const MuBtNotifyBinding*n,
 const MuBtQueuePulseBinding*q,int(*link_proof)(void*,uint32_t),void*ctx,unsigned ticks){
 if(!s||s->start.phase||s->wire.initialized||!n||!q||
    n->wire_attach||n->ack_daemon_verified||!n->daemon_verified||
    !n->policy.safe_dispatch||!n->policy.wired_idle||!n->owner.owner_ready||
    !n->proof.on_original_iap2_owner)return -1;
 s->original=*n;s->link_proof=link_proof;s->link_context=ctx;
 s->wire.proof=s;s->wire.owner_live=direct_owner;s->wire.wired_idle=direct_idle;
 s->wire.daemon_fd=direct_daemon;s->wire.link_live=direct_link;
 MuBtNotifyBinding b=*n;
 b.daemon_verified=direct_wire_daemon;b.daemon_context=&s->wire;
 b.wire_attach=mu_congo_native_wire_adopt;
 return mu_direct_bt_begin(&s->start,&b,q,ticks);
}
