/* SPDX-License-Identifier: GPL-3.0-only */
#include "si_mu1005_listener.h"
static int read_pointer(const struct mu_si_reader*r,uint32_t address,uint32_t*out){
 unsigned char b[4];
 if(r->read(r->context,address,b,sizeof b)!=1)return 0;
 *out=(uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;
 return 1;
}
int mu_si_listener_snapshot(const struct mu_si_reader*r,uint32_t ao,uint32_t*out){
 uint32_t a,b,slot;
 if(!out)return MU_SI_INVALID;
 *out=0;
 if(!r||!r->read||ao<1u||ao>5u)return MU_SI_INVALID;
 slot=MU_SI_LISTENER_ARRAY+4u*ao;
 if(!read_pointer(r,slot,&a)||!read_pointer(r,slot,&b)||a!=b)return MU_SI_CHANGED;
 if(!a)return MU_SI_NOT_FOUND;
 if(a<0x10000u||a>0xffffe000u||(a&3u))return MU_SI_INVALID;
 *out=a;
 return MU_SI_OK;
}

int mu_si_controller_snapshot(const struct mu_si_reader*r,uint32_t*out){
 uint32_t c,again,l1,l2;
 int rc;
 if(!out)return MU_SI_INVALID;
 *out=0;
 if(!r||!r->read)return MU_SI_INVALID;
 if(!read_pointer(r,MU_SI_CONTROLLER_PTR,&c))return MU_SI_CHANGED;
 if(!c)return MU_SI_NOT_FOUND;
 if(c<0x10000u||c>0xffffe000u||(c&3u))return MU_SI_INVALID;
 /* The upstream controller uses AO 1. Require the actual target listener
  * to equal the constructor-proven subobject; never fabricate registration. */
 rc=mu_si_listener_snapshot(r,1u,&l1);
 if(rc!=MU_SI_OK)return rc;
 if(l1!=c+MU_SI_CONTROLLER_LISTENER_OFF)return MU_SI_CHANGED;
 if(!read_pointer(r,MU_SI_CONTROLLER_PTR,&again)||again!=c)return MU_SI_CHANGED;
 rc=mu_si_listener_snapshot(r,1u,&l2);
 if(rc!=MU_SI_OK||l2!=l1)return MU_SI_CHANGED;
 *out=c;
 return MU_SI_OK;
}
