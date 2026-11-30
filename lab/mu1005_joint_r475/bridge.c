/* GPL-3.0-only. One isolated synthetic phone to original mm-ipod byte stream.
 * No real pairing, certificate generation, MFi emulation or vehicle installation.
 * Both listeners bind loopback only. Uses project RFCOMM queue and R14 frame contract.
 */
#define _POSIX_C_SOURCE 200809L
#include "cp_bt_bridge.h"
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
static int listener(unsigned port){
 int f=socket(AF_INET,SOCK_STREAM,0);if(f<0)return -1;
 struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 if(bind(f,(struct sockaddr*)&a,sizeof a)<0||listen(f,1)<0){close(f);return -1;}return f;
}
static int full(int f,void *b,size_t n,int tx){
 unsigned char*p=b;
 while(n){ssize_t r=tx?send(f,p,n,0):recv(f,p,n,0);if(r<0&&errno==EINTR)continue;if(r<=0)return -1;p+=r;n-=(size_t)r;}
 return 0;
}
static int timed_accept(int f){
 struct pollfd p={f,POLLIN,0};if(poll(&p,1,16000)<=0)return -1;
 struct sockaddr_in a;socklen_t z=sizeof a;int d=accept(f,(struct sockaddr*)&a,&z);
 if(d<0)return -1;
 struct timeval tv={4,0};if(a.sin_addr.s_addr!=htonl(INADDR_LOOPBACK)||setsockopt(d,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv)<0||setsockopt(d,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv)<0){close(d);return -1;}return d;
}
static uint32_t gen(const unsigned char*h){return (uint32_t)h[4]|((uint32_t)h[5]<<8)|((uint32_t)h[6]<<16)|((uint32_t)h[7]<<24);}
static int inframe(int f,unsigned char *h,unsigned char*b,size_t*n){
 if(full(f,h,8,0))return -1;
 *n=(size_t)h[2]|((size_t)h[3]<<8);
 if(h[1]||gen(h)!=1||*n>CP_BT_PAYLOAD_MAX)return -1;
 return *n?full(f,b,*n,0):0;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);signal(SIGPIPE,SIG_IGN);alarm(65);
 int l=listener(57342),raw=listener(57344),phone=-1,stock=-1,rc=1;
 unsigned char h[8],b[CP_BT_PAYLOAD_MAX];size_t n=0;
 static const unsigned char fixture_mac[]={6,5,4,3,2,1};
 struct cp_bt_bridge q;struct cp_bt_packet rx;cp_bt_bridge_init(&q);
 if(l<0||raw<0)goto done;
 puts("R475_BRIDGE_LISTENING");
 phone=timed_accept(l);if(phone<0){puts("R475_PHONE_NOT_CONNECTED");goto done;}
 if(inframe(phone,h,b,&n)||h[0]!=1||n!=6||memcmp(b,fixture_mac,6)){puts("R475_PHONE_FRAME_REJECTED");goto done;}
 if(cp_bt_bridge_event(&q,CP_BT_REQUEST,NULL,0)!=CP_BT_OK||cp_bt_request_decided(&q,1)!=CP_BT_OK||cp_bt_bridge_event(&q,CP_BT_CONNECTED,NULL,0)!=CP_BT_OK||q.generation!=1)goto done;
 puts("R475_PHONE_BRIDGE_CONNECTED_TEST_ONLY");
 stock=timed_accept(raw);
 if(stock<0){puts("R475_ORIGINAL_TRANSPORT_ENDPOINT_ABSENT");goto done;}
 puts("R475_ORIGINAL_TRANSPORT_ENDPOINT_CONNECTED");
 unsigned tx=0,rxn=0;
 for(unsigned i=0;i<4000;i++){
  struct pollfd p[2]={{phone,POLLIN,0},{stock,POLLIN,0}};
  int v=poll(p,2,3000);
  /* Idle is not loss of the stream. The existing 65-second lab alarm
   * still bounds the entire test, and incomplete frames time out in full(). */
  if(v<0&&errno==EINTR)continue;
  if(v==0)continue;
  if(v<0)break;
  if(p[0].revents&POLLIN){
   if(inframe(phone,h,b,&n))break;
   if(h[0]==3&&!n)break;
   if(h[0]!=2||!n||cp_bt_bridge_event_tagged(&q,1,CP_BT_DATA,b,n)!=CP_BT_OK||cp_bt_take_rx(&q,&rx)!=CP_BT_OK||full(stock,rx.data,rx.len,1))break;
   if(!rxn++)puts("R475_PHONE_BYTES_FORWARDED_TO_ORIGINAL");
  }
  if(p[1].revents&POLLIN){
   ssize_t z=recv(stock,b,sizeof b,0);if(z<=0)break;
   if(cp_bt_stage_tx(&q,b,(size_t)z)!=CP_BT_OK)break;
   const struct cp_bt_packet *pkt=cp_bt_view_tx(&q);if(!pkt)break;
   unsigned char out[8]={2,0,(unsigned char)pkt->len,(unsigned char)(pkt->len>>8),1,0,0,0};
   if(full(phone,out,8,1)||full(phone,(void*)pkt->data,pkt->len,1))break;
   /* This is local TCP submission only, not a physical Bluetooth ACK. */
   if(cp_bt_bridge_event_tagged(&q,1,CP_BT_TX_COMPLETE,NULL,0)!=CP_BT_OK)break;
   if(!tx++)puts("R475_ORIGINAL_BYTES_FORWARDED_TO_PHONE");
  }
  if((p[0].revents|p[1].revents)&(POLLERR|POLLNVAL|POLLHUP))break;
 }
 printf("R475_BRIDGE_COUNTS to_stock=%u to_phone=%u\n",rxn,tx);
 if(rxn&&tx){puts("R475_BIDIRECTIONAL_RAW_PATH_OBSERVED");rc=0;}
done:
 cp_bt_force_close(&q);
 if(stock>=0)close(stock);
 if(phone>=0)close(phone);
 if(raw>=0)close(raw);
 if(l>=0)close(l);
 return rc;
}
