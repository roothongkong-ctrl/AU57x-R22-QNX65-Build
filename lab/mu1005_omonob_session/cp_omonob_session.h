/* SPDX-License-Identifier: GPL-3.0-only
 * Adapter for the unchanged omonob receiver's observed pk.txt contract.
 * Does not open Bluetooth, claim authentication, start a receiver or alter OEM files.
 */
#ifndef CP_OMONOB_SESSION_H
#define CP_OMONOB_SESSION_H
#include "cp_csm.h"
struct cp_omonob_session {
 struct cp_session value;
 char public_key[65];
};
/* Caller owns and must preserve the live AP/address/identity strings and
 * independently prove that they belong to the current receiver/session.
 * Read pk.txt from that receiver only; never substitute a fixture key.
 * Storage must not be copied or moved while value.public_key is in use.
 * Only the pinned receiver's observed 5000 and RAM-trial 15000 port
 * variants are accepted; the caller must supply the live port. */
int cp_omonob_session_init(struct cp_omonob_session *out,
 const struct cp_session *live,const char *pk,size_t pk_len);
#endif
