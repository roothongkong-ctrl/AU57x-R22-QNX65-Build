/* SPDX-License-Identifier: GPL-3.0-only
 * MU1005 original SI owner preparation, review-only.
 * Reuse the actual OEM-owned libairplay handle, live AP identity and the
 * existing R44/R45/R533 path. No donor startup hook, license substitution,
 * credentials, fabricated owner proof or independent receiver.
 */
#ifndef R536_AUDI_SI_PREPARE_H
#define R536_AUDI_SI_PREPARE_H
#include "r533_owner_join.h"
enum r536_phase { R536_FRESH=0, R536_PREPARED=1, R536_REJECTED=2 };
struct r536_audi_si {
 enum r536_phase phase;
 struct cp_stock_mfi stock;
 struct cp_step04_session session;
 struct cp_cloud_pipeline cloud;
 struct cp_s4_tcp_bridge bridge;
 struct cp_s4_socket_io worker;
 struct cp_wcp_autoconnect bt;
 struct cp_wcp_r45_remote remote;
 struct r533_owner_join join;
};
/* Call once on the original serialized SI owner, BEFORE the existing
 * verified listener accepts an RFCOMM stream. All identity/config strings
 * and callback contexts are borrowed for this one generation. On failure
 * do not retry using the same storage; original owner handles retirement.
 * OEM startup callback and true owner/lease providers remain prerequisites.
 */
static inline int r536_prepare(struct r536_audi_si *s,uint32_t epoch,
 void *original_airplay,const struct cp_s4_external *external,
 const struct cp_stock_owner *stock_owner,const struct cp_session *ap,
 const struct cp_identification *id,int(*peer_authorized)(void*,uint32_t),
 void *peer_ctx) {
 if(!s||s->phase!=R536_FRESH)return CP_WCP_DENIED;
 s->phase=R536_REJECTED;
 if(!epoch||!original_airplay||!external||!stock_owner||!ap||!id||
    !peer_authorized||!external->wired_idle||
    external->wired_idle(external->opaque)!=1)
  return CP_WCP_DENIED;
 cp_cloud_init(&s->cloud);
 if(cp_s4_init(&s->session,&s->stock,epoch,external)!=CP_LK_OK)
  return CP_WCP_DENIED;
 if(cp_s4_prepare_stock_mfi(&s->session,original_airplay,stock_owner)!=CP_LK_OK||
    cp_cloud_bind_bootstrap(&s->cloud,&s->session,ap,id)!=CP_CLOUD_OK||
    cp_s4_tcp_init(&s->bridge,&s->session,peer_authorized,peer_ctx)!=CP_LK_OK) {
  cp_s4_revoke(&s->session);
  return CP_WCP_DENIED;
 }
 s->phase=R536_PREPARED;
 return CP_WCP_OK;
}
/* Use existing cp_s4_listener_accept with &worker and &bridge after
 * preparation. One original SI owner, one socket, no second reader.
 * Successful return transfers the same socket to existing cloud loop.
 */
static inline int r536_tick(struct r536_audi_si*s,
 const struct cp_wcp_r45_remote_owner*ro,const struct cp_cloud_owner*co,
 uint64_t now) {
 if(!s||s->phase!=R536_PREPARED)return CP_WCP_DENIED;
 return r533_owner_join_tick(&s->join,&s->remote,&s->worker,&s->bridge,
  ro,&s->bt,&s->cloud,co,now);
}
#endif
