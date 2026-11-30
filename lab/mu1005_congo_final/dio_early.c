#include "dio_early.h"
int mu_dio_early_prepare(MuDioEarly*e,struct cp_cloud_pipeline*p){
 if(!e||!e->dio||!e->original_early_admit||!p||!p->started||p->stopped||
    !p->epoch||!p->bootstrap||p->remote_phase||p->airplay||p->native_dio||p->rx_service)
  return CP_CLOUD_ORDER;
 MuSiDioCloud*d=e->dio;
 if(!d->original.admit||!d->original.cleanup||!d->env||!d->library||!d->endpoint_owned)
  return CP_CLOUD_BAD;
 if(e->epoch&&(e->epoch!=p->epoch||e->band!=p->band))return CP_CLOUD_STALE;
 if(p->handoff.phase!=CP_HO_BOOTSTRAP_AUTH||p->radio.phase!=CP_RADIO_CONNECTING)
  return CP_CLOUD_RETRY;
 if(p->radio.epoch!=p->epoch||p->radio.selected!=p->band||
    (p->band!=CP_RADIO_24&&p->band!=CP_RADIO_5)||p->radio_failure_pending||
    !p->handoff.first_iap_authenticated||!cp_s4_authenticated(p->bootstrap)||
    !p->owner.wired_idle||p->owner.wired_idle(p->owner.ctx)!=1||
    !p->owner.bt_alive||p->owner.bt_alive(p->owner.ctx,p->epoch,p->bt_generation)!=1||
    !p->owner.ap_hotspot_verified||p->owner.ap_hotspot_verified(p->owner.ctx,p->epoch,p->band)!=1||
    !p->owner.si_single_owner||p->owner.si_single_owner(p->owner.ctx,p->epoch)!=1)
  return CP_CLOUD_PROOF;
 /* Actual original supervisor must explicitly approve pre-association
  * preparation. This is not derived from donor behavior or hotspot alone. */
 if(e->original_early_admit(e->ctx,p->epoch,p->band)!=1)return CP_CLOUD_PROOF;
 if(d->child.launch.attempted){
  if(e->epoch!=p->epoch||!d->launched||d->child.launch.epoch!=p->epoch||
     d->child.launch.pid<=0)return CP_CLOUD_PROOF;
  return mu_dio_launch_reap(&d->child.launch)==1?CP_CLOUD_RETRY:CP_CLOUD_PROOF;
 }
 if(mu_si_dio_begin(&d->child,&d->original,p->epoch,NULL,d->env,d->library)!=0)
  return CP_CLOUD_PROOF;
 e->epoch=p->epoch;e->band=p->band;d->launched=1;
 /* Later association and endpoint ownership still go through R303.
  * Caller must retire this exact child before a new band or epoch. */
 return CP_CLOUD_RETRY;
}
