#include "congo_stream_bridge.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int send_bytes(void *v,const uint8_t *p,size_t n){
 unsigned *count=v;assert(n==3&&!memcmp(p,"abc",3));++*count;return 0;
}
int main(void){
 AuRfIngress rf;AuIpcStream ipc;CongoDataBridge b={0};
 unsigned calls=0;uint8_t peer[6]={1,2,3,4,5,6};
 au_rf_init(&rf,send_bytes,&calls);au_ipc_init(&ipc,&rf);
 assert(!au_rf_connected(&rf,peer)&&!au_rf_set_max_payload(&rf,32));
 assert(!congo_bridge_init(&b,&ipc,0x12345678,rf.generation));
 uint8_t p[]={2,0,3,0,0x78,0x56,0x34,0x12,'a','b','c'};
 assert(!congo_bridge_feed(&b,p,7)&&calls==0);
 assert(!congo_bridge_feed(&b,p+7,4)&&calls==1);
 assert(!congo_bridge_feed(&b,p,sizeof p)&&calls==1);
 assert(!au_rf_send_complete(&rf,1)&&!au_ipc_pump(&ipc)&&calls==2);
 assert(!au_rf_send_complete(&rf,1));
 p[0]=4;assert(congo_bridge_feed(&b,p,sizeof p)==-1&&ipc.failed&&calls==2);
 puts("R105375_STREAM_TO_EXISTING_IPC_BACKPRESSURE_PASS");
 return 0;
}
