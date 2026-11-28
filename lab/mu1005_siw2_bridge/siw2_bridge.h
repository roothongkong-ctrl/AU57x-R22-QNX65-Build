/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_BRIDGE_H
#define MU1005_SIW2_BRIDGE_H
#include "si_controller.h"
/* One binding for the life of the actual original SI owner. The wire
 * frame is delivered on that owner, not on a socket worker. Native ops
 * must be the MU1005 original callbacks, never borrowed MU1316 addresses.
 * peer_verified checks the real daemon fd, current session and phone
 * authorization independently of request fields (including cleanup). */
typedef struct {
 void *ctx;
 int (*owner_verified)(void*);
 int (*peer_verified)(void*,int,const struct si_request*);
 struct si_native_ops ops;
} MuSiw2Binding;
int mu_siw2_bind(const MuSiw2Binding*,uint64_t);
int mu_siw2_dispatch(int,const unsigned char[SI_WIRE_SIZE],unsigned char[SI_WIRE_SIZE]);
int mu_siw2_tick(void);
/* Native spawn proof and child FD proof are distinct from daemon admission.
 * Both callbacks execute on the same original SI owner. */
typedef struct {
 int (*spawn_verified)(void*,uint32_t,uint32_t,uint32_t);
 int (*event_verified)(void*,int,const struct si_child_state*);
} MuSiw2ChildBinding;
int mu_siw2_bind_child(const MuSiw2ChildBinding*);
int mu_siw2_note_child_started(uint32_t,uint32_t,uint32_t);
int mu_siw2_child_dispatch(int,const unsigned char[SI_CHILD_STATE_SIZE],unsigned char[SI_WIRE_SIZE]);
#endif
