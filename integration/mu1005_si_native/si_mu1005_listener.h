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
/* R564: exact original activation call 0x183ce4 loads s_pInstance
 * via GOT slot 0x1c3f3c, whose symbol is at 0x1c68a0.
 * R563: controller constructor registers its +0xd8 listener. */
#define MU_SI_CONTROLLER_PTR 0x1c68a0u
#define MU_SI_CONTROLLER_LISTENER_OFF 0xd8u
/* Cross-check original singleton and listener; no lifetime or readiness claim. */
int mu_si_controller_snapshot(const struct mu_si_reader *,uint32_t *);
#endif
