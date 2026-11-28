/* SPDX-License-Identifier: GPL-3.0-only */
#include "publish.h"
int mu_si_notice_bind(const MuSiStockProof*p,MuSiNoticeFn*out){
 if(!out)return -1;
 *out=0;
 if(mu_si_stock_check(p)||p->exec_verified(p->ctx,MU_SI_DISCOVERY_NOTICE_VA)!=1||
    p->image_verified(p->ctx,MU_SI_IMAGE_SHA)!=1)return -1;
#if defined(__arm__) && defined(__QNXNTO__) && UINTPTR_MAX == UINT32_MAX
 *out=(MuSiNoticeFn)(uintptr_t)MU_SI_DISCOVERY_NOTICE_VA;return 0;
#else
 return -1;
#endif
}
static int current(MuSiNotice*s,uint32_t id){
 return s->admit(s->ctx,s->controller,s->epoch,s->session,id)==1;
}
static int record(MuSiNotice*s,uint32_t id,struct mu_si_record_ref*r){
 return mu_si_find_record(&s->reader,s->controller+MU_SI_DP_OFF,id,r)==MU_SI_OK&&
 r->address<=UINT32_MAX-MU_RECORD_ALLOCATION&&current(s,id);
}
static int stable(MuSiNotice*s,uint32_t id,uint32_t addr,uint32_t publisher){
 struct mu_si_record_ref r;uint32_t p=0;
 return record(s,id,&r)&&r.address==addr&&s->publisher(s->ctx,&p)==1&&p==publisher&&current(s,id);
}
int mu_si_notice_record(MuSiNotice*s,uint32_t id){
 struct mu_si_record_ref r;uint32_t p=0;
 if(!s||s->uncertain||!id||!s->controller||s->controller>UINT32_MAX-MU_SI_DP_OFF||
    !s->epoch||!s->session||!s->admit||!s->reader.read||!s->publisher||
    !s->notice_needed||!s->notice_observed||!s->notify||!current(s,id)||
    !record(s,id,&r)||s->publisher(s->ctx,&p)!=1||p<0x10000u||(p&3u))return SI_DENIED;
 if(s->attempted_id){
  if(s->attempted_id!=id)return SI_BUSY;
  return s->notice_observed(s->ctx,id)==1&&stable(s,id,r.address,p)?SI_OK:SI_UNAVAILABLE;
 }
 /* Original discovery caller only invokes this notification when its
  * native metadata condition holds. Do not treat every record as eligible. */
 if(s->notice_needed(s->ctx,id,r.address+8u)!=1||!stable(s,id,r.address,p))return SI_DENIED;
 s->attempted_id=id;
 s->notify((void*)(uintptr_t)p,id,(const void*)(uintptr_t)(r.address+8u));
 if(!stable(s,id,r.address,p)){s->uncertain=1;return SI_UNAVAILABLE;}
 if(s->notice_observed(s->ctx,id)!=1||!stable(s,id,r.address,p))return SI_UNAVAILABLE;
 return SI_OK;
}
