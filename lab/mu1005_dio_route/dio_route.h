/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_DIO_ROUTE_H
#define MU1005_DIO_ROUTE_H
#include <stddef.h>
#include "si_dio_cloud.h"
#include "auto_routes.h"
/* Actual R45 original-RFCOMM transport + OEM DIO implementation.
 * This is an alternative consumer of port 57342, not a second listener
 * alongside the LuKa daemon. All pointers belong to the original owner. */
typedef struct {
 MuSiDioCloud *dio;
 struct cp_wcp_r45_remote *remote;
 struct cp_s4_socket_io *socket;
 struct cp_s4_tcp_bridge *bridge;
 const struct cp_wcp_r45_remote_owner *remote_owner;
 struct cp_wcp_autoconnect *auto_connect;
 struct cp_cloud_pipeline *pipeline;
 const struct cp_cloud_owner *cloud_owner;
 /* Optional: for direct first-connect, admit the actual BT transport FD
  * before a phone has connected. If already attached, legacy path works. */
 int (*peer_verified)(void*,int,uint32_t);
 void *peer_ctx;
} MuDioRouteBinding;
typedef struct {
 void *ctx;
 int (*probe)(void*);
 /* Configure actual owner and bootstrap before opening the one R14 listener. */
 int (*configure)(void*,uint32_t,MuDioRouteBinding*);
 int (*owner)(void*,uint32_t);
 uint64_t (*clock_ms)(void*);
 /* 1 verified endpoint and iface; 0 not ready; -1 failure. */
 int (*endpoint)(void*,uint32_t,const MuCprxRemoteEndpoint**,const char**);
 /* Initiate/pump the original cancellation, not an arbitrary process kill.
  * Must also handle pre-bootstrap and ambiguous configuration failures. */
 int (*stop_original)(void*,uint32_t);
 int (*restored)(void*,uint32_t);
} MuDioRouteOps;
typedef struct {
 MuDioRouteOps ops;
 MuDioRouteBinding b;
 uint32_t epoch,last_epoch;
 uint64_t last_ms;
 int started,configured,stopping,failed,listener;
} MuDioRoute;
int mu_dio_route_init(MuDioRoute*,const MuDioRouteOps*);
MuAutoProvider mu_dio_route_provider(MuDioRoute*);
#endif
