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

/* Reuse the existing SIA3 codec and transaction ledger. No native event
 * is synthesized, and a frame's PID is not proof of its sender. */
static MuSiw2ChildBinding child;
static int child_bound;
int mu_siw2_bind_child(const MuSiw2ChildBinding*p){
 if(!initialized||inside||child_bound||!p||!p->spawn_verified||!p->event_verified||
    b.owner_verified(b.ctx)!=1)return -1;
 child=*p;child_bound=1;return 0;
}
int mu_siw2_note_child_started(uint32_t session,uint32_t link,uint32_t pid){
 uint32_t expected_session=0,expected_link=0;
 /* Native spawn can synchronously reenter during ACTIVATE, as in LuKa.
  * No other thread may call this entry. */
 if(!initialized||!child_bound||pid<=1||pid>INT32_MAX||!session||!link||
    b.owner_verified(b.ctx)!=1||
    !si_control_child(&expected_session,&expected_link)||
    expected_session!=session||expected_link!=link||
    child.spawn_verified(b.ctx,session,link,pid)!=1||
    b.owner_verified(b.ctx)!=1||
    !si_control_child(&expected_session,&expected_link)||
    expected_session!=session||expected_link!=link)return -1;
 uint32_t existing=si_control_owner_pid();
 if(existing&&existing!=pid)return -1;
 si_control_child_started(session,pid);
 return b.owner_verified(b.ctx)==1&&si_control_owner_pid()==pid?0:-1;
}
int mu_siw2_child_dispatch(int fd,const unsigned char in[SI_CHILD_STATE_SIZE],unsigned char out[SI_WIRE_SIZE]){
 struct si_child_state event;struct si_reply reply;unsigned slot=0;int rc=-1;
 if(!initialized||inside||!child_bound||fd<0||!in||!out||
    b.owner_verified(b.ctx)!=1||!si_child_state_decode(in,SI_CHILD_STATE_SIZE,&event)||
    event.epoch!=si_control_epoch()||event.child!=si_control_owner_pid())return -1;
 inside=1;
 if(child.event_verified(b.ctx,fd,&event)!=1||b.owner_verified(b.ctx)!=1)goto done;
 if(si_control_submit_child_state(&event,&slot,&reply)){
  if(child.event_verified(b.ctx,fd,&event)!=1||b.owner_verified(b.ctx)!=1){
   si_control_reject(slot);goto done;
  }
  si_control_execute(slot,b.ctx);
  si_control_result(slot,&reply);
 }
 if(b.owner_verified(b.ctx)!=1||child.event_verified(b.ctx,fd,&event)!=1)goto done;
 si_wire_reply(&reply,out);rc=0;
done:
 inside=0;return rc;
}
