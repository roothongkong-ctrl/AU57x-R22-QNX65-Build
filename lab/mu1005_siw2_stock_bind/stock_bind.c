/* SPDX-License-Identifier: GPL-3.0-only */
#include "stock_bind.h"
#include <string.h>
static const uint32_t entries[]={MU_SI_CTOR_VA,MU_SI_DTOR_VA,MU_SI_ASSIGN_VA,
 MU_SI_SETSTRING_VA,MU_SI_ADD_VA,MU_SI_UPDATE_VA};
int mu_si_stock_check(const MuSiStockProof*p){
 if(!p||!p->image_verified||!p->exec_verified||p->image_verified(p->ctx,MU_SI_IMAGE_SHA)!=1)return -1;
 for(unsigned i=0;i<sizeof entries/sizeof entries[0];i++)
  if(p->exec_verified(p->ctx,entries[i])!=1)return -1;
 return p->image_verified(p->ctx,MU_SI_IMAGE_SHA)==1?0:-1;
}
int mu_si_stock_bind(const MuSiStockProof*p,MuSiStockFns*out){
 if(!out)return -1;
 memset(out,0,sizeof *out);
 if(mu_si_stock_check(p))return -1;
#if defined(__arm__) && defined(__QNXNTO__) && UINTPTR_MAX == UINT32_MAX
 out->construct=(void(*)(void*))(uintptr_t)MU_SI_CTOR_VA;
 out->destroy=(void(*)(void*))(uintptr_t)MU_SI_DTOR_VA;
 out->assign=(void(*)(void*,const void*))(uintptr_t)MU_SI_ASSIGN_VA;
 out->set_string=(void(*)(void*,const char*,int,unsigned,int))(uintptr_t)MU_SI_SETSTRING_VA;
 out->add=(int32_t(*)(void*,void*,void*))(uintptr_t)MU_SI_ADD_VA;
 out->update=(void(*)(void*,uint32_t,void*))(uintptr_t)MU_SI_UPDATE_VA;
 return 0;
#else
 return -1;
#endif
}
static int distinct(const void*a,size_t na,const void*b,size_t nb){
 uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
 return a&&b&&x<=UINTPTR_MAX-na&&y<=UINTPTR_MAX-nb&&(x+na<=y||y+nb<=x);
}
int mu_si_stock_copy_prepared(const MuSiStockFns*f,void*key,void*info,size_t n,
 const void*source_key,const void*source_info,size_t sn){
 unsigned char*d=info;const unsigned char*s=source_info;
 if(!f||!f->assign||n!=MU_INFO_SIZE||sn!=MU_INFO_SIZE||
    !distinct(key,MU_STRING_SIZE,info,n)||!distinct(key,MU_STRING_SIZE,source_key,MU_STRING_SIZE)||
    !distinct(key,MU_STRING_SIZE,source_info,sn)||!distinct(info,n,source_key,MU_STRING_SIZE)||
    !distinct(info,n,source_info,sn)||!distinct(source_key,MU_STRING_SIZE,source_info,sn)||
    (((uintptr_t)key|(uintptr_t)info|(uintptr_t)source_key|(uintptr_t)source_info)&3u))return -1;
 /* Never shallow copy the three native strings. The stock provider must
  * certify scalar metadata and source lifetime before calling this helper. */
 memcpy(d,s,MU_INFO_STRING0);
 memcpy(d+MU_INFO_STRING2+MU_STRING_SIZE,s+MU_INFO_STRING2+MU_STRING_SIZE,
        MU_INFO_SIZE-MU_INFO_STRING2-MU_STRING_SIZE);
 f->assign(key,source_key);
 f->assign(d+MU_INFO_STRING0,s+MU_INFO_STRING0);
 f->assign(d+MU_INFO_STRING1,s+MU_INFO_STRING1);
 f->assign(d+MU_INFO_STRING2,s+MU_INFO_STRING2);
 return 0;
}
