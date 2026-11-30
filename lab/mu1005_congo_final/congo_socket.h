/* R105.382: one nonblocking socket, on certified serialized owner only.
 * Caller owns fd and supplies authentic daemon identity and no-SIGPIPE setup.
 * No blocking I/O, no native SDK calls on a socket worker, no fd reuse.
 */
#ifndef MU1005_CONGO_SOCKET_H
#define MU1005_CONGO_SOCKET_H
#include "congo_owner_session.h"
#include "congo_lifecycle.h"
#include <sys/socket.h>
#include <fcntl.h>
#include <errno.h>
#include <poll.h>
typedef struct {CongoOwnerSession *owner;CongoLifecycleTx tx;int fd,closed;
 int (*fd_live)(void*,int);void *ctx;} CongoSocket;
static inline int congo_socket_init(CongoSocket*s,CongoOwnerSession*o,int fd,
 int(*fd_live)(void*,int),void*ctx){
 if(!s||s->owner||!congo_owner_ok(o)||fd<0||!fd_live||fd_live(ctx,fd)!=1)return -1;
 int flags=fcntl(fd,F_GETFL);if(flags<0||!(flags&O_NONBLOCK))return -1;
 s->owner=o;s->fd=fd;s->fd_live=fd_live;s->ctx=ctx;return 0;
}
static inline int congo_socket_fail(CongoSocket*s){
 s->closed=1;return congo_owner_revoke(s->owner);
}
/* Return 0 idle, 1 progress, -1 terminal. Caller closes its own fd. */
static inline int congo_socket_step(CongoSocket*s){
 if(!s||!congo_owner_ok(s->owner)||s->closed)return -1;
 CongoOwnerSession*o=s->owner;
 if(o->revoked||o->ops.wired_idle(o->ops.ctx)!=1||s->fd_live(s->ctx,s->fd)!=1)
  return congo_socket_fail(s);
 if(s->tx.phase==2){s->closed=1;return -1;}
 int output=0;const uint8_t*p=0;size_t n=0;
 AuIpcStream*i=o->data.ipc;
 if(i){
  int live=congo_lifecycle_scope(&o->data,0),ended=congo_lifecycle_scope(&o->data,1);
  if(!live&&!ended)return congo_socket_fail(s);
  if(live&&(o->ops.link_matches(o->ops.ctx,o->connect.generation,o->data.map.connection,o->data.map.generation)!=1||au_ipc_pump(i)))return congo_socket_fail(s);
  output=congo_lifecycle_peek(&s->tx,&o->data,&p,&n);
  if(output<0)return congo_socket_fail(s);
 }
 /* Read only one header or its payload per step, reserving a queue slot.
  * The TCP stream remains the backpressure buffer, including before RF bind. */
 size_t cap=0;
 if((!i&&!o->pending)||(i&&congo_lifecycle_scope(&o->data,0)&&s->tx.phase==1&&i->pending_count<AU_RF_QSIZE)){
  size_t target=8;
  if(o->stream.used>=8){CongoHeader h;if(congo_header_decode(o->stream.bytes,o->stream.used,&h))return congo_socket_fail(s);target+=h.length;}
  if(o->stream.used>=target)return congo_socket_fail(s);
  cap=target-o->stream.used;
 }
 struct pollfd f={s->fd,(short)((cap?POLLIN:0)|(output>0?POLLOUT:0)),0};
 int r=poll(&f,1,0);
 if(r<0)return errno==EINTR?0:congo_socket_fail(s);
 if(!r)return 0;
 if(f.revents&(POLLERR|POLLHUP|POLLNVAL))return congo_socket_fail(s);
 int progress=0;
 if((f.revents&POLLOUT)&&output>0){
#ifdef MSG_NOSIGNAL
  int flags=MSG_NOSIGNAL;
#else
  int flags=0; /* caller verified socket no-SIGPIPE policy */
#endif
  ssize_t z=send(s->fd,p,n,flags);
  if(z>0){if(congo_lifecycle_commit(&s->tx,&o->data,(size_t)z))return congo_socket_fail(s);progress=1;}
  else if(!z||(errno!=EINTR&&errno!=EAGAIN&&errno!=EWOULDBLOCK))return congo_socket_fail(s);
 }
 if((f.revents&POLLIN)&&cap){
  uint8_t buf[1024];if(cap>sizeof buf)cap=sizeof buf;
  ssize_t z=recv(s->fd,buf,cap,0);
  if(z>0){if(congo_owner_feed(o,buf,(size_t)z))return congo_socket_fail(s);progress=1;}
  else if(!z||(errno!=EINTR&&errno!=EAGAIN&&errno!=EWOULDBLOCK))return congo_socket_fail(s);
 }
 return progress;
}
#endif
