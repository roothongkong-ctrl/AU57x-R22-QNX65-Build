#include "congo_data.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static int send_data(void *p,const uint8_t *v,size_t n){
 unsigned *calls=p;assert(n==3&&memcmp(v,"abc",3)==0);++*calls;return 0;
}
int main(void){
 AuRfIngress rf;unsigned calls=0;uint8_t peer[6]={1,2,3,4,5,6};
 au_rf_init(&rf,send_data,&calls);
 assert(!au_rf_connected(&rf,peer)&&!au_rf_set_max_payload(&rf,32));
 CongoDataMap map={0x12345678,rf.generation};
 CongoHeader h={2,0,3,map.connection};
 AuRfWire w={0},back={0};
 assert(!congo_data_normalize(&map,&h,(const uint8_t*)"abc",&w));
 assert(!au_rf_daemon_data(&rf,w.bytes,w.len)&&calls==1);
 assert(!au_rf_send_complete(&rf,1));
 assert(!congo_data_denormalize(&map,&w,&back));
 CongoHeader decoded;assert(!congo_header_decode(back.bytes,back.len,&decoded));
 assert(decoded.connection==map.connection&&!memcmp(back.bytes+8,"abc",3));
 h.type=4;assert(congo_data_normalize(&map,&h,(const uint8_t*)"abc",&w)==-1);
 h.type=2;h.connection++;assert(congo_data_normalize(&map,&h,(const uint8_t*)"abc",&w)==-1);
 h.connection=map.connection;h.flags=1;assert(congo_data_normalize(&map,&h,(const uint8_t*)"abc",&w)==-1);
 assert(!au_rf_disconnected(&rf));
 assert(au_rf_daemon_data(&rf,w.bytes,w.len)==-1);
 map.generation++;assert(congo_data_denormalize(&map,&w,&back)==-1);
 puts("R105372_DATA_TRANSLATION_EXISTING_RF_INGRESS_PASS");
 return 0;
}
