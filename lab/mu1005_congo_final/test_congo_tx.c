#include "congo_tx.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 AuRfIngress rf;AuIpcStream ipc;CongoDataBridge b={0};CongoTx t={0};
 uint8_t peer[6]={1,2,3,4,5,6};
 au_rf_init(&rf,0,0);au_ipc_init(&ipc,&rf);
 assert(!au_rf_connected(&rf,peer));
 assert(!congo_bridge_init(&b,&ipc,0x12345678,rf.generation));
 const uint8_t*p=0;size_t n=0;
 assert(congo_tx_peek(&t,&b,&p,&n)==2&&ipc.out_pending&&!ipc.offset);
 /* Fixture only: independent lifecycle sender retires the control frame. */
 assert(!au_ipc_commit(&ipc,14));
 assert(!au_rf_received(&rf,"abc",3));
 assert(congo_tx_peek(&t,&b,&p,&n)==1&&n==11&&p[4]==0x78&&p[7]==0x12);
 assert(!congo_tx_commit(&t,&b,5)&&ipc.rx_frames_committed==0);
 assert(congo_tx_peek(&t,&b,&p,&n)==1&&n==6&&p[0]==0x56);
 assert(congo_tx_commit(&t,&b,7)==-1);
 assert(!congo_tx_commit(&t,&b,6)&&ipc.rx_frames_committed==1);
 assert(congo_tx_peek(&t,&b,&p,&n)==0);
 assert(!au_rf_received(&rf,"def",3));
 assert(congo_tx_peek(&t,&b,&p,&n)==1);
 assert(!au_rf_disconnected(&rf));
 assert(congo_tx_commit(&t,&b,11)==-1&&ipc.rx_frames_committed==1);
 puts("R105380_TX_PARTIAL_WRITE_CREDIT_AND_STALE_SESSION_PASS");
 return 0;
}
