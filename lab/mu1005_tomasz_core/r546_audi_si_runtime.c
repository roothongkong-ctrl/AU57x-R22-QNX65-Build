/* SPDX-License-Identifier: GPL-3.0-only */
#include "r546_audi_si_runtime.h"
#include <unistd.h>
int r546_audi_si_prepare(struct r546_audi_si_runtime*r,uint32_t epoch,
 void*airplay,const struct cp_s4_external*ext,const struct cp_stock_owner*stock,
 const struct cp_session*ap,const struct cp_identification*id,
 int(*peer)(void*,uint32_t),void*ctx,const MuSiDioOps*dio,char*const env[],
 const char*lib,int(*endpoint_owned)(void*,pid_t,uint32_t,const MuCprxRemoteEndpoint*)){
 if(!r||r->si.phase!=R536_FRESH||r->dio.child.launch.attempted||
    !dio||!dio->admit||!dio->cleanup||!env||!lib||!*lib||!endpoint_owned)
  return CP_WCP_DENIED;
 int rc=r536_prepare(&r->si,epoch,airplay,ext,stock,ap,id,peer,ctx);
 if(rc!=CP_WCP_OK)return rc;
 if(cp_cloud_prefer_stock_dual_band(&r->si.cloud)!=CP_CLOUD_OK){
  cp_s4_revoke(&r->si.session);r->si.phase=R536_REJECTED;
  return CP_WCP_DENIED;
 }
 r->dio.original=*dio;r->dio.env=env;r->dio.library=lib;
 r->dio.endpoint_owned=endpoint_owned;
 return CP_WCP_OK;
}
static int listener_live(struct r546_audi_si_runtime*r){
 return r->listener_owner&&r->listener_peer&&r->si.session.ext.wired_idle&&
  r->listener_owner(r->listener_ctx,r->si.session.epoch)==1&&
  r->si.session.ext.wired_idle(r->si.session.ext.opaque)==1;
}
void r546_audi_si_cancel_listener(struct r546_audi_si_runtime*r){
 if(!r||!r->listener_open)return;
 (void)close(r->listener_fd);r->listener_fd=-1;r->listener_open=0;
 /* Accepted fd, if any, belongs to the existing socket worker. */
}
int r546_audi_si_listen(struct r546_audi_si_runtime*r,void*ctx,
 int(*owner)(void*,uint32_t),int(*peer)(void*,int,uint32_t)){
 if(!r||r->si.phase!=R536_PREPARED||r->listener_attempted||
    r->si.worker.attached||r->si.bridge.closed||r->si.cloud.started||
    !owner||!peer)return CP_CLOUD_ORDER;
 r->listener_ctx=ctx;r->listener_owner=owner;r->listener_peer=peer;
 if(!listener_live(r))return CP_CLOUD_PROOF;
 r->listener_attempted=1;
 r->listener_fd=cp_s4_listener_open();
 if(r->listener_fd<0)return CP_CLOUD_PROOF;
 r->listener_open=1;
 if(!listener_live(r)){r546_audi_si_cancel_listener(r);return CP_CLOUD_PROOF;}
 return CP_CLOUD_OK;
}
int r546_audi_si_tick(struct r546_audi_si_runtime*r,
 const struct cp_wcp_r45_remote_owner*ro,const struct cp_cloud_owner*co,
 const MuCprxRemoteEndpoint*e,const char*iface,uint64_t now){
 if(!r||r->si.phase!=R536_PREPARED||r->si.join.phase!=R533_JOIN_IDLE)
  return CP_CLOUD_BAD;
 if(r->listener_open){
  if(r->si.worker.attached||!listener_live(r)){
   r546_audi_si_cancel_listener(r);
   if(!r->si.worker.attached)cp_s4_tcp_eof(&r->si.bridge);
   return CP_CLOUD_PROOF;
  }
  int rc=cp_s4_listener_accept(r->listener_fd,&r->si.worker,
   &r->si.bridge,r->listener_peer,r->listener_ctx);
  if(rc==CP_LK_BACKPRESSURE)return CP_CLOUD_RETRY;
  if(rc==CP_LK_OWNER&&!r->si.bridge.closed)return CP_CLOUD_RETRY;
  r546_audi_si_cancel_listener(r);
  if(rc!=CP_LK_OK)return CP_CLOUD_PROOF;
  if(!listener_live(r)){cp_s4_socket_abort(&r->si.worker);return CP_CLOUD_PROOF;}
 }
 /* Only the existing SI coordinator can launch and reap its child.
  * Original auth and association gate every launch, including retries. */
 return mu_si_dio_cloud_tick(&r->dio,&r->si.remote,&r->si.worker,&r->si.bridge,
  ro,&r->si.bt,&r->si.cloud,co,e,iface,now);
}
