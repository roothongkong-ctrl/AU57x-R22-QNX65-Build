/* SPDX-License-Identifier: GPL-3.0-only */
#include "siw2_bridge.h"
static MuSiw2Binding b;
static int initialized,inside;
int mu_siw2_bind(const MuSiw2Binding*p,uint64_t epoch){
 if(initialized||!p||!epoch||!p->owner_verified||!p->peer_verified||
    !p->ops.snapshot||!p->ops.upsert||!p->ops.remove||!p->ops.activate||
    !p->ops.cancel||!p->ops.alive||!p->ops.child_state||
    p->owner_verified(p->ctx)!=1)return -1;
 b=*p;
 si_control_init(epoch,&b.ops);
 initialized=1;return 0;
}
int mu_siw2_dispatch(int fd,const unsigned char in[SI_WIRE_SIZE],unsigned char out[SI_WIRE_SIZE]){
 struct si_request req;struct si_reply reply;unsigned slot=0;
 if(!initialized||inside||fd<0||!in||!out||b.owner_verified(b.ctx)!=1||
    !si_wire_decode(in,&req)||b.peer_verified(b.ctx,fd,&req)!=1)return -1;
 inside=1;
 int rc=-1;
 if(b.owner_verified(b.ctx)!=1||b.peer_verified(b.ctx,fd,&req)!=1)goto done;
 /* Reuse the exact upstream request ledger. An identical retried frame
  * obtains its retained result without repeating the native action. */
 if(si_control_submit(&req,&slot,&reply)){
  if(b.owner_verified(b.ctx)!=1||b.peer_verified(b.ctx,fd,&req)!=1){
   si_control_reject(slot);goto done;
  }
  si_control_execute(slot,b.ctx);
  si_control_result(slot,&reply);
 }
 if(b.owner_verified(b.ctx)!=1||b.peer_verified(b.ctx,fd,&req)!=1)goto done;
 si_wire_reply(&reply,out);rc=0;
done:
 inside=0;return rc;
}
int mu_siw2_tick(void){
 if(!initialized||inside||b.owner_verified(b.ctx)!=1)return -1;
 inside=1;si_control_tick(b.ctx);inside=0;
 return b.owner_verified(b.ctx)==1?0:-1;
}
