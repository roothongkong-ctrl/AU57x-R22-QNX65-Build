/* SPDX-License-Identifier: GPL-3.0-only
 * Caller owns verified receiver file FD, live AP, serialized native owner.
 * Does not register Bluetooth, grant MFi authority, or launch a receiver. */
#ifndef CP_OMONOB_S4_H
#define CP_OMONOB_S4_H
#include "cp_omonob_session.h"
#include "cp_step04_session.h"
int cp_omonob_bind_s4(struct cp_step04_session *,struct cp_omonob_session *,
 const struct cp_session *,int public_key_fd,
 int (*proof)(void *,uint32_t,uint32_t,struct cp_oem_assertions *),void *);
#endif
