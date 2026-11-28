#include "publish.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum {C=0x10000,DP=C+MU_SI_DP_OFF,ARRAY=0x12000,REC=0x13000,PUB=0x14000};
static unsigned char mem[0x5000];static int ok=1,needed=1,observed=1,calls=0;
static void put(uint32_t a,uint32_t v){memcpy(mem+a-C,&v,4);}
static int readmem(void*v,uint32_t a,void*p,size_t n){(void)v;if(a<C||a-C>sizeof mem||n>sizeof mem-(a-C))return 0;memcpy(p,mem+a-C,n);return 1;}
static int admit(void*v,uint32_t c,uint64_t e,uint32_t s,uint32_t id){(void)v;return ok&&c==C&&e==7&&s==8&&id==42;}
static int publisher(void*v,uint32_t*p){(void)v;*p=PUB;return 1;}
static int need(void*v,uint32_t id,uint32_t info){(void)v;return needed&&id==42&&info==REC+8;}
static int seen(void*v,uint32_t id){(void)v;return observed&&id==42;}
static void notify(void*p,uint32_t id,const void*info){assert((uintptr_t)p==PUB&&id==42&&(uintptr_t)info==REC+8);calls++;}
int main(void){
 put(DP+MU_RECORD_ARRAY_COUNT_OFF,1);put(DP+MU_RECORD_ARRAY_PTR_OFF,ARRAY);put(ARRAY,REC);put(REC,42);
 MuSiNotice s={.reader={0,readmem},.controller=C,.session=8,.epoch=7,.admit=admit,.publisher=publisher,.notice_needed=need,.notice_observed=seen,.notify=notify};
 needed=0;assert(mu_si_notice_record(&s,42)==SI_DENIED&&!calls);
 needed=1;observed=0;assert(mu_si_notice_record(&s,42)==SI_UNAVAILABLE&&calls==1);
 assert(mu_si_notice_record(&s,42)==SI_UNAVAILABLE&&calls==1);
 observed=1;assert(mu_si_notice_record(&s,42)==SI_OK&&calls==1);
 ok=0;assert(mu_si_notice_record(&s,42)==SI_DENIED&&calls==1);
 puts("R105337_NATIVE_DISCOVERY_NOTICE_THREE_ARGS_NO_DUPLICATE_FIXTURE_ONLY");return 0;
}
