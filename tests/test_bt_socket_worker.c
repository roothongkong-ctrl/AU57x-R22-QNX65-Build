#define _POSIX_C_SOURCE 200809L
#include "bt_socket_worker.h"
#include <assert.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <stdio.h>
#include <poll.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
static int take(MuBtSocketWorker*w){
 int fd=-1;struct timespec pause={0,10000000L};
 for(int i=0;i<300;i++){int rc=mu_bt_worker_poll(w,&fd);assert(rc>=0);if(rc==1)return fd;(void)nanosleep(&pause,NULL);}
 return -1;
}
int main(void){
 struct sockaddr_in a={0};socklen_t n=sizeof a;int l=socket(AF_INET,SOCK_STREAM,0);
 assert(l>=0);a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 assert(!bind(l,(struct sockaddr*)&a,sizeof a)&&!listen(l,4)&&!getsockname(l,(struct sockaddr*)&a,&n));
 MuBtSocketWorker w={0};assert(mu_bt_worker_start(&w,ntohs(a.sin_port))==0);
 for(int i=0;i<2;i++){
  int fd=take(&w);assert(fd>=0);int peer=accept(l,NULL,NULL);assert(peer>=0);
  assert(fcntl(fd,F_GETFL,0)&O_NONBLOCK);assert(fcntl(fd,F_GETFD)&FD_CLOEXEC);
  assert(send(peer,"x",1,0)==1);char x;struct timespec p={0,1000000};
  int got=0;for(int j=0;j<1000&&!got;j++){if(recv(fd,&x,1,0)==1)got=1;else nanosleep(&p,NULL);}
  assert(got&&x=='x');close(fd);close(peer);
 }
 /* Request a real connection but leave its FD in the worker mailbox.
  * The server accept witnesses the old connection, whether the worker
  * is still in its 200 ms delay or has already published it. */
 int old=-1;assert(mu_bt_worker_poll(&w,&old)==0&&old==-1);
 struct pollfd lp={l,POLLIN,0};assert(poll(&lp,1,3000)==1);
 int oldpeer=accept(l,NULL,NULL);assert(oldpeer>=0);
 assert(mu_bt_worker_cancel(&w)==0);
 struct pollfd op={oldpeer,POLLIN,0};
 assert(poll(&op,1,3000)==1);
 char discarded;assert(recv(oldpeer,&discarded,1,0)==0);close(oldpeer);
 int fresh=take(&w);assert(fresh>=0);
 assert(poll(&lp,1,3000)==1);
 int newpeer=accept(l,NULL,NULL);assert(newpeer>=0);
 assert(send(newpeer,"N",1,0)==1);
 struct pollfd fp={fresh,POLLIN,0};assert(poll(&fp,1,3000)==1);
 assert(recv(fresh,&discarded,1,0)==1&&discarded=='N');
 close(fresh);close(newpeer);
 puts("R105365_CANCEL_UNPUBLISHED_TCP_AND_FRESH_CONNECT_PASS");
 assert(mu_bt_worker_stop(&w)==0&&!w.running);close(l);
 puts("PASS worker real TCP preparation, nonblocking owner mailbox, two independent sockets");
}
