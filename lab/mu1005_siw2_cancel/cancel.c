/* SPDX-License-Identifier: GPL-3.0-only */
#include "cancel.h"
int mu_si_cancel_bind(const MuSiStockProof*p,MuSiDisconnectWrapper*out){
 if(!out)return -1;
 *out=0;
 if(mu_si_stock_check(p)||p->exec_verified(p->ctx,MU_SI_DISCONNECT_WRAPPER_VA)!=1||
    p->image_verified(p->ctx,MU_SI_IMAGE_SHA)!=1)return -1;
#if defined(__arm__) && defined(__QNXNTO__) && UINTPTR_MAX == UINT32_MAX
 *out=(MuSiDisconnectWrapper)(uintptr_t)MU_SI_DISCONNECT_WRAPPER_VA;return 0;
#else
 return -1;
#endif
}
static int rd(const struct mu_si_reader*r,uint32_t a,uint32_t*v){
 unsigned char b[4];
 if(!r||!r->read||a<0x10000u||a>UINT32_MAX-3u||(a&3u)||r->read(r->context,a,b,4)!=1)return 0;
 *v=(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);return 1;
}
int mu_si_cancel_state(const struct mu_si_reader*r,uint32_t c,uint32_t*out){
 uint32_t i=0,j=0,p=0,q=0;
 if(!out)return -1;
 *out=0;
 if(c>UINT32_MAX-MU_SI_STATE_TABLE_OFF-35u||
 !rd(r,c+MU_SI_STATE_INDEX_OFF,&i)||i>8||
 !rd(r,c+MU_SI_STATE_TABLE_OFF+4*i,&p)||p<0x10000u||(p&3u)||
 !rd(r,c+MU_SI_STATE_INDEX_OFF,&j)||j!=i||
 !rd(r,c+MU_SI_STATE_TABLE_OFF+4*i,&q)||p!=q)return -1;
 *out=p;return 0;
}
static int current(MuSiCancel*s){
 return s&&s->admit&&s->key.id&&s->key.epoch&&s->key.session&&s->admit(s->ctx,&s->key)==1;
}
static int classify(MuSiCancel*s){
 struct mu_native_snapshot n;
 if(!current(s)||mu_si_snapshot(&s->reader,s->key.controller,&n)!=MU_SI_OK||!current(s))return MU_SNAPSHOT_CONFLICT;
 return mu_si_classify(&n,s->key.id);
}
int mu_si_cancel_request(MuSiCancel*s){
 if(!current(s)||!s->retired||!s->wrapper_ready||!s->disconnect)return SI_DENIED;
 s->requested=1;
 /* Receipt acknowledges cancellation intent, not native termination.
  * Stop dispatch must keep ticking through original deferred activation. */
 return SI_OK;
}
int mu_si_cancel_route_stop(void*v,uint64_t epoch){
 MuSiCancel*s=v;uint32_t st=0,again=0;int c;
 if(!current(s)||epoch!=s->key.epoch||!s->retired||!s->wrapper_ready||!s->disconnect)return -1;
 s->requested=1;c=classify(s);
 if(c==MU_SNAPSHOT_IDLE){
  if(s->retired(s->ctx,&s->key)==1&&classify(s)==MU_SNAPSHOT_IDLE)return 1;
  return 0;
 }
 if(c==MU_SNAPSHOT_CONFLICT)return -1;
 /* Deferred cancellation has no independently established OEM entry.
  * Let the original state machine drain; never clear offsets ourselves.
  * If it becomes active, issue the OEM disconnect on the next owner tick. */
 if(c==MU_SNAPSHOT_OWN_DEFERRED||s->issued)return 0;
 if(s->uncertain||c!=MU_SNAPSHOT_OWN_CONTEXT||
    mu_si_cancel_state(&s->reader,s->key.controller,&st)||
    s->wrapper_ready(s->ctx,&s->key,st)!=1||
    mu_si_cancel_state(&s->reader,s->key.controller,&again)||again!=st||
    classify(s)!=MU_SNAPSHOT_OWN_CONTEXT)return -1;
 s->issued=1;
 s->disconnect((void*)(uintptr_t)s->key.controller,s->key.id);
 if(!current(s)){s->uncertain=1;return -1;}
 return 0;
}
