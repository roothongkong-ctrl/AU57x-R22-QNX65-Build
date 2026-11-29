#define _POSIX_C_SOURCE 200809L
#include "direct_bt_start.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <time.h>
static int auth=1,queue_ready,queued,retired;
static int yes(void*p){(void)p;return 1;}
static int authorized(void*p){(void)p;return auth;}
static int done(void*p){(void)p;return retired;}
static int peer(void*p,int fd){(void)p;return fd>=0;}
static int barrier(void*p,const Inbound*i){(void)p;(void)i;return 1;}
static int read_live(void*p,uint32_t a,void*b,size_t z){(void)p;(void)a;(void)b;(void)z;return 0;}
static void leave(void*p){(void)p;}
/* Only the original AO/queue is a fixture; actual BT socket worker and
 * TCP connect are reused below, not simulated. */
int mu_bt_startup_bootstrap_tick(MuBtStartupWatch*w,int(*t)(void),unsigned ticks,const MuBtQueuePulseBinding*q,const MuBtNotifyBinding*n,int(*a)(void*),void*c){
 (void)w;(void)t;(void)ticks;(void)q;assert(a(c)==1&&n->worker&&n->prepared_fd&&!n->ack_daemon_verified);
 if(!queue_ready)return 0;
 queued++;return 1;
}
int main(void){
 MuDirectBtStart s={0};Au98Handoff h={0};
 MuBtNotifyBinding n={.handoff=&h,.daemon_verified=peer,.policy={0,yes,yes,barrier,barrier},.proof={.original_image_verified=yes}};
 MuBtQueuePulseBinding q={.owner={.read_live=read_live,.owner_ready=yes},.enter=yes,.leave=leave};
 assert(!mu_direct_bt_begin(&s,&n,&q,50));
 assert(!mu_direct_bt_poll(&s,authorized,0)&&!queued);
 int l=socket(AF_INET,SOCK_STREAM,0),one=1;struct sockaddr_in a={0};
 assert(l>=0&&!setsockopt(l,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one));
 a.sin_family=AF_INET;a.sin_port=htons(57342);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 assert(!bind(l,(struct sockaddr*)&a,sizeof a)&&!listen(l,1));
 queue_ready=1;assert(mu_direct_bt_poll(&s,authorized,0)==1&&queued==1);
 /* Emulate the already-existing native notify's worker poll call, prior
  * to phone RFCOMM registration. This performs actual loopback connect. */
 int fd=-1;struct timespec pause={0,20000000L};
 for(int i=0;i<100&&fd<0;i++){assert(mu_bt_worker_poll(&s.worker,&fd)>=0);nanosleep(&pause,NULL);}
 assert(fd>=0);int accepted=accept(l,NULL,NULL);assert(accepted>=0);
 close(accepted);close(fd);close(l);
 assert(mu_direct_bt_retire(&s,done,0)==-1);
 retired=1;assert(!mu_direct_bt_retire(&s,done,0));
 puts("R105351_DIRECT_BT_REAL_WORKER_TCP_BEFORE_PHONE_PASS_QUEUE_FIXTURE");
 return 0;
}
