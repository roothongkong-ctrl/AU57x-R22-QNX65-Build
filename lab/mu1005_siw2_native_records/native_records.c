/* SPDX-License-Identifier: GPL-3.0-only */
#include "native_records.h"
#include <string.h>
static int current(MuSiw2NativeRecords*n){
 return n&&!n->uncertain&&n->epoch&&n->session&&n->controller&&
 n->controller<=UINT32_MAX-MU_SI_DP_OFF&&n->reg.owner_session_current&&
 n->reg.owner_session_current(n->reg.context,n->controller+MU_SI_DP_OFF,n->epoch,n->session)==1;
}
static int record(MuSiw2NativeRecords*n,uint32_t id,const char*key){
 struct mu_si_record_ref r;
 return current(n)&&mu_si_find_record(&n->reg.reader,n->controller+MU_SI_DP_OFF,id,&r)==MU_SI_OK&&
 n->owns(n->ctx,id,key)==1&&current(n);
}
static int uncertain(MuSiw2NativeRecords*n){n->uncertain=1;return SI_UNAVAILABLE;}
int mu_siw2_native_snapshot(void*v,struct si_native_status*out){
 MuSiw2NativeRecords*n=v;struct mu_native_snapshot s;
 if(!out||!current(n)||mu_si_snapshot(&n->reg.reader,n->controller,&s)!=MU_SI_OK||!current(n))return 0;
 out->app=s.app==UINT32_MAX?-1:(int32_t)s.app;
 out->state=(int32_t)s.state;out->device=s.id;return 1;
}
int mu_siw2_native_upsert(void*v,uint32_t*id,const char*key,const char*name){
 MuSiw2NativeRecords*n=v;MuSiw2Prepared p={0};uint32_t new_id=0;int rc;
 if(!id||!key||!name||!key[0]||!name[0]||
    !memchr(key,0,SI_PHONE_KEY_SIZE)||!memchr(name,0,SI_PHONE_NAME_SIZE)||
    !current(n)||!n->owns||!n->publish||!n->prepare||!n->release||!n->rename)return SI_DENIED;
 if(*id){
  if(!record(n,*id,key))return SI_DENIED;
  if(n->rename(n->ctx,*id,key,name)!=1||!record(n,*id,key)||
     n->publish(n->ctx)!=1||!record(n,*id,key))return uncertain(n);
  return SI_OK;
 }
 if(n->prepare(n->ctx,key,name,&p)!=1)return SI_UNAVAILABLE;
 if(!current(n)){n->release(n->ctx,&p);return uncertain(n);}
 /* Reuse MU1005's existing three-argument addUniqueID implementation. */
 rc=mu_si_register_prepared(&n->reg,n->controller+MU_SI_DP_OFF,n->epoch,n->session,
                            p.key,p.info,p.size,&new_id);
 n->release(n->ctx,&p);
 if(rc==MU_REG_DENIED)return current(n)?SI_DENIED:uncertain(n);
 if(rc!=MU_SI_OK||!record(n,new_id,key)||n->publish(n->ctx)!=1||
    !record(n,new_id,key))return uncertain(n);
 *id=new_id;return SI_OK;
}
