/* Diagnostic-only fixture. No genuine MFi data or OEM authorization. */
#include "cp_step04_stock_mfi.h"
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
static int alive=1;
static int owner(void *p,uint32_t e,uint32_t g){(void)p;(void)e;(void)g;return alive;}
static int ok(void*p){(void)p;return 1;}
static void rel(void*p,void*q){(void)p;free(q);}
static int cert(uint8_t **p,size_t*n){*p=0;*n=0;return -73;}
static int sign(const uint8_t*c,size_t l,uint8_t**p,size_t*n){(void)c;(void)l;*p=0;*n=0;return -91;}
int main(void){
 struct cp_stock_mfi s={0};
 s.owner=(struct cp_stock_owner){0,owner,ok,owner,ok,rel};
 s.existing_library=&s;s.epoch=7;s.bt_generation=3;s.bound=1;
 s.copy_certificate=cert;s.create_signature=sign;
 uint8_t data[1280]={0},challenge[20]={0};size_t n=9;
 assert(cp_stock_mfi_cert(&s,data,sizeof data,&n)==CP_STOCK_VENDOR&&n==0);
 assert(cp_stock_mfi_sign(&s,challenge,sizeof challenge,data,sizeof data,&n)==CP_STOCK_VENDOR&&n==0);
 alive=0;
 assert(cp_stock_mfi_sign(&s,challenge,sizeof challenge,data,sizeof data,&n)==CP_STOCK_OWNER&&n==0&&!s.bound);
 return 0;
}
