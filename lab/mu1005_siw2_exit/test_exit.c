#include "exit.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum {C=0x10000,DP=C+MU_SI_DP_OFF,ST=0x13000,VT=0x14000,FN=0x15000};
static unsigned char mem[0x6000];static int ok=1,verified=1,done=0,calls=0;
static void put(uint32_t a,uint32_t v){memcpy(mem+a-C,&v,4);}
static int readmem(void*v,uint32_t a,void*p,size_t n){(void)v;if(a<C||a-C>sizeof mem||n>sizeof mem-(a-C))return 0;memcpy(p,mem+a-C,n);return 1;}
static int admit(void*v,const struct mu_act_key*k){(void)v;return ok&&k->controller==C&&k->id==42&&k->session==8&&k->epoch==7;}
static void *getter(void*p){assert((uintptr_t)p==C);return (void*)(uintptr_t)ST;}
static int proof(void*v,const struct mu_act_key*k,uint32_t s,uint32_t vt,uint32_t fn){return admit(v,k)&&verified&&s==ST&&vt==VT&&fn==FN;}
static int retired(void*v,const struct mu_act_key*k){return admit(v,k)&&done;}
static int invoke(void*v,uint32_t s,uint32_t fn,uint32_t id){(void)v;assert(s==ST&&fn==FN&&id==42);calls++;return 1;}
static void native(uint32_t app,uint32_t id,uint32_t state,uint32_t da,uint32_t di){
 put(DP+MU_NATIVE_APP_OFF,app);put(DP+MU_NATIVE_ID_OFF,id);put(DP+MU_NATIVE_STATE_OFF,state);
 put(C+MU_SI_DEFERRED_APP_OFF,da);put(C+MU_SI_DEFERRED_ID_OFF,di);
}
int main(void){
 put(ST,VT);put(VT+32,FN);
 MuSiExit s={.reader={0,readmem},.key={C,42,8,7},.admit=admit,.state_verified=proof,.retired=retired,.getter=getter,.invoke=invoke};
 native(UINT32_MAX,0,0,0,42);assert(mu_si_exit_request(&s)==SI_DENIED&&!calls);
 native(1,42,3,UINT32_MAX,UINT32_MAX);assert(mu_si_exit_request(&s)==SI_DENIED&&!calls);
 native(0,42,3,UINT32_MAX,UINT32_MAX);verified=0;assert(mu_si_exit_request(&s)==SI_DENIED&&!calls);
 verified=1;assert(mu_si_exit_request(&s)==SI_OK&&calls==1);
 assert(mu_si_exit_request(&s)==SI_PENDING&&calls==1);
 native(UINT32_MAX,0,0,UINT32_MAX,UINT32_MAX);assert(mu_si_exit_observe(&s)==0);
 done=1;assert(mu_si_exit_observe(&s)==1&&mu_si_exit_request(&s)==SI_OK&&calls==1);
 ok=0;assert(mu_si_exit_observe(&s)==-1);
 puts("R105338_NATIVE_ACTIVE_DISCONNECT_SLOT_AND_RETIRE_FIXTURE_ONLY");return 0;
}
