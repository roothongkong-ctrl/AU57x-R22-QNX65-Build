/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SI_LIFECYCLE_NOTICE_H
#define MU1005_SI_LIFECYCLE_NOTICE_H
#include <stdint.h>
#define MU_SI_NOTICE_APP 1u
#define MU_SI_NOTICE_SYSTEM 2u
#define MU_SI_NOTICE_WATCHDOG 4u
/* Snapshot of forwarded original lifecycle calls, for a future actual
 * owner. Does not grant controller access, queue access or startup
 * permission. No raw object pointer escapes the original call. */
int mu_si_lifecycle_notice(unsigned *,uint64_t *);
#endif
