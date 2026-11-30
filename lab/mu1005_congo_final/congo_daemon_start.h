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
typedef struct {
 MuCongoDaemonConfig config;
 pid_t pair,daemon;
 uint64_t deadline;
 int phase;
} MuCongoDaemonStart;
/* 0 pending; 1 both exact original listeners verified; -1 terminal.
 * The config and its strings are immutable until both children retire. */
int mu_congo_daemon_begin(MuCongoDaemonStart*,const MuCongoDaemonConfig*,uint64_t);
int mu_congo_daemon_tick(MuCongoDaemonStart*,uint64_t);
/* 0 retired; 1 still live; -1 unknown. Never signal/kill. */
int mu_congo_daemon_reap(MuCongoDaemonStart*);
#endif
