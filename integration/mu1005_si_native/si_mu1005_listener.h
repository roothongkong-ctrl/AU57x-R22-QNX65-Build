/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SI_LISTENER_H
#define MU1005_SI_LISTENER_H
#include "si_mu1005_layout.h"
/* R562: original getter at 0x129ea0 accepts IDs 1..5 and returns
 * s_listenerArray[id]. Use the same read-only lookup, not donor addresses.
 * The reader must be scoped to the verified target process and mapping.
 * A snapshot is not an owner lease or an authenticated session. */
#define MU_SI_LISTENER_ARRAY 0x1c4be8u
#define MU_SI_LISTENER_GETTER 0x129ea0u
int mu_si_listener_snapshot(const struct mu_si_reader *,uint32_t,uint32_t *);
#endif
