#include "auto_routes.h"
#include <assert.h>
#include <stdio.h>
typedef struct {int probe,start_rc,tick_rc,stop_rc,starts,ticks,stops;uint64_t epoch;} P;
typedef struct{int own,idle,clean,proof;P a,b;} F;
static int owner(void*v){return ((F*)v)->own;}
static int idle(void*v){return ((F*)v)->idle;}
static int clean(void*v){return ((F*)v)->clean;}
static int connected(void*v,unsigned r,uint64_t e){F*f=v;P*p=r==MU_ROUTE_SI?&f->a:&f->b;return f->proof&&p->epoch==e;}
static int probe(void*v){return ((P*)v)->probe;}
static int start(void*v,uint64_t e){P*p=v;p->starts++;p->epoch=e;return p->start_rc;}
static int tick(void*v,uint64_t e){P*p=v;assert(e==p->epoch);p->ticks++;return p->tick_rc;}
static int stop(void*v,uint64_t e){P*p=v;assert(e==p->epoch);p->stops++;return p->stop_rc;}
static void init(MuAutoRoutes*s,F*f){
 MuAutoOps o={f,owner,idle,clean,connected,{&f->a,probe,start,tick,stop},{&f->b,probe,start,tick,stop}};
 assert(!mu_auto_init(s,&o,1000));
}
int main(void){
 F f={.own=1,.idle=1,.clean=1,.a={.probe=1},.b={.probe=1}};MuAutoRoutes s={0};init(&s,&f);
 assert(!mu_auto_tick(&s,1,1)&&f.a.starts==1&&!f.b.starts);
 f.clean=0;assert(!mu_auto_tick(&s,1001,2)&&s.select.state==MU_ROUTE_RESTORE);
 assert(!mu_auto_tick(&s,1002,2)&&f.a.stops==1&&!f.b.starts);
 f.a.stop_rc=1;assert(!mu_auto_tick(&s,1003,2)&&!f.b.starts&&s.select.state==MU_ROUTE_RESTORE);
 f.clean=1;assert(!mu_auto_tick(&s,1004,2)&&s.select.state==MU_ROUTE_IDLE&&f.a.stops==2);
 assert(!mu_auto_tick(&s,1005,1)&&!f.b.starts);
 assert(!mu_auto_tick(&s,1006,2)&&f.b.starts==1&&f.b.epoch==2);
 f.b.tick_rc=1;assert(!mu_auto_tick(&s,1007,3)&&s.select.state==MU_ROUTE_TRIAL);
 f.proof=1;assert(mu_auto_tick(&s,1008,3)==1&&s.select.state==MU_ROUTE_CONNECTED);
 f.idle=0;f.clean=0;assert(!mu_auto_tick(&s,1009,3)&&s.select.state==MU_ROUTE_RESTORE);
 f.b.stop_rc=1;f.clean=1;assert(!mu_auto_tick(&s,1010,3)&&s.select.state==MU_ROUTE_WIRED);
 assert(!mu_auto_tick(&s,1011,3)&&f.a.starts==1&&f.b.starts==1);
 f.idle=1;assert(!mu_auto_tick(&s,1012,3)&&s.select.state==MU_ROUTE_IDLE);
 assert(!mu_auto_tick(&s,1013,3)&&f.a.starts==2);
 f.own=0;assert(mu_auto_tick(&s,1014,4)==-1&&f.a.ticks==1);
 F g={.own=1,.idle=1,.clean=1,.a={.probe=0},.b={.probe=1}};MuAutoRoutes t={0};init(&t,&g);
 assert(!mu_auto_tick(&t,1,1)&&!g.a.starts&&!g.b.starts);
 g.a.probe=-1;assert(!mu_auto_tick(&t,2,1)&&!g.b.starts);
 assert(!mu_auto_tick(&t,3,1)&&g.b.starts==1&&!g.a.starts);
 puts("R105336_ORIGINAL_FIRST_AUTO_FALLBACK_AND_USB_RESTORE_PASS_FIXTURE_ONLY");
 F h={.own=1,.idle=1,.clean=1,.proof=1,.a={.probe=1,.tick_rc=1,.stop_rc=1},.b={.probe=1}};MuAutoRoutes u={0};init(&u,&h);
 assert(!mu_auto_set_loss_grace(&u,2000));
 assert(!mu_auto_tick(&u,1,10)&&mu_auto_tick(&u,2,11)==1);
 assert(mu_auto_set_loss_grace(&u,500)==-1);
 h.proof=0;assert(!mu_auto_tick(&u,3,11)&&u.select.state==MU_ROUTE_CONNECTED);
 assert(!mu_auto_tick(&u,1003,11)&&u.select.state==MU_ROUTE_CONNECTED&&!h.a.stops);
 h.proof=1;assert(mu_auto_tick(&u,1004,11)==1&&!u.loss_since);
 h.a.tick_rc=0;assert(!mu_auto_tick(&u,1005,11)&&u.select.state==MU_ROUTE_CONNECTED);
 assert(!mu_auto_tick(&u,3004,11)&&u.select.state==MU_ROUTE_CONNECTED);
 assert(!mu_auto_tick(&u,3005,11)&&u.select.state==MU_ROUTE_RESTORE);
 h.clean=0;assert(!mu_auto_tick(&u,3006,11)&&h.a.stops==1);
 assert(!mu_auto_tick(&u,3007,11)&&h.a.stops==1&&!h.b.starts);
 h.clean=1;assert(!mu_auto_tick(&u,3008,11)&&h.a.stops==1&&u.select.state==MU_ROUTE_IDLE);
 assert(!mu_auto_tick(&u,3009,11)&&h.b.starts==1);
 h.b.tick_rc=1;assert(mu_auto_tick(&u,3010,12)==1);
 h.b.tick_rc=-1;assert(!mu_auto_tick(&u,3011,12)&&u.select.state==MU_ROUTE_RESTORE);
 puts("R105343_TRANSIENT_SAMPLE_AND_ONE_SHOT_RESTORE_PASS_FIXTURE_ONLY");
 F j={.own=1,.idle=1,.clean=1,.proof=1,.b={.probe=1,.tick_rc=1,.stop_rc=1}};
 MuAutoRoutes v={0};MuAutoOps o={.ctx=&j,.owner=owner,.wired_idle=idle,.clean=clean,.connected=connected,.backup={&j.b,probe,start,tick,stop}};
 assert(!mu_auto_init_direct(&v,&o,1000));
 assert(!mu_auto_tick(&v,1,1)&&j.b.starts==1&&!j.a.starts);
 assert(mu_auto_tick(&v,2,2)==1);
 j.idle=0;assert(!mu_auto_tick(&v,3,2)&&j.b.stops==1&&v.select.state==MU_ROUTE_WIRED);
 j.idle=1;assert(!mu_auto_tick(&v,4,2)&&!mu_auto_tick(&v,5,2)&&j.b.starts==2&&!j.a.starts);
 puts("R105350_DIRECT_FIRST_NO_SI_DEPENDENCY_PASS");return 0;
}
