/* Integration of real adapter sources; native memory and hardware are fixtures. */
#include "stock_route.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum {C=0x10000,DP=C+MU_SI_DP_OFF,A=0x13000,R=0x14000,P=0x15000,S=0x16000};
static unsigned char mem[0x7000];
static int registered,noticed,launched,stopped,retired,cleaned,receiver;
static void put(uint32_t a,uint32_t v){memcpy(mem+a-C,&v,4);}
static int readmem(void*v,uint32_t a,void*p,size_t n){(void)v;if(a<C||a-C>sizeof mem||n>sizeof mem-(a-C))return 0;memcpy(p,mem+a-C,n);return 1;}
static void native(uint32_t app,uint32_t id,uint32_t state,uint32_t da,uint32_t di){put(DP+MU_NATIVE_APP_OFF,app);put(DP+MU_NATIVE_ID_OFF,id);put(DP+MU_NATIVE_STATE_OFF,state);put(C+MU_SI_DEFERRED_APP_OFF,da);put(C+MU_SI_DEFERRED_ID_OFF,di);}
static int admission(void*v,uint32_t p,uint64_t e,uint32_t s){(void)v;return p==DP&&e==7&&s==8;}
static int admit(void*v,const struct mu_act_key*k){return admission(v,k->controller+MU_SI_DP_OFF,k->epoch,k->session)&&k->id==42;}
static int notice_admit(void*v,uint32_t c,uint64_t e,uint32_t s,uint32_t id){return admission(v,c+MU_SI_DP_OFF,e,s)&&id==42;}
static union{uint64_t a;unsigned char b[40];} key;
static union{uint64_t a;unsigned char b[160];} info;
static int prepare(void*v,const char*k,const char*n,MuSiw2Prepared*p){(void)v;assert(!strcmp(k,"phone")&&!strcmp(n,"iPhone"));*p=(MuSiw2Prepared){key.b,info.b,160};return 1;}
static void release(void*v,MuSiw2Prepared*p){(void)v;(void)p;}
static int32_t add(void*p,void*k,void*i){assert((uintptr_t)p==DP&&k==key.b&&i==info.b+24);registered++;put(DP+MU_RECORD_ARRAY_COUNT_OFF,1);put(A,R);put(R,42);return 42;}
static void update(void*p,uint32_t id,void*i){assert((uintptr_t)p==DP&&id==42&&i==info.b);}
static int owns(void*v,uint32_t id,const char*k){(void)v;return registered&&id==42&&!strcmp(k,"phone");}
static int rename_fixture(void*v,uint32_t i,const char*k,const char*n){(void)v;(void)i;(void)k;(void)n;return 0;}
static int publish(void*v){(void)v;return registered==1;}
static int publisher(void*v,uint32_t*p){(void)v;*p=P;return 1;}
static int needed(void*v,uint32_t i,uint32_t p){(void)v;return i==42&&p==R+8;}
static int observed(void*v,uint32_t i){(void)v;return i==42&&noticed;}
static void notify(void*p,uint32_t i,const void*r){assert((uintptr_t)p==P&&i==42&&(uintptr_t)r==R+8);noticed++;}
static int confirmed(void*v,const struct mu_act_key*k){return admit(v,k)&&receiver;}
static void activate(void*p,uint32_t i,uint32_t a){assert((uintptr_t)p==C&&i==42&&!a&&noticed==1);launched++;native(UINT32_MAX,0,0,0,42);}
static int ready(void*v,const struct mu_act_key*k,uint32_t s){return admit(v,k)&&s==S;}
static int gone(void*v,const struct mu_act_key*k){return admit(v,k)&&retired;}
static void disconnect(void*p,uint32_t i){assert((uintptr_t)p==C&&i==42);stopped++;native(UINT32_MAX,0,0,UINT32_MAX,UINT32_MAX);}
static int probe(void*v){(void)v;return 1;}
static int config(void*v,uint64_t e,MuSiw2NativeRecords*r,MuSiNotice*n,MuSiw2Activation*a,MuSiCancel*c){
 (void)v;struct mu_si_reader rd={0,readmem};assert(e==7);
 *r=(MuSiw2NativeRecords){.controller=C,.session=8,.epoch=e,.reg={0,admission,add,update,rd},.prepare=prepare,.release=release,.owns=owns,.rename=rename_fixture,.publish=publish};
 *n=(MuSiNotice){.reader=rd,.controller=C,.session=8,.epoch=e,.admit=notice_admit,.publisher=publisher,.notice_needed=needed,.notice_observed=observed,.notify=notify};
 *a=(MuSiw2Activation){.reader=rd,.controller=C,.epoch=e,.admit=admit,.receiver=confirmed,.activate=activate};
 *c=(MuSiCancel){.reader=rd,.key={C,0,8,e},.admit=admit,.wrapper_ready=ready,.retired=gone,.disconnect=disconnect};
 return 1;
}
static int cleanup(void*v,uint64_t e,uint32_t i){(void)v;assert(e==7&&i==42);if(!retired)return 0;cleaned++;put(DP+MU_RECORD_ARRAY_COUNT_OFF,0);return 1;}
int main(void){
 put(DP+MU_RECORD_ARRAY_PTR_OFF,A);put(C+MU_SI_STATE_INDEX_OFF,0);put(C+MU_SI_STATE_TABLE_OFF,S);
 native(UINT32_MAX,0,0,UINT32_MAX,UINT32_MAX);
 MuStockRoute s={0};MuStockRouteOps o={0,probe,config,cleanup};
 assert(!mu_stock_route_init(&s,&o,"phone","iPhone"));
 MuAutoProvider p=mu_stock_route_provider(&s);
 assert(p.probe(p.ctx)==1&&!p.start(p.ctx,7));
 assert(!p.tick(p.ctx,7)&&registered==1&&!noticed);
 assert(!p.tick(p.ctx,7)&&noticed==1&&!launched);
 assert(!p.tick(p.ctx,7)&&launched==1);
 assert(!p.tick(p.ctx,7)&&launched==1);
 assert(!p.stop(p.ctx,7)&&!stopped&&!cleaned);
 native(0,42,3,UINT32_MAX,UINT32_MAX);receiver=1;
 assert(!p.stop(p.ctx,7)&&stopped==1&&!cleaned);
 assert(!p.stop(p.ctx,7)&&stopped==1);
 retired=1;assert(p.stop(p.ctx,7)==1&&cleaned==1&&!s.started);
 assert(p.start(p.ctx,7)==-1);
 puts("R105340_REAL_ADAPTER_STOCK_ROUTE_SEQUENCE_FIXTURE_ONLY");return 0;
}
