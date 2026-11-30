/* SPDX-License-Identifier: GPL-3.0-only
 * R533: one serialized OEM-authorized bootstrap -> original cloud handoff.
 * Review only. Does not install hooks, create a receiver, supply proof,
 * alter application authorization or start another socket reader.
 */
#ifndef R533_OWNER_JOIN_H
#define R533_OWNER_JOIN_H
#include "cp_wcp_r45_remote.h"
#include "cp_wcp_handoff.h"

enum r533_join_phase { R533_JOIN_IDLE=0, R533_JOIN_HANDED_OFF, R533_JOIN_STOPPED };
struct r533_owner_join {
    enum r533_join_phase phase;
    struct cp_wcp_r45_remote *remote;
    struct cp_s4_socket_io *worker;
    struct cp_s4_tcp_bridge *bridge;
    struct cp_wcp_autoconnect *bt;
    struct cp_cloud_pipeline *cloud;
};
/* Caller provides the real serialized SI owner, verified socket and original
 * authentication callbacks. Zero-init once. After successful handoff the
 * existing cloud owner takes over the SAME socket; this function never polls
 * it again. On error the original owner must execute its existing teardown
 * and construct a fresh join only after release. */
static inline int r533_owner_join_tick(
    struct r533_owner_join *j, struct cp_wcp_r45_remote *r,
    struct cp_s4_socket_io *w, struct cp_s4_tcp_bridge *b,
    const struct cp_wcp_r45_remote_owner *ro,
    struct cp_wcp_autoconnect *bt, struct cp_cloud_pipeline *cloud,
    const struct cp_cloud_owner *co, uint64_t now) {
    int rc;
    if (!j || !r || !w || !b || !ro || !bt || !cloud || !co || !b->session)
        return CP_WCP_INVALID;
    if (j->phase != R533_JOIN_IDLE) return CP_WCP_DENIED;
    if (j->remote && (j->remote != r || j->worker != w || j->bridge != b ||
                      j->bt != bt || j->cloud != cloud)) {
        j->phase=R533_JOIN_STOPPED;
        return CP_WCP_DENIED;
    }
    j->remote=r; j->worker=w; j->bridge=b; j->bt=bt; j->cloud=cloud;
    if (cloud->started || cloud->stopped) {
        j->phase=R533_JOIN_STOPPED;
        return CP_WCP_DENIED;
    }
    rc=cp_wcp_r45_bootstrap_tick(r,w,b,ro,bt,now);
    if (rc==CP_WCP_WAIT) return rc;
    if (rc!=CP_WCP_OK) {
        j->phase=R533_JOIN_STOPPED;
        return rc;
    }
    rc=cp_wcp_begin_cloud(bt,b->session,cloud,co);
    if (rc==CP_WCP_OK) j->phase=R533_JOIN_HANDED_OFF;
    else j->phase=R533_JOIN_STOPPED;
    return rc==CP_WCP_WAIT?CP_WCP_DENIED:rc;
}
#endif
