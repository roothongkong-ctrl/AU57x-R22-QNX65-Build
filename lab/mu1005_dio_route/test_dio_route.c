/* New route contract test; original DIO/phone calls are fixture symbols. */
#include "dio_route.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
static MuSiDioCloud d;static struct cp_wcp_r45_remote r;static struct cp_s4_socket_io w;
static struct cp_s4_tcp_bridge b;static struct cp_wcp_r45_remote_owner ro;
static struct cp_wcp_autoconnect a;static struct cp_cloud_pipeline p;
static struct cp_step04_session session;static struct cp_cloud_owner co;
static int connected,stops,clean,ticks,aborts,revokes,own=1,inbound,accept_ready,accept_calls,listener_fd=-1;static uint64_t time_ms=1;
static int idle(void*v){(void)v;return 1;}
static int probe(void*v){(void)v;return 1;}
static int owner(void*v,uint32_t e){(void)v;return own&&e==7;}
static uint64_t clk(void*v){(void)v;return time_ms++;}
static int verify(void*v,int fd,uint32_t e){(void)v;return fd>=0&&e==7;}
static int config(void*v,uint32_t e,MuDioRouteBinding*out){(void)v;session.epoch=e;b.epoch=e;b.session=&session;w.bridge=&b;w.attached=!inbound;p.bootstrap=&session;co.wired_idle=idle;*out=(MuDioRouteBinding){&d,&r,&w,&b,&ro,&a,&p,&co,verify,0};return 1;}
static int endpoint(void*v,uint32_t e,const MuCprxRemoteEndpoint**ep,const char**iface){(void)v;assert(e==7&&!*ep&&!*iface);return 0;}
static int request_stop(void*v,uint32_t e){(void)v;assert(e==7);stops++;return 1;}
static int restored(void*v,uint32_t e){return owner(v,e)&&clean;}
int mu_si_dio_cloud_tick(MuSiDioCloud*x,struct cp_wcp_r45_remote*y,struct cp_s4_socket_io*z,struct cp_s4_tcp_bridge*i,const struct cp_wcp_r45_remote_owner*j,struct cp_wcp_autoconnect*k,struct cp_cloud_pipeline*l,const struct cp_cloud_owner*m,const MuCprxRemoteEndpoint*n,const char*o,uint64_t t){assert(x==&d&&y==&r&&z==&w&&i==&b&&j==&ro&&k==&a&&l==&p&&m==&co&&!n&&!o&&t);ticks++;return CP_CLOUD_RETRY;}
/* Existing socket API boundary fixture; the real listener implementation is
 * separately exercised by R105.345's actual TCP integration. */
int cp_s4_listener_open(void){listener_fd=open("/dev/null",O_RDONLY);return listener_fd;}
int cp_s4_listener_accept(int fd,struct cp_s4_socket_io*x,struct cp_s4_tcp_bridge*y,int(*v)(void*,int,uint32_t),void*c){assert(fd==listener_fd&&x==&w&&y==&b&&v(c,fd,7));accept_calls++;if(!accept_ready)return CP_LK_BACKPRESSURE;x->attached=1;x->bridge=y;return CP_LK_OK;}
int cp_cloud_remote_session_at(const struct cp_cloud_pipeline*x,uint64_t t){assert(x==&p&&t);return connected;}
void cp_s4_socket_abort(struct cp_s4_socket_io*x){assert(x==&w);x->attached=0;aborts++;}
void cp_s4_revoke(struct cp_step04_session*x){assert(x==&session);revokes++;}
int mu_si_dio_retire(MuSiDioOwner*x,const MuSiDioOps*y,uint64_t e){(void)x;(void)y;(void)e;assert(0);return -1;}
int cp_cloud_wired_preempt(struct cp_cloud_pipeline*x){(void)x;assert(0);return -1;}
int cp_cloud_drive_remote_dio(struct cp_cloud_pipeline*x,uint64_t t){(void)x;(void)t;assert(0);return -1;}
int cp_cloud_remote_graceful_end(struct cp_cloud_pipeline*x,uint64_t t){(void)x;(void)t;assert(0);return -1;}
int cp_cloud_end(struct cp_cloud_pipeline*x){(void)x;assert(0);return -1;}
int main(void){
 MuDioRoute s={0};MuDioRouteOps o={0,probe,config,owner,clk,endpoint,request_stop,restored};
 assert(!mu_dio_route_init(&s,&o));MuAutoProvider q=mu_dio_route_provider(&s);
 assert(q.probe(q.ctx)==1&&!q.start(q.ctx,7));
 assert(!q.tick(q.ctx,7)&&ticks==1);connected=1;
 assert(q.tick(q.ctx,7)==1&&ticks==2);
 assert(!q.stop(q.ctx,7)&&stops==1&&aborts==1&&revokes==1);
 assert(q.tick(q.ctx,7)==-1&&ticks==2);
 clean=1;assert(q.stop(q.ctx,7)==1&&!s.started&&aborts==1);
 assert(q.start(q.ctx,7)==-1);
 puts("R105342_DIO_ROUTE_PROVIDER_CONTRACT_PASS_FIXTURE_ONLY");
 MuDioRoute direct={0};inbound=1;connected=0;assert(!mu_dio_route_init(&direct,&o));q=mu_dio_route_provider(&direct);
 assert(!q.start(q.ctx,7)&&direct.listener>=0&&!w.attached);
 assert(!q.tick(q.ctx,7)&&accept_calls==1&&ticks==2);
 accept_ready=1;assert(!q.tick(q.ctx,7)&&accept_calls==2&&ticks==3&&direct.listener==-1);
 assert(fcntl(listener_fd,F_GETFD)==-1);
 connected=1;assert(q.tick(q.ctx,7)==1);
 assert(q.stop(q.ctx,7)==1&&direct.listener==-1);
 puts("R105350_DIRECT_START_BEFORE_PHONE_TRANSPORT_PASS");return 0;
}
