#include "congo_lifecycle.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 AuRfIngress rf;AuIpcStream ipc;CongoDataBridge b={0};CongoLifecycleTx t={0};
 uint8_t peer[6]={1,2,3,4,5,6};
 const uint8_t*p;size_t n;
 au_rf_init(&rf,0,0);au_ipc_init(&ipc,&rf);
 assert(!au_rf_connected(&rf,peer));
 assert(!congo_bridge_init(&b,&ipc,0x12345678,rf.generation));
 assert(congo_lifecycle_peek(&t,&b,&p,&n)==1&&n==8);
 const uint8_t expected[]={1,0,0,0,0x78,0x56,0x34,0x12};
 assert(!memcmp(p,expected,8));
 assert(!congo_lifecycle_commit(&t,&b,3)&&ipc.out_pending&&t.phase==0);
 assert(congo_lifecycle_peek(&t,&b,&p,&n)==1&&n==5);
 assert(!congo_lifecycle_commit(&t,&b,5)&&t.phase==1&&!ipc.out_pending);
 assert(!au_rf_received(&rf,"abc",3));
 assert(congo_lifecycle_peek(&t,&b,&p,&n)==1&&n==11&&p[0]==2);
 assert(!congo_lifecycle_commit(&t,&b,11)&&ipc.rx_frames_committed==1);
 assert(!au_rf_disconnected(&rf));
 assert(congo_lifecycle_peek(&t,&b,&p,&n)==1&&n==8&&p[0]==3&&p[4]==0x78);
 assert(!congo_lifecycle_commit(&t,&b,8)&&t.phase==2&&!ipc.out_pending);
 assert(congo_lifecycle_peek(&t,&b,&p,&n)==-1);
 assert(ipc.rx_frames_committed==1);
 assert(!au_rf_connected(&rf,peer));
 assert(congo_lifecycle_peek(&t,&b,&p,&n)==-1);
 puts("R105381_CARPLAY_ZERO_PAYLOAD_CONNECT_CLOSE_PASS");
 return 0;
}
