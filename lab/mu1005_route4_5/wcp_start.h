/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_WCP_START_H
#define MU1005_WCP_START_H
#include "supervised_startup.h"
typedef struct {
 char si_dir[108],cprx_dir[108],si[108],cprx[108];
 struct stat sd,cd,ss;
 uid_t uid;gid_t gid;
 void *ctx;
 int (*verified)(void*,const char*,const char*);
 int configured;
} MuWcpPrivateLease;
/* Stable storage in the original btstack process, zero-initialized.
 * Called by the genuine supervisor, never by an unrelated daemon.
 * No automatic activation: the original lifecycle/owner provider must
 * be wired before deployment. Do not free while owner can hold references. */
typedef struct {
 MuDaemonSupervisor daemon;
 MuSupervisedStartup startup;
 MuBtNotifyBinding notify;
 MuBtQueuePulseBinding queue;
 int fd,phase;
 MuWcpPrivateLease private_lease;
} MuWcpStart;
/* Start the actual donor daemon in inherited ACK mode, using existing
 * supervisor/READY protocol, then keep the descriptor for the stock AO.
 * The caller supplies verified binary identity and ACK capability. */
#define MU_WCP_START_WAIT 1
/* 0 prepared, 1 original startup not ready (no child spawned), <0 failure.
 * Authorization and genuine lifetime lease are checked before and after
 * the blocking donor READY handshake; caller remains the supervisor. */
int mu_wcp_start_begin(MuWcpStart*,const MuBtNotifyBinding*,const MuBtQueuePulseBinding*,
 const char*,char*const[],int(*)(void*,const char*),void*,int(*)(void*,const char*),void*,
 int(*)(void*),void*);
/* Actual adapted donor startup configuration. Both directories are existing
 * owner-pinned private directories. SI socket must already exist; CPRX
 * may be created by the original DIO owner after session admission.
 * The independent witness must verify original SI/DIO owner and path
 * lifetime, not just the filesystem permissions. */
typedef struct {
 const char *si_dir,*cprx_dir;
 uid_t uid;
 gid_t gid;
 void *ctx;
 int (*verified)(void*,const char*,const char*);
} MuWcpPrivateConfig;
int mu_wcp_start_begin_private(MuWcpStart*,const MuBtNotifyBinding*,const MuBtQueuePulseBinding*,
 const char*,char*const[],const MuWcpPrivateConfig*,int(*)(void*,const char*),void*,
 int(*)(void*,const char*),void*,int(*)(void*),void*);
/* Drive from original startup supervisor. 1=queued, not connected.
 * 0=waiting; -1=terminal/retain resources for certified withdrawal. */
int mu_wcp_start_poll(MuWcpStart*,int(*)(void*),void*);
/* Cancel only before first poll. Once queue bootstrap has begun, the
 * original owner must withdraw and retire; no forced close or kill. */
int mu_wcp_start_cancel_unpublished(MuWcpStart*);
#endif
