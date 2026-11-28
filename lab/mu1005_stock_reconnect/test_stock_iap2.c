/* SPDX-License-Identifier: GPL-3.0-only */
#include "bt_notify_bridge.h"
#include "stock_iap2_request.h"
#include "cp_wcp_autoconnect.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 assert(mu_notify_handoff_ready(AU98_PUBLISHED)==1);
 assert(mu_notify_handoff_ready(AU98_EMPTY)==0);
 assert(mu_notify_handoff_ready(AU98_RETIRED)==-1);
 assert(mu_notify_handoff_ready(AU98_DRAINING)==-1);
 assert(mu_notify_handoff_ready(AU98_POISONED)==-1);
 MuStockIap2 s={0};MuStockIap2Request r={0};
 assert(mu_stock_iap2_request_snapshot(&s,1,&r)==0);
 assert(mu_stock_iap2_open(&s,1)==CP_WCP_OPEN_REJECTED);
 puts("R105326_NATIVE_REQUEST_REJECTS_ABSENT_PROVIDER_AND_UNCERTAIN_RETIREMENT");
 return 0;
}
