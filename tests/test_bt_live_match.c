/* Host unit tests for matching policy only; no OEM calls. */
#include "bt_live_match.h"
#include <assert.h>
#include <stdio.h>
typedef struct {unsigned service_calls,bias_calls;int change_service,change_bias,fail;} Fixture;
static int rd(void*p,uint32_t a,void*b,size_t n){(void)p;(void)a;(void)b;(void)n;return 0;}
int mu_bt_sdk_lifecycle_sites(int(*r)(void*,uint32_t,void*,size_t),void*c){
 return r==rd&&!((Fixture*)c)->fail;
}
uint32_t mu_bt_sdk_service_address(int(*r)(void*,uint32_t,void*,size_t),void*c){
 Fixture*f=c;assert(r==rd);++f->service_calls;
 return 0x300000u+(f->change_service&&f->service_calls>1?4u:0u);
}
int mu_bt_library_biases(int(*r)(void*,uint32_t,void*,size_t),void*c,uint32_t*u,uint32_t*m){
 Fixture*f=c;assert(r==rd);++f->bias_calls;
 *u=0x78460000u;*m=0x78310000u+(f->change_bias&&f->bias_calls>1?4096u:0u);return 1;
}
int main(void){
 Fixture f={0};MuBtLiveMatch m;
 assert(mu_bt_match_live(rd,&f,0,0,0,&m)&&m.service==0x300000u&&m.util==0x78460000u&&m.comm==0x78310000u);
 assert(f.service_calls==2&&f.bias_calls==2);
 f=(Fixture){0};assert(mu_bt_match_live(rd,&f,0x300000u,0x78460000u,0x78310000u,&m));
 f=(Fixture){0};assert(!mu_bt_match_live(rd,&f,0x300004u,0x78460000u,0x78310000u,&m)&&!m.service&&!m.util&&!m.comm);
 f=(Fixture){0};assert(!mu_bt_match_live(rd,&f,0x300000u,0x78461000u,0x78310000u,&m));
 f=(Fixture){0};assert(!mu_bt_match_live(rd,&f,0x300000u,0x78460000u,0x78311000u,&m));
 f=(Fixture){.change_service=1};assert(!mu_bt_match_live(rd,&f,0,0,0,&m)&&!m.service);
 f=(Fixture){.change_bias=1};assert(!mu_bt_match_live(rd,&f,0,0,0,&m)&&!m.comm);
 f=(Fixture){.fail=1};assert(!mu_bt_match_live(rd,&f,0,0,0,&m));
 puts("R511_AUTO_MATCH_POLICY_PASS");
}
