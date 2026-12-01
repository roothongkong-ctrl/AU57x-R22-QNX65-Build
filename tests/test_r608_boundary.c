/* SPDX-License-Identifier: GPL-3.0-only
 * New boundary cases only. No physical MFi, BlueSDK or handset. */
#include "cp_step04_link.h"
#include "cp_step04_stock_mfi.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int vendor_calls;
static int cert(uint8_t **p,size_t *n){(void)p;(void)n;vendor_calls++;return -1;}
static int sign(const uint8_t *c,size_t z,uint8_t **p,size_t *n){(void)c;(void)z;(void)p;(void)n;vendor_calls++;return -1;}
static int owner(void *p,uint32_t e,uint32_t g){(void)p;return e==1&&g==1;}
static int zero(const void *p,size_t n){const unsigned char *b=p;for(size_t i=0;i<n;i++)if(b[i])return 0;return 1;}
int main(int argc,char **argv){
 assert(argc==2);
 if(!strcmp(argv[1],"link-retire")){
  struct cp_step04_link l;cp_lk_init(&l);
  l.phase=CP_LK_NORMAL;l.count=2;l.rx_used=32;l.outbound_len=30;l.outbound_pending=1;
  memset(l.rx,0xaa,sizeof l.rx);memset(l.outbound_data,0xbb,sizeof l.outbound_data);memset(l.output,0xcc,sizeof l.output);
  cp_lk_revoke(&l);
  assert(l.phase==CP_LK_DEAD&&!l.count&&!l.rx_used&&!l.outbound_pending&&!l.outbound_len);
  assert(zero(l.rx,sizeof l.rx)&&zero(l.output,sizeof l.output)&&zero(l.outbound_data,sizeof l.outbound_data));
 }else if(!strcmp(argv[1],"link-consume")){
  struct cp_step04_link l;cp_lk_init(&l);l.phase=CP_LK_NORMAL;l.epoch=1;l.generation=1;l.owner.live=owner;
  l.count=2;l.tail=2;l.output[0].size=12;memset(l.output[0].data,0x12,12);l.output[1].size=8;memset(l.output[1].data,0x34,8);
  const uint8_t *p=NULL;size_t n=0;
  assert(cp_lk_peek(&l,&p,&n)==1&&n==12);
  assert(cp_lk_consume(&l,p,n)==CP_LK_OK);
  assert(zero(&l.output[0],sizeof l.output[0])&&l.count==1);
  assert(cp_lk_peek(&l,&p,&n)==1&&n==8&&p[0]==0x34);
 }else if(!strcmp(argv[1],"mfi-zero-buffer")){
  struct cp_stock_mfi m={0};m.copy_certificate=cert;m.create_signature=sign;
  uint8_t out=0x5a,ch[20]={0};size_t n=999;
  assert(cp_stock_mfi_cert(&m,&out,0,&n)==CP_STOCK_INVALID&&n==0);
  n=999;assert(cp_stock_mfi_sign(&m,ch,sizeof ch,&out,0,&n)==CP_STOCK_INVALID&&n==0);
  assert(!vendor_calls&&out==0x5a);
 }else return 2;
 printf("R608_BOUNDARY_PASS %s\n",argv[1]);return 0;
}
