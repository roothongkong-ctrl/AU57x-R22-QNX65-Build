/* SPDX-License-Identifier: GPL-3.0-only */
#include "si_mu1005_discovered_route.h"
#include <string.h>
static int current(MuDiscoveredStockRoute*s){
 uint32_t c=0;
 return mu_si_controller_snapshot(&s->reader,&c)==MU_SI_OK&&c==s->controller;
}
static int probe(void*v){
 MuDiscoveredStockRoute*s=v;uint32_t c=0;
 return s->original.probe(s->original.ctx)==1&&
  mu_si_controller_snapshot(&s->reader,&c)==MU_SI_OK;
}
static int configure(void*v,uint64_t epoch,MuSiw2NativeRecords*r,MuSiNotice*n,
 MuSiw2Activation*a,MuSiCancel*c){
 MuDiscoveredStockRoute*s=v;
 if(mu_si_controller_snapshot(&s->reader,&s->controller)!=MU_SI_OK)return 0;
 if(s->original.configure(s->original.ctx,epoch,r,n,a,c)!=1)return 0;
 /* No caller-supplied controller can override the native singleton. */
 return current(s)&&r->controller==s->controller&&n->controller==s->controller&&
  a->controller==s->controller&&c->key.controller==s->controller;
}
static int cleanup(void*v,uint64_t epoch,uint32_t id){
 MuDiscoveredStockRoute*s=v;
 int rc=s->original.cleanup(s->original.ctx,epoch,id);
 if(rc==1)s->controller=0;
 return rc;
}
int mu_discovered_stock_init(MuDiscoveredStockRoute*s,const MuStockRouteOps*o,
 const struct mu_si_reader*r,const char*k,const char*n){
 if(!s||!o||!o->probe||!o->configure||!o->cleanup||!r||!r->read)return -1;
 memset(s,0,sizeof *s);s->original=*o;s->reader=*r;
 MuStockRouteOps wrapped={s,probe,configure,cleanup};
 return mu_stock_route_init(&s->stock,&wrapped,k,n);
}
static int route_probe(void*v){
 MuDiscoveredStockRoute*s=v;
 MuAutoProvider p=mu_stock_route_provider(&s->stock);
 return p.probe(p.ctx);
}
static int route_start(void*v,uint64_t e){
 MuDiscoveredStockRoute*s=v;
 MuAutoProvider p=mu_stock_route_provider(&s->stock);
 return p.start(p.ctx,e);
}
static int route_tick(void*v,uint64_t e){
 MuDiscoveredStockRoute*s=v;
 MuAutoProvider p=mu_stock_route_provider(&s->stock);
 if(!current(s))return -1;
 return p.tick(p.ctx,e);
}
static int route_stop(void*v,uint64_t e){
 MuDiscoveredStockRoute*s=v;
 MuAutoProvider p=mu_stock_route_provider(&s->stock);
 /* The original route's cancellation may call an OEM pointer. Never use
  * a stale pointer; require original provider retirement if it changed. */
 if(s->stock.id&&!current(s))return 0;
 return p.stop(p.ctx,e);
}
MuAutoProvider mu_discovered_stock_provider(MuDiscoveredStockRoute*s){
 return (MuAutoProvider){s,route_probe,route_start,route_tick,route_stop};
}
