#ifndef MU1005_BT_NOTIFY_BRIDGE_H
#define MU1005_BT_NOTIFY_BRIDGE_H
#include "bt_iap2_owner_handoff.h"
#include "bt_socket_worker.h"
/* Original notify is always called, including wrong-thread and nested
 * calls. Only the outermost original owner callback drives wireless. */
typedef void (*MuNotifyOriginal)(void*,unsigned char);
typedef struct {
 void *opaque;
 int (*on_owner)(void*);
 int (*enabled)(void*);
 void (*after)(void*);
 unsigned inside;
} MuNotifyGate;
int mu_notify_handoff_ready(Au98State);
void mu_notify_call(MuNotifyGate*,MuNotifyOriginal,void*,unsigned char);
/* Experimental QNX owner-only binding. Caller owns all referenced storage,
 * must prove mapped images, SDK lock exclusion and daemon identity.
 * No automatic hook installation. Keep DSO mapped until process exit. */
typedef struct {
 Au98Handoff *handoff;
 int *prepared_fd; /* owner-only storage, initially -1 */
 MuBtSocketWorker *worker; /* optional supervisor-started producer */
 Au98DispatchPolicy policy;
 Au98OwnerProof proof;
 MuBtOwner owner;
 int (*daemon_verified)(void*,int);
 void *daemon_context;
 /* Optional exact-FD ACK protocol capability, same caller-owned context.
  * NULL retains legacy protocol. Must not be inferred from port or PID. */
 int (*ack_daemon_verified)(void*,int);
 /* Explicit alternative, mutually exclusive with ACK. */
 Au98AckAttach wire_attach;
} MuBtNotifyBinding;
/* Real owner only, for an EMPTY worker-driven handoff. 1 = ready to try
 * attach, 0 = pending or stale unpublished socket discarded, -1 = invalid.
 * Does not publish; final OEM adoption rechecks all evidence. */
int mu_notify_worker_stage(MuBtNotifyBinding*);
int mu_bt_notify_bind(const MuBtNotifyBinding*);
/* Queue-only mode leaves original notification slot unchanged. */
int mu_bt_notify_bind_queue_only(const MuBtNotifyBinding*);
int mu_bt_notify_discovery_allowed(void);
int mu_bt_notify_periodic_dispatch(void);
/* Optional original-owner reconnect dispatch, installed after verified
 * queue/notify bind. No Bluetooth ACL connection is requested here.
 * Callback runs after existing handoff state update on the original AO.
 * Caller storage must remain live until original process retirement. */
int mu_bt_notify_set_reconnect(void (*dispatch)(void*,int),void*);
int mu_bt_notify_unbind(void);
#endif
