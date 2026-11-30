/* Original Congo daemon startup, worker/supervisor only. NO INSTALL.
 * No authentication replacement, no process-name kill, no shell commands.
 * The verified original owner must maintain exclusive authority throughout. */
#ifndef MU1005_CONGO_DAEMON_START_H
#define MU1005_CONGO_DAEMON_START_H
#include <sys/types.h>
#include <stdint.h>
typedef struct {
 const char *root,*libraries,*pairdir,*gate,*dio_up,*btmac;
 char *const *base_env;
 void *ctx;
 /* Also pin the exact child exec helper in the protected root. */
 int (*admit)(void*,const char*,const char*,const char*,const char*);
 int (*auth_device_owned)(void*);
 /* Verify exact child executable AND listener ownership; a helper PID
  * before exec or an unrelated TCP listener is not readiness. */
 int (*listener_owned)(void*,pid_t,unsigned);
} MuCongoDaemonConfig;
/* Supervisor-thread diagnostic only. No authentication success implied.
 * detail is errno for device/wait/spawn errors, raw wait status for exit.
 * timed_out preserves the last observed blocking reason. */
typedef enum {
 MU_CONGO_START_NONE=0, MU_CONGO_WAIT_DEVICE, MU_CONGO_WAIT_AUTH,
 MU_CONGO_PAIR_START, MU_CONGO_WAIT_PAIR_LISTENER, MU_CONGO_PAIR_EXIT,
 MU_CONGO_PAIR_WAIT_ERROR, MU_CONGO_DAEMON_START,
 MU_CONGO_WAIT_DAEMON_LISTENER, MU_CONGO_DAEMON_EXIT,
 MU_CONGO_DAEMON_WAIT_ERROR, MU_CONGO_AUTH_LOST,
 MU_CONGO_ADMISSION_LOST, MU_CONGO_LISTENER_LOST, MU_CONGO_START_READY
} MuCongoStartReason;
typedef struct {
 MuCongoDaemonConfig config;
 pid_t pair,daemon;
 uint64_t deadline;
 int phase;
 MuCongoStartReason reason;
 int detail, timed_out;
 uint64_t stop_deadline;
 unsigned stop_sent;
 int stop_failed;
} MuCongoDaemonStart;
/* 0 pending; 1 both exact original listeners verified; -1 terminal.
 * The config and its strings are immutable until both children retire. */
int mu_congo_daemon_begin(MuCongoDaemonStart*,const MuCongoDaemonConfig*,uint64_t);
int mu_congo_daemon_tick(MuCongoDaemonStart*,uint64_t);
/* 0 retired; 1 still live; -1 unknown. Never signal/kill. */
int mu_congo_daemon_reap(MuCongoDaemonStart*);
/* After admission revocation and OEM withdrawal, request graceful exit of
 * only the exact direct children, main then pair. Caller is sole waiter;
 * released() proves OEM owner/hardware quiescence each time, not PID absence.
 * 0 children gone, 1 pending, -1 uncertain/timeout (no escalation).
 * Not a proof of OEM restoration. Never reuse the state after failure. */
int mu_congo_daemon_stop_tick(MuCongoDaemonStart*,uint64_t,int(*)(void*),void*);
#endif
