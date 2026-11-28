/* Pinned upstream controller with MU1005 deferred observer; original
 * operations are fixtures. Exercise a real protocol transaction ledger. */
#include "si_controller.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct{int held,started,cancelled,removed;} F;
static int snap(void*v,struct si_native_status*s){(void)v;*s=(struct si_native_status){-1,0,0};return 1;}
static int upsert(void*v,uint32_t*i,const char*k,const char*n){(void)v;(void)k;(void)n;*i=42;return SI_OK;}
static int remove_id(void*v,uint32_t i){F*f=v;assert(i==42);f->removed++;return SI_OK;}
static int start(void*v,uint32_t i,uint32_t a){F*f=v;assert(i==42&&!a);f->started++;f->held=1;return SI_OK;}
static int cancel(void*v,uint32_t i){F*f=v;assert(i==42);f->cancelled++;return SI_OK;}
static int alive(void*v,uint32_t p){(void)v;(void)p;return 0;}
static int child(void*v,uint32_t k,uint32_t s,uint32_t c){(void)v;(void)k;(void)s;(void)c;return SI_DENIED;}
static int held(void*v,uint32_t id){assert(id==42);return ((F*)v)->held;}
static struct si_reply request(F*f,unsigned op,unsigned seq,unsigned session){
 struct si_request r={0};r.operation=op;r.request_id=seq;r.si_epoch=5;r.daemon_epoch=7;
 r.link_generation=3;r.session_generation=session;strcpy(r.phone_key,"phone");strcpy(r.name,"iPhone");
 struct si_reply p;unsigned slot=0;
 if(si_control_submit(&r,&slot,&p)){si_control_execute(slot,f);si_control_result(slot,&p);}return p;
}
int main(void){
 F f={0};struct si_native_ops o={snap,upsert,remove_id,start,cancel,alive,child};
 si_control_init(5,&o);si_control_set_mu_deferred(held);
 assert(request(&f,SI_HELLO,1,0).result==SI_OK);
 assert(request(&f,SI_UPSERT_PHONE,2,0).result==SI_OK);
 struct si_reply p=request(&f,SI_ACTIVATE,3,0);assert(p.result==SI_OK&&p.session_generation&&f.started==1&&p.app==-1);
 uint32_t session=p.session_generation,link=0,actual=0;
 for(int i=0;i<20;i++)si_control_tick(&f);
 assert(si_control_child(&actual,&link)&&actual==session&&link==3);
 assert(request(&f,SI_ACTIVATE,4,session).result==SI_OK&&f.started==1);
 assert(request(&f,SI_REMOVE_PHONE,5,session).result==SI_OK&&f.cancelled==1&&!f.removed);
 for(int i=0;i<20;i++)si_control_tick(&f);
 assert(!f.removed);
 f.held=0;si_control_tick(&f);assert(f.removed==1&&!si_control_child(&actual,&link));
 puts("R105335_DEFERRED_NATIVE_IDLE_RETAINS_SESSION_NO_FAKE_STATE");return 0;
}
