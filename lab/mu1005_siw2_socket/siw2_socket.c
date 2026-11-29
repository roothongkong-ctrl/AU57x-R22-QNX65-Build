/* SPDX-License-Identifier: GPL-3.0-only */
#define _GNU_SOURCE 1
#include "siw2_socket.h"
#include <sys/stat.h>
#include <stddef.h>
#include <stdio.h>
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
static int dir_matches(const MuSiw2Socket*s){
 struct stat st;
 return !lstat(s->dir,&st)&&S_ISDIR(st.st_mode)&&(st.st_mode&07777)==0700&&
 st.st_uid==geteuid()&&st.st_gid==getegid()&&st.st_dev==s->dir_dev&&st.st_ino==s->dir_ino;
}
static int path_matches(const MuSiw2Socket*s){
 struct stat st;
 return dir_matches(s)&&!lstat(s->path,&st)&&S_ISSOCK(st.st_mode)&&
 st.st_uid==geteuid()&&st.st_gid==getegid()&&(st.st_mode&07777)==0600&&
 st.st_dev==s->path_dev&&st.st_ino==s->path_ino;
}
static int peer(const MuSiw2Socket*s,int fd){
 if(s->owns_path){
  uid_t u;gid_t g;
  if(!path_matches(s))return 0;
#ifdef __QNXNTO__
  if(getpeereid(fd,&u,&g))return 0;
#elif defined(__linux__)
  struct ucred cr;socklen_t n=sizeof cr;
  if(getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&cr,&n)||n!=sizeof cr)return 0;
  u=cr.uid;g=cr.gid;
#else
  (void)fd;return 0;
#endif
  if(u!=s->peer_uid||g!=s->peer_gid)return 0;
 }
 return s->proof.peer(s->proof.ctx,fd)==1;
}
static void drop(MuSiw2Socket*s){
 if(s->client>=0)close(s->client);
 s->client=-1;s->phase=0;s->received=s->sent=0;s->deadline=0;
 memset(s->in,0,sizeof s->in);memset(s->out,0,sizeof s->out);
}
void mu_siw2_socket_init(MuSiw2Socket*s){if(s){memset(s,0,sizeof *s);s->listener=s->client=-1;}}
int mu_siw2_socket_adopt(MuSiw2Socket*s,int fd,const MuSiw2SocketProof*p){
 struct sockaddr_un a;socklen_t len=sizeof a;int type=0;socklen_t n=sizeof type;
 if(!s||s->owns_path||s->listener>=0||s->client>=0||fd<0||!p||!p->owner||!p->peer||p->owner(p->ctx)!=1||
 getsockname(fd,(struct sockaddr*)&a,&len)||a.sun_family!=AF_UNIX||
 getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&n)||type!=SOCK_STREAM)return -1;
#ifdef SO_ACCEPTCONN
 int listening=0;n=sizeof listening;
 if(getsockopt(fd,SOL_SOCKET,SO_ACCEPTCONN,&listening,&n)||!listening)return -1;
