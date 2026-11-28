/* SPDX-License-Identifier: GPL-3.0-only */
#include "stock_route.h"
#include <string.h>
enum {REGISTER=1,NOTICE=2,ACTIVATE=3,OBSERVE=4,FAILED=5};
static int probe(void*v){MuStockRoute*s=v;return s&&!s->started?s->ops.probe(s->ops.ctx):0;}
static int start(void*v,uint64_t e){
 MuStockRoute*s=v;
 if(!s||s->started||!e||e<=s->last_epoch)return -1;
 s->epoch=s->last_epoch=e;s->started=1;s->phase=FAILED;s->id=0;
 memset(&s->records,0,sizeof s->records);memset(&s->notice,0,sizeof s->notice);
 memset(&s->activation,0,sizeof s->activation);memset(&s->cancel,0,sizeof s->cancel);
 if(s->ops.configure(s->ops.ctx,e,&s->records,&s->notice,&s->activation,&s->cancel)!=1||
 s->records.epoch!=e||s->notice.epoch!=e||s->activation.epoch!=e||
 s->cancel.key.epoch!=e||!s->records.controller||!s->records.session||
 s->notice.controller!=s->records.controller||s->activation.controller!=s->records.controller||
 s->cancel.key.controller!=s->records.controller||s->notice.session!=s->records.session||
 s->cancel.key.session!=s->records.session||s->cancel.key.id)return -1;
 s->phase=REGISTER;return 0;
}
static int tick(void*v,uint64_t e){
 MuStockRoute*s=v;int rc;
 if(!s||!s->started||s->epoch!=e||s->phase==FAILED)return -1;
 switch(s->phase){
 case REGISTER: {
  /* Use existing native upsert for real native object registration. Its
   * publish callback must handle registration-list update; discovery
   * notification below is a distinct operation. Do not repeat on error. */
  rc=mu_siw2_native_upsert(&s->records,&s->id,s->key,s->name);
  if(rc!=SI_OK||!s->id)break;
  s->cancel.key.id=s->id;s->phase=NOTICE;return 0;
 }
 case NOTICE:
  rc=mu_si_notice_record(&s->notice,s->id);
  if(rc==SI_OK){s->phase=ACTIVATE;return 0;}
  if(rc==SI_UNAVAILABLE&&s->notice.attempted_id==s->id&&!s->notice.uncertain)return 0;
  break;
 case ACTIVATE:
  rc=mu_siw2_activation_begin(&s->activation,s->id,s->records.session);
  if(rc==SI_OK){s->phase=OBSERVE;return 0;}
  break;
 case OBSERVE: {
  struct mu_act_key k={s->records.controller,s->id,s->records.session,e};
  if(!s->activation.admit||s->activation.admit(s->activation.ctx,&k)!=1)break;
  rc=mu_si_activation_observe(&s->activation.reader,&k,s->activation.receiver,s->activation.ctx);
  if(s->activation.admit(s->activation.ctx,&k)!=1||rc<0)break;
  return rc==2?1:0;
 }
 default: break;
 }
 s->phase=FAILED;return -1;
}
static int stop(void*v,uint64_t e){
 MuStockRoute*s=v;
 if(!s||!s->started||s->epoch!=e)return -1;
 if(s->id){
  int c=mu_si_cancel_route_stop(&s->cancel,e);
  if(c!=1)return c;
 }
 /* A failed upsert can have changed the original record array even when
  * no ID was returned. The independent cleanup must cover that case. */
 if(s->ops.cleanup(s->ops.ctx,e,s->id)!=1)return 0;
 s->started=0;s->phase=0;s->epoch=0;s->id=0;return 1;
}
int mu_stock_route_init(MuStockRoute*s,const MuStockRouteOps*o,const char*k,const char*n){
 if(!s||!o||!o->probe||!o->configure||!o->cleanup||!k||!n||
 !*k||!*n||strlen(k)>=SI_PHONE_KEY_SIZE||strlen(n)>=SI_PHONE_NAME_SIZE)return -1;
 memset(s,0,sizeof *s);s->ops=*o;strcpy(s->key,k);strcpy(s->name,n);return 0;
}
MuAutoProvider mu_stock_route_provider(MuStockRoute*s){
 return (MuAutoProvider){s,probe,start,tick,stop};
}
