/* SPDX-License-Identifier: GPL-3.0-only */
#include "activation.h"
#include "si_mu1005_snapshot.h"
#include <string.h>
/* R105.334 actual original deferred retry loads r1=ID and r2=app
 * and branches directly to 0x166a70, with r0 unchanged. */
int mu_siw2_stock_activation(const MuSiStockProof*p,void (**out)(void*,uint32_t,uint32_t)){
 if(!out)return -1;
 *out=0;
 if(mu_si_stock_check(p)||p->exec_verified(p->ctx,MU_SI_ACTIVATE_VA)!=1||
    p->image_verified(p->ctx,MU_SI_IMAGE_SHA)!=1)return -1;
#if defined(__arm__) && defined(__QNXNTO__) && UINTPTR_MAX == UINT32_MAX
 *out=(void(*)(void*,uint32_t,uint32_t))(uintptr_t)MU_SI_ACTIVATE_VA;return 0;
#else
 return -1;
#endif
}
static int admit(void*v,const struct mu_act_key*k){
 MuSiw2Activation*a=v;
 return a->admit(a->ctx,k);
}
static int observe(void*v,const struct mu_act_key*k){
 MuSiw2Activation*a=v;
 return mu_si_activation_observe(&a->reader,k,a->receiver,a->ctx);
}
int mu_siw2_activation_begin(MuSiw2Activation*a,uint32_t id,uint32_t session){
 if(!a||!a->admit||!a->activate||!a->receiver||!a->reader.read)return SI_DENIED;
 struct mu_act_key k={a->controller,id,session,a->epoch};
 struct mu_act_ops o={a,a->reader,admit,observe,a->activate};
 int rc=mu_si_activate_once(&a->state,&o,&k);
 /* SI_OK means the native request was accepted, NEVER proof of connected.
  * The original state and independent receiver observation remain separate. */
 return rc==MU_ACT_PENDING||rc==MU_ACT_CONNECTED?SI_OK:
        rc==MU_ACT_DENIED?SI_DENIED:SI_UNAVAILABLE;
}
int mu_siw2_activation_pending(MuSiw2Activation*a,uint32_t id){
 if(!a||!a->admit||!a->reader.read||!id)return -1;
 if(!a->state.phase)return 0;
 const struct mu_act_key*k=&a->state.key;
 if(k->id!=id||a->admit(a->ctx,k)!=1||a->state.phase==MU_ACT_UNCERTAIN)return -1;
 /* Even native idle can be asynchronous launch latency; keep the session
  * until explicit retire evidence, not a second ACTIVATE or fake app state. */
 return 1;
}
int mu_siw2_activation_retired(MuSiw2Activation*a,uint32_t id,uint32_t session,
 int(*confirmed)(void*,const struct mu_act_key*)){
 if(!a||!a->admit||!confirmed||!a->state.phase)return -1;
 struct mu_act_key*k=&a->state.key;
 if(k->id!=id||k->session!=session||a->admit(a->ctx,k)!=1||
    observe(a,k)!=0||confirmed(a->ctx,k)!=1||observe(a,k)!=0||
    a->admit(a->ctx,k)!=1)return -1;
 memset(&a->state,0,sizeof a->state);return 0;
}
