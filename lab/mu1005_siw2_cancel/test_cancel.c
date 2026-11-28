#include "cancel.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum {C=0x10000,DP=C+MU_SI_DP_OFF,ST=0x14000};
static unsigned char mem[0x6000];static int ok=1,allowed=1,done=0,calls=0;
static void put(uint32_t a,uint32_t v){memcpy(mem+a-C,&v,4);}
static int readmem(void*v,uint32_t a,void*p,size_t n){(void)v;if(a<C||a-C>sizeof mem||n>sizeof mem-(a-C))return 0;memcpy(p,mem+a-C,n);return 1;}
static int admit(void*v,const struct mu_act_key*k){(void)v;return ok&&k->controller==C&&k->id==42&&k->session==8&&k->epoch==7;}
static int ready(void*v,const struct mu_act_key*k,uint32_t st){return admit(v,k)&&allowed&&st==ST;}
static int retired(void*v,const struct mu_act_key*k){return admit(v,k)&&done;}
static void disconnect(void*p,uint32_t id){assert((uintptr_t)p==C&&id==42);calls++;}
static void native(uint32_t app,uint32_t id,uint32_t state,uint32_t da,uint32_t di){
 put(DP+MU_NATIVE_APP_OFF,app);put(DP+MU_NATIVE_ID_OFF,id);put(DP+MU_NATIVE_STATE_OFF,state);
 put(C+MU_SI_DEFERRED_APP_OFF,da);put(C+MU_SI_DEFERRED_ID_OFF,di);
}
int main(void){
 put(C+MU_SI_STATE_INDEX_OFF,2);put(C+MU_SI_STATE_TABLE_OFF+8,ST);
 MuSiCancel s={.reader={0,readmem},.key={C,42,8,7},.admit=admit,.wrapper_ready=ready,.retired=retired,.disconnect=disconnect};
 uint32_t st=0;
 assert(!mu_si_cancel_state(&s.reader,C,&st)&&st==ST);
 put(C+MU_SI_STATE_INDEX_OFF,9);assert(mu_si_cancel_state(&s.reader,C,&st)==-1&&!st);
 put(C+MU_SI_STATE_INDEX_OFF,2);
 native(UINT32_MAX,0,0,0,42);
 assert(mu_si_cancel_request(&s)==SI_OK&&s.requested&&!calls);
 for(int i=0;i<20;i++)assert(!mu_si_cancel_route_stop(&s,7)&&!calls);
 assert(mu_si_cancel_route_stop(&s,8)==-1);
 native(1,42,3,UINT32_MAX,UINT32_MAX);assert(mu_si_cancel_route_stop(&s,7)==-1&&!calls);
 native(0,42,3,UINT32_MAX,UINT32_MAX);allowed=0;assert(mu_si_cancel_route_stop(&s,7)==-1&&!calls);
 allowed=1;assert(!mu_si_cancel_route_stop(&s,7)&&calls==1);
 for(int i=0;i<20;i++)assert(!mu_si_cancel_route_stop(&s,7)&&calls==1);
 native(UINT32_MAX,0,0,UINT32_MAX,UINT32_MAX);assert(!mu_si_cancel_route_stop(&s,7));
 done=1;assert(mu_si_cancel_route_stop(&s,7)==1&&calls==1);
 ok=0;assert(mu_si_cancel_route_stop(&s,7)==-1);
 puts("R105339_ORIGINAL_WRAPPER_DEFERRED_DRAIN_AND_FALLBACK_STOP_FIXTURE_ONLY");return 0;
}
