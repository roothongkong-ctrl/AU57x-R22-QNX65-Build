/* SPDX-License-Identifier: GPL-3.0-only
 * Single original SI supervisor route, not a standalone loader.
 * All callback contexts and DIO environment must be supplied by the
 * actual OEM lifecycle owner and survive complete retirement.
 */
#ifndef R546_AUDI_SI_RUNTIME_H
#define R546_AUDI_SI_RUNTIME_H
#include "r536_audi_si_prepare.h"
#include "../mu1005_si_dio_owner/si_dio_cloud.h"
struct r546_audi_si_runtime {
 struct r536_audi_si si;
 MuSiDioCloud dio;
};
/* Exactly one initialization, one original SI loop. No second R537
 * tick or independent receiver process. No synthetic MFi proof. */
int r546_audi_si_prepare(struct r546_audi_si_runtime*,uint32_t,void*,
 const struct cp_s4_external*,const struct cp_stock_owner*,
 const struct cp_session*,const struct cp_identification*,
 int(*)(void*,uint32_t),void*,const MuSiDioOps*,char*const[],
 const char*,int(*)(void*,pid_t,uint32_t,const MuCprxRemoteEndpoint*));
int r546_audi_si_tick(struct r546_audi_si_runtime*,
 const struct cp_wcp_r45_remote_owner*,const struct cp_cloud_owner*,
 const MuCprxRemoteEndpoint*,const char*,uint64_t);
#endif
