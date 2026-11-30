/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_BT_LIVE_MATCH_H
#define MU1005_BT_LIVE_MATCH_H
#include "bt_startup_snapshot.h"
#include "bt_owner_identity.h"
typedef struct {uint32_t service,util,comm;} MuBtLiveMatch;
/* Caller owns original lifecycle lease throughout. Discover twice and
 * compare against any supplied hints. Matching is not owner authorization. */
static inline int mu_bt_match_live(int(*read_live)(void*,uint32_t,void*,size_t),
 void*ctx,uint32_t service_hint,uint32_t util_hint,uint32_t comm_hint,MuBtLiveMatch*out){
 MuBtLiveMatch a={0},b={0};
 if(!out)return 0;
 *out=a;
 if(!read_live||!mu_bt_sdk_lifecycle_sites(read_live,ctx))return 0;
 a.service=mu_bt_sdk_service_address(read_live,ctx);
 if(!a.service||!mu_bt_library_biases(read_live,ctx,&a.util,&a.comm)||
    (service_hint&&service_hint!=a.service)||(util_hint&&util_hint!=a.util)||
    (comm_hint&&comm_hint!=a.comm))return 0;
 b.service=mu_bt_sdk_service_address(read_live,ctx);
 if(!b.service||!mu_bt_library_biases(read_live,ctx,&b.util,&b.comm)||
    a.service!=b.service||a.util!=b.util||a.comm!=b.comm)return 0;
 *out=a;return 1;
}
#endif
