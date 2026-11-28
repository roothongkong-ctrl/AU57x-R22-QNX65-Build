/* No original functions executed on host. */
#include "stock_bind.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct {int valid;unsigned calls;uint32_t deny;} F;
static int image(void*v,const char*h){return ((F*)v)->valid&&!strcmp(h,MU_SI_IMAGE_SHA);}
static int exec(void*v,uint32_t a){F*f=v;++f->calls;return a!=f->deny;}
static unsigned assigned;
static void assign(void*d,const void*s){assert(d!=s);memset(d,*(const unsigned char*)s,40);assigned++;}
int main(void){
 F f={.valid=1};MuSiStockProof p={&f,image,exec};MuSiStockFns n={0};
 assert(mu_si_stock_check(&p)==0&&f.calls==6);
 f.deny=MU_SI_UPDATE_VA;assert(mu_si_stock_check(&p)==-1);f.deny=0;
 f.valid=0;assert(mu_si_stock_check(&p)==-1);f.valid=1;
 assert(mu_si_stock_bind(&p,&n)==-1&&!n.add&&!n.construct);
 union{uint64_t align;unsigned char b[40];} key={0},src_key={0};
 union{uint64_t align;unsigned char b[160];} info={0},src={0};
 memset(src.b,9,sizeof src.b);memset(src_key.b,7,sizeof src_key.b);
 src.b[24]=1;src.b[64]=2;src.b[104]=3;n.assign=assign;
 assert(!mu_si_stock_copy_prepared(&n,key.b,info.b,160,src_key.b,src.b,160)&&assigned==4);
 assert(key.b[0]==7&&info.b[0]==9&&info.b[24]==1&&info.b[64]==2&&info.b[104]==3&&info.b[159]==9);
 assert(mu_si_stock_copy_prepared(&n,key.b,info.b,160,src_key.b,info.b,160)==-1&&assigned==4);
 puts("R105334_EXACT_SI_BINDING_AND_NATIVE_ASSIGN_FIXTURE_ONLY");return 0;
}