#endif
 if(nonblock_cloexec(fd)||p->owner(p->ctx)!=1)return -1;
 s->proof=*p;s->listener=fd;return 0;
}
int mu_siw2_socket_open(MuSiw2Socket*s,const char*dir,uid_t uid,gid_t gid,const MuSiw2SocketProof*p){
 struct sockaddr_un a;struct stat st,inode;int fd=-1;size_t n;
 if(!s||s->owns_path||s->listener>=0||s->client>=0||!p||!p->owner||!p->peer||
 p->owner(p->ctx)!=1||!dir||dir[0]!='/'||(n=strlen(dir))<2||
 n+sizeof("/si.sock")>sizeof a.sun_path||n+sizeof("/si.sock")>sizeof s->path||
 dir[n-1]=='/'||strstr(dir,"//")||strstr(dir,"/../")||strstr(dir,"/./")||
 !strcmp(dir+n-2,"/.")||(n>=3&&!strcmp(dir+n-3,"/.."))||
 lstat(dir,&st)||!S_ISDIR(st.st_mode)||(st.st_mode&07777)!=0700||
 st.st_uid!=geteuid()||st.st_gid!=getegid())return -1;
 MuSiw2Socket v;mu_siw2_socket_init(&v);v.proof=*p;
 memcpy(v.dir,dir,n+1);v.dir_dev=st.st_dev;v.dir_ino=st.st_ino;
 (void)snprintf(v.path,sizeof v.path,"%s/si.sock",dir);
 if(lstat(v.path,&inode)==0||errno!=ENOENT||!dir_matches(&v))return -1;
 fd=socket(AF_UNIX,SOCK_STREAM,0);
 if(fd<0)return -1;
 if(nonblock_cloexec(fd)||!dir_matches(&v)||p->owner(p->ctx)!=1){close(fd);return -1;}
 memset(&a,0,sizeof a);a.sun_family=AF_UNIX;memcpy(a.sun_path,v.path,strlen(v.path)+1);
#ifdef __QNXNTO__
 a.sun_len=(unsigned char)SUN_LEN(&a);
 if(bind(fd,(struct sockaddr*)&a,(socklen_t)SUN_LEN(&a))){
#else
 if(bind(fd,(struct sockaddr*)&a,(socklen_t)(offsetof(struct sockaddr_un,sun_path)+strlen(v.path)+1))){
#endif
  close(fd);return -1;
 }
 /* Only remove the inode created by this bind. A path with uncertain
  * identity is left for the original owner to resolve, never unlinked. */
 if(!dir_matches(&v)||lstat(v.path,&inode)||!S_ISSOCK(inode.st_mode)||
 inode.st_uid!=geteuid()||inode.st_gid!=getegid()){close(fd);return -1;}
 v.path_dev=inode.st_dev;v.path_ino=inode.st_ino;v.owns_path=1;
 v.peer_uid=uid;v.peer_gid=gid;
 if(chmod(v.path,0600)||!path_matches(&v)||listen(fd,2)||p->owner(p->ctx)!=1){
  close(fd);
  /* Keep a recoverable lease even when initialization fails after bind.
   * No native command has been admitted, but release is explicit. */
  *s=v;return -1;
 }
 v.listener=fd;*s=v;return 0;
}
int mu_siw2_socket_release(MuSiw2Socket*s,int(*restored)(void*)){
 if(!owner(s)||!s->owns_path||s->listener>=0||s->client>=0||!restored||
 restored(s->proof.ctx)!=1||!owner(s)||!path_matches(s))return -1;
 if(unlink(s->path))return -1;
 s->owns_path=0;s->path[0]=s->dir[0]=0;return 0;
}
int mu_siw2_socket_tick(MuSiw2Socket*s,uint64_t now){
 if(!owner(s)||s->listener<0||!now||now<s->last||now>UINT64_MAX-3000)return -1;
 s->last=now;
 if(s->owns_path&&!path_matches(s)){drop(s);return -1;}
 if(mu_siw2_tick()!=0)return -1;
 if(!owner(s))return -1;
 if(s->client>=0&&(now>=s->deadline||!peer(s,s->client))){drop(s);return 0;}
 if(s->client<0){
  int fd=accept(s->listener,NULL,NULL);
  if(fd<0)return again()?0:-1;
  if(nonblock_cloexec(fd)||safe_send(fd)||!peer(s,fd)){close(fd);return 0;}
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
  if(!peer(s,s->client)){drop(s);return 0;}
  int rc;
  if(!memcmp(s->in,"SIW2",4))rc=mu_siw2_dispatch(s->client,s->in,s->out);
  else if(!memcmp(s->in,"SIA3",4))rc=mu_siw2_child_dispatch(s->client,s->in,s->out);
  else rc=-1;
  if(rc||!owner(s)||!peer(s,s->client)){drop(s);return 0;}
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
 /* Owned path stays reserved until mu_siw2_socket_release proves restore. */
 return 0;
}
