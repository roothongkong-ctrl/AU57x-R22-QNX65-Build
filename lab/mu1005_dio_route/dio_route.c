/* SPDX-License-Identifier: GPL-3.0-only */
#include "dio_route.h"
#include <string.h>
#include <unistd.h>
static int owner(MuDioRoute*s){return s->ops.owner(s->ops.ctx,s->epoch)==1;}
static uint64_t now(MuDioRoute*s){
 uint64_t t=s->ops.clock_ms(s->ops.ctx);
 if(!t||t<s->last_ms)return 0;
 s->last_ms=t;return t;
}
static void close_listener(MuDioRoute*s){if(s->listener>=0){close(s->listener);s->listener=-1;}}
static int probe(void*v){MuDioRoute*s=v;return s&&!s->started?s->ops.probe(s->ops.ctx):0;}
static int start(void*v,uint64_t e){
 MuDioRoute*s=v;
 if(!s||s->started||!e||e>UINT32_MAX||e<=s->last_epoch)return -1;
 memset(&s->b,0,sizeof s->b);
 s->epoch=s->last_epoch=(uint32_t)e;s->started=1;s->configured=0;s->stopping=0;s->failed=1;s->listener=-1;
 if(!owner(s)||s->ops.configure(s->ops.ctx,s->epoch,&s->b)!=1||!owner(s))return -1;
 MuDioRouteBinding*b=&s->b;
 if(!b->dio||!b->remote||!b->socket||!b->bridge||!b->remote_owner||
 !b->auto_connect||!b->pipeline||!b->cloud_owner||!b->cloud_owner->wired_idle||
 !b->bridge->session||b->bridge->epoch!=e||b->bridge->session->epoch!=e||
 b->pipeline->bootstrap!=b->bridge->session||b->pipeline->started||
 b->pipeline->stopped||b->dio->child.launch.attempted||
 (b->socket->attached?b->socket->bridge!=b->bridge:(!b->peer_verified||b->bridge->closed||b->bridge->connected||b->bridge->generation||b->bridge->rx_used))||
 b->cloud_owner->wired_idle(b->cloud_owner->ctx)!=1||!owner(s))return -1;
 s->configured=1;
 /* DIRECT no longer requires an already accepted TCP peer. Existing
  * R14 listener is opened once, before the BT connector arrives.
  * This is mutually exclusive with the LuKa daemon's TCP consumer. */
 if(!b->socket->attached){
  s->listener=cp_s4_listener_open();
  if(s->listener<0||!owner(s))return -1;
 }
 s->failed=0;return 0;
}
static int tick(void*v,uint64_t e){
 MuDioRoute*s=v;const MuCprxRemoteEndpoint*ep=NULL;const char*iface=NULL;
 if(!s||!s->started||!s->configured||s->stopping||s->failed||s->epoch!=e||!owner(s))return -1;
 uint64_t t=now(s);if(!t)return -1;
 if(s->listener>=0){
  MuDioRouteBinding*b=&s->b;
  if(b->cloud_owner->wired_idle(b->cloud_owner->ctx)!=1){s->failed=1;return -1;}
  int accepted=cp_s4_listener_accept(s->listener,b->socket,b->bridge,b->peer_verified,b->peer_ctx);
  if(!owner(s)){s->failed=1;return -1;}
  if(accepted==CP_LK_BACKPRESSURE||(accepted==CP_LK_OWNER&&!b->bridge->closed))return 0;
  if(accepted!=CP_LK_OK){s->failed=1;return -1;}
  close_listener(s);
 }
 int rc=s->ops.endpoint(s->ops.ctx,s->epoch,&ep,&iface);
 if(rc<0||!owner(s)||(rc==1&&(!ep||!iface))||(rc==0&&(ep||iface))||rc>1){s->failed=1;return -1;}
 MuDioRouteBinding*b=&s->b;
 rc=mu_si_dio_cloud_tick(b->dio,b->remote,b->socket,b->bridge,b->remote_owner,
 b->auto_connect,b->pipeline,b->cloud_owner,ep,iface,t);
 if(!owner(s)||rc<0){s->failed=1;return -1;}
 /* Reuse first-session proof rather than requiring all media channels. */
 return cp_cloud_remote_session_at(b->pipeline,t)&&owner(s)?1:0;
}
static int stop(void*v,uint64_t e){
 MuDioRoute*s=v;
 if(!s||!s->started||s->epoch!=e||!owner(s))return -1;
 s->stopping=1;
 close_listener(s);
 int r=s->ops.stop_original(s->ops.ctx,s->epoch);
 if(r<0||!owner(s))return -1;
 if(r!=1)return 0;
 if(s->configured){
  MuDioRouteBinding*b=&s->b;struct cp_cloud_pipeline*p=b->pipeline;
  uint64_t t=now(s);if(!t)return -1;
  if(b->socket->attached)cp_s4_socket_abort(b->socket);
  if(p->started){
   if(p->remote_phase&&p->remote_phase!=4){
    /* Never restart an unconfirmed receiver while trying to retire it.
     * The OEM stop callback must handle a partially accepted START. */
    if(p->remote_wired_pending||p->owner.wired_idle(p->owner.ctx)==0){
     (void)cp_cloud_wired_preempt(p);
     (void)cp_cloud_drive_remote_dio(p,t);
    }else if(p->remote_start_confirmed){
     if(p->remote_phase==2)(void)cp_cloud_drive_remote_dio(p,t);
     (void)cp_cloud_remote_graceful_end(p,t);
    }
    if(p->remote_phase!=4)return 0;
   }
   if(b->dio->child.launch.attempted&&mu_si_dio_retire(&b->dio->child,&b->dio->original,e)!=0)return 0;
   if(!p->stopped||(p->remote_phase==4&&!p->remote_teardown_confirmed))
    if(cp_cloud_end(p)!=CP_CLOUD_OK)return 0;
  }else{
   if(b->dio->child.launch.attempted&&mu_si_dio_retire(&b->dio->child,&b->dio->original,e)!=0)return 0;
   cp_s4_revoke(b->bridge->session);
  }
 }
 if(s->ops.restored(s->ops.ctx,s->epoch)!=1||!owner(s))return 0;
 s->started=0;s->epoch=0;s->configured=0;return 1;
}
int mu_dio_route_init(MuDioRoute*s,const MuDioRouteOps*o){
 if(!s||!o||!o->probe||!o->configure||!o->owner||!o->clock_ms||!o->endpoint||!o->stop_original||!o->restored)return -1;
 memset(s,0,sizeof *s);s->ops=*o;s->listener=-1;return 0;
}
MuAutoProvider mu_dio_route_provider(MuDioRoute*s){return (MuAutoProvider){s,probe,start,tick,stop};}
