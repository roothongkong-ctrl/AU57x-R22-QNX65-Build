/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_CONGO_BOOT_ENTRY_H
#define MU1005_CONGO_BOOT_ENTRY_H
#include "congo_auto_start.h"
/* Load this library only in exact OEM btstack. The QNX constructor arms
 * the entry; the real native owner publishes immutable process-lifetime
 * bindings once available. No artificial owner or authentication witness.
 * 0 worker scheduled; 1 not armed; -1 invalid/duplicate/launch failure.
 * Binding storage stays alive until process exit. */
int mu_congo_boot_bind(const MuCongoAutoConfig*);
void mu_congo_boot_request_stop(void);
/* 0 unarmed, 1 waiting for bindings, 2 worker running, 3 stopped,
 * -1 failed; status is not a Bluetooth/CarPlay connection verdict. */
int mu_congo_boot_status(void);
#endif
