/* SPDX-License-Identifier: GPL-3.0-only */
#include "auto_routes.h"
#include <string.h>
static int provider_ok(const MuAutoProvider*p){return p->probe&&p->start&&p->tick&&p->stop;}
static int owner(const MuAutoRoutes*s){return s->ops.owner(s->ops.ctx)==1;}
static MuAutoProvider *provider(MuAutoRoutes*s,unsigned r){return r==MU_ROUTE_SI?&s->ops.stock:&s->ops.backup;}
static int complete(MuAutoRoutes*s){return s->ops.clean(s->ops.ctx)==1&&owner(s);}
int mu_auto_init(MuAutoRoutes*s,const MuAutoOps*o,unsigned timeout_ms){
 if(!s||!o||s->initialized||timeout_ms<1000||timeout_ms>120000||
    !o->owner||!o->wired_idle||!o->clean||!o->connected||
    !provider_ok(&o->stock)||!provider_ok(&o->backup)||o->owner(o->ctx)!=1)return -1;
 memset(s,0,sizeof *s);s->ops=*o;s->timeout_ms=timeout_ms;
 mu_route_init(&s->select,MU_ROUTE_SI|MU_ROUTE_DIRECT,0);s->initialized=1;return 0;
}
int mu_auto_tick(MuAutoRoutes*s,uint64_t now,uint64_t next_epoch){
 if(!s||!s->initialized||!now||now<s->last||now>UINT64_MAX-s->timeout_ms||!owner(s))return -1;
 s->last=now;MuRouteSelect*r=&s->select;int idle=s->ops.wired_idle(s->ops.ctx);
 if(!owner(s)||idle<0||idle>1)return -1; /* unknown is NOT permission */
 if(!idle&&r->state!=MU_ROUTE_RESTORE&&r->state!=MU_ROUTE_WIRED)mu_route_usb(r);
 if(r->state==MU_ROUTE_RESTORE){
  MuAutoProvider*p=provider(s,r->active);
  if(p->stop(p->ctx,r->epoch)!=1||!owner(s)||!complete(s))return 0;
  idle=s->ops.wired_idle(s->ops.ctx);
  if((idle!=0&&idle!=1)||!owner(s))return 0;
  if(mu_route_restored(r,r->active,r->epoch,1,idle)<0)return -1;
  return 0; /* backup can begin only on a subsequent owner tick */
 }
 if(r->state==MU_ROUTE_WIRED){
  if(idle&&complete(s))mu_route_restored(r,0,r->last_epoch,1,1);
  return 0;
 }
 if(r->state==MU_ROUTE_EXHAUSTED)return -2;
 if(r->state==MU_ROUTE_TRIAL||r->state==MU_ROUTE_CONNECTED){
  unsigned a=r->active;uint64_t e=r->epoch;MuAutoProvider*p=provider(s,a);
  int rc=p->tick(p->ctx,e);
  if(!owner(s))return -1;
  int seen=rc==1?s->ops.connected(s->ops.ctx,a,e):0;
  if(!owner(s))return -1;
  if(rc==1&&seen==1){mu_route_result(r,a,e,1,1);return 1;}
  if(rc<0||(r->state==MU_ROUTE_TRIAL&&now>=s->deadline)||r->state==MU_ROUTE_CONNECTED){
   mu_route_result(r,a,e,-1,0);return 0;
  }
  return 0;
 }
 if(r->state!=MU_ROUTE_IDLE||!idle||!complete(s))return 0;
 unsigned remaining=r->enabled&~r->failed;
 unsigned a=remaining&MU_ROUTE_SI?MU_ROUTE_SI:remaining&MU_ROUTE_DIRECT?MU_ROUTE_DIRECT:0;
 if(!a)return -2;
 MuAutoProvider*p=provider(s,a);int ready=p->probe(p->ctx);
 if(!owner(s))return -1;
 if(ready==MU_AUTO_INCOMPATIBLE){
  if(complete(s)&&s->ops.wired_idle(s->ops.ctx)==1&&owner(s))
   mu_route_unavailable(r,a,1,1);
  return 0;
 }
 if(ready!=MU_AUTO_READY)return 0;
 if(!complete(s)||s->ops.wired_idle(s->ops.ctx)!=1||!owner(s))return 0;
 if(mu_route_begin(r,next_epoch,a,1)!=a)return 0;
 s->deadline=now+s->timeout_ms;
 int rc=p->start(p->ctx,r->epoch);
 if(!owner(s))return -1;
 /* Even a start error may have touched the original receiver. Always
  * retire it; a timeout alone never permits an overlapping startup. */
 if(rc<0)mu_route_result(r,a,r->epoch,-1,0);
 return 0;
}
