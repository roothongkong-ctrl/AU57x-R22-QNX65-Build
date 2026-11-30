#include "cp_oem_boundary.h"
int cp_oem_dispatch(struct cp_wireless *w, const struct cp_oem_assertions *p,
                    const uint8_t *csm,size_t n) {
    if(!w || !p || !csm || !n) return CP_WL_BAD_FRAME;
    /* USB always has priority; prevent any second DIO owner. */
    if(p->wired_active!=0 || p->sole_dio_owner!=1 || p->verified_mfi!=1 ||
       p->verified_control_session!=1 || p->live_hotspot!=1) {
        w->authenticated=0;
        w->hotspot_ready=0;
        w->airplay_ready=0;
        return CP_WL_NOT_READY;
    }
    w->authenticated=1;
    w->hotspot_ready=1;
    w->airplay_ready=(p->network_airplay_ready==1);
    return cp_wireless_receive(w,csm,n);
}
