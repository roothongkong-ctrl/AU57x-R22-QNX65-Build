/* SPDX-License-Identifier: GPL-3.0-only */
#include "r546_audi_si_runtime.h"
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
int r546_audi_si_tick(struct r546_audi_si_runtime*r,
 const struct cp_wcp_r45_remote_owner*ro,const struct cp_cloud_owner*co,
 const MuCprxRemoteEndpoint*e,const char*iface,uint64_t now){
 if(!r||r->si.phase!=R536_PREPARED||r->si.join.phase!=R533_JOIN_IDLE)
  return CP_CLOUD_BAD;
 /* Only the existing SI coordinator can launch and reap its child.
  * Original auth and association gate every launch, including retries. */
 return mu_si_dio_cloud_tick(&r->dio,&r->si.remote,&r->si.worker,&r->si.bridge,
  ro,&r->si.bt,&r->si.cloud,co,e,iface,now);
}
