/* SPDX-License-Identifier: GPL-3.0-only */
#include "siw2_socket.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
/* Same nonblocking and SIGPIPE rules as existing MU1005 cprx_service.c. */
#ifdef MSG_NOSIGNAL
#define MU_HAVE_MSG_NOSIGNAL 1
#else
#define MSG_NOSIGNAL 0
#endif
static int safe_send(int fd){
#ifdef SO_NOSIGPIPE
 int one=1;return setsockopt(fd,SOL_SOCKET,SO_NOSIGPIPE,&one,sizeof one);
#elif defined(MU_HAVE_MSG_NOSIGNAL)
 (void)fd;return 0;
#else
 (void)fd;return -1;
#endif
}
static int nonblock_cloexec(int fd){
 int a=fcntl(fd,F_GETFL),b=fcntl(fd,F_GETFD);
 return a<0||b<0||fcntl(fd,F_SETFL,a|O_NONBLOCK)<0||
 fcntl(fd,F_SETFD,b|FD_CLOEXEC)<0?-1:0;
}
static int again(void){return errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR;}
static int owner(const MuSiw2Socket*s){return s&&s->proof.owner&&s->proof.owner(s->proof.ctx)==1;}
static void drop(MuSiw2Socket*s){
 if(s->client>=0)close(s->client);
 s->client=-1;s->phase=0;s->received=s->sent=0;s->deadline=0;
 memset(s->in,0,sizeof s->in);memset(s->out,0,sizeof s->out);
}
void mu_siw2_socket_init(MuSiw2Socket*s){if(s){memset(s,0,sizeof *s);s->listener=s->client=-1;}}
int mu_siw2_socket_adopt(MuSiw2Socket*s,int fd,const MuSiw2SocketProof*p){
 struct sockaddr_un a;socklen_t len=sizeof a;int type=0;socklen_t n=sizeof type;
 if(!s||s->listener>=0||s->client>=0||fd<0||!p||!p->owner||!p->peer||p->owner(p->ctx)!=1||
 getsockname(fd,(struct sockaddr*)&a,&len)||a.sun_family!=AF_UNIX||
 getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&n)||type!=SOCK_STREAM)return -1;
#ifdef SO_ACCEPTCONN
 int listening=0;n=sizeof listening;
 if(getsockopt(fd,SOL_SOCKET,SO_ACCEPTCONN,&listening,&n)||!listening)return -1;
#endif
 if(nonblock_cloexec(fd)||p->owner(p->ctx)!=1)return -1;
 s->proof=*p;s->listener=fd;return 0;
}
int mu_siw2_socket_tick(MuSiw2Socket*s,uint64_t now){
 if(!owner(s)||s->listener<0||!now||now<s->last||now>UINT64_MAX-3000)return -1;
 s->last=now;
 if(mu_siw2_tick()!=0)return -1;
 if(!owner(s))return -1;
 if(s->client>=0&&(now>=s->deadline||s->proof.peer(s->proof.ctx,s->client)!=1)){drop(s);return 0;}
 if(s->client<0){
  int fd=accept(s->listener,NULL,NULL);
  if(fd<0)return again()?0:-1;
  if(nonblock_cloexec(fd)||safe_send(fd)||s->proof.peer(s->proof.ctx,fd)!=1){close(fd);return 0;}
  s->client=fd;s->deadline=now+2500;s->phase=1;
 }
 if(!owner(s))return -1;
 if(s->phase==1){
  ssize_t n=recv(s->client,s->in+s->received,sizeof s->in-s->received,0);
  if(n<=0){if(n<0&&again())return 0;drop(s);return 0;}
  s->received+=(size_t)n;
  if(s->received!=sizeof s->in)return 0;
  /* Protocol is one frame/request. Reject immediately queued extra bytes. */
  unsigned char extra;ssize_t more=recv(s->client,&extra,1,MSG_PEEK);
  if(more>=0||!again()){drop(s);return 0;}
  if(s->proof.peer(s->proof.ctx,s->client)!=1){drop(s);return 0;}
  int rc;
  if(!memcmp(s->in,"SIW2",4))rc=mu_siw2_dispatch(s->client,s->in,s->out);
  else if(!memcmp(s->in,"SIA3",4))rc=mu_siw2_child_dispatch(s->client,s->in,s->out);
  else rc=-1;
  if(rc||!owner(s)||s->proof.peer(s->proof.ctx,s->client)!=1){drop(s);return 0;}
  s->phase=2;
 }
 if(s->phase==2){
  ssize_t n=send(s->client,s->out+s->sent,sizeof s->out-s->sent,MSG_NOSIGNAL);
  if(n<=0){if(n<0&&again())return 0;drop(s);return 0;}
  s->sent+=(size_t)n;
  if(s->sent==sizeof s->out)s->phase=3;
  return 0;
 }
 /* Keep the stream open until the client consumes its reply and closes
  * (also covers QNX delayed peer reads). Deadline bounds the wait. */
 if(s->phase==3){
  unsigned char extra;ssize_t n=recv(s->client,&extra,1,MSG_PEEK);
  if(n>=0||!again())drop(s);
  return 0;
 }
 return -1;
}
int mu_siw2_socket_close(MuSiw2Socket*s){
 if(!owner(s))return -1;
 drop(s);if(s->listener>=0)close(s->listener);s->listener=-1;
 /* Do not unlink pathname: original owner owns the cleanup barrier. */
 return 0;
}
