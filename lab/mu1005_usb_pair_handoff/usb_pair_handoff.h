/* SPDX-License-Identifier: GPL-3.0-only
 * Optional USB-assisted first pairing coordinator. No pairing implementation,
 * credential extraction, persistent writes, or original driver installation.
 * All callbacks must come from the genuine serialized original owner.
 */
#ifndef MU1005_USB_PAIR_HANDOFF_H
#define MU1005_USB_PAIR_HANDOFF_H
#include "paired_start.h"
typedef struct {
 uint64_t cycle,last_cycle;
 uint32_t generation;
 int armed;
} MuUsbPairHandoff;
/* saved() must positively attest user-approved native wireless pairing
 * saved for this exact USB cycle and same paired ACL, not ordinary BT pairing. */
int mu_usb_pair_arm(MuUsbPairHandoff*,MuPairedStart*,uint64_t,
 int(*saved)(void*,uint64_t,uint32_t));
/* ended() independently attests original USB teardown and old callback drain.
 * saved() must still attest the same native wireless pairing record.
 * Fresh wireless authentication through existing controller remains mandatory. */
int mu_usb_pair_finish(MuUsbPairHandoff*,MuPairedStart*,uint64_t,
 int(*saved)(void*,uint64_t,uint32_t),int(*ended)(void*,uint64_t,uint32_t));
#endif
