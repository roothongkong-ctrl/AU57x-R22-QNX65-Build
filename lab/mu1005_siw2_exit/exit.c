/* SPDX-License-Identifier: GPL-3.0-only */
#include "exit.h"
int mu_si_exit_bind(const MuSiStockProof*p,MuSiGetState*out){
 if(!out)return -1;
 *out=0;
 if(mu_si_stock_check(p)||p->exec_verified(p->ctx,MU_SI_STATE_GETTER_VA)!=1||
    p->image_verified(p->ctx,MU_SI_IMAGE_SHA)!=1)return -1;
#if defined(__arm__) && defined(__QNXNTO__) && UINTPTR_MAX == UINT32_MAX
 *out=(MuSiGetState)(uintptr_t)MU_SI_STATE_GETTER_VA;return 0;
#else
 return -1;
#endif
}
int mu_si_exit_native_invoke(void*v,uint32_t state,uint32_t fn,uint32_t id){
 (void)v;
#if defined(__arm__) && defined(__QNXNTO__) && UINTPTR_MAX == UINT32_MAX
 ((MuSiDisconnect)(uintptr_t)fn)((void*)(uintptr_t)state,id,1);return 1;
#else
 (void)state;(void)fn;(void)id;return 0;
#endif
}
static int current(MuSiExit*s){return s&&s->admit&&s->key.epoch&&s->key.session&&s->key.id&&s->admit(s->ctx,&s->key)==1;}
static int read32(MuSiExit*s,uint32_t a,uint32_t*out){
 unsigned char b[4];if(a<0x10000u||a>UINT32_MAX-3u||(a&3u)||!s->reader.read||
 s->reader.read(s->reader.context,a,b,4)!=1)return 0;
 *out=(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);return 1;
}
static int snapshot(MuSiExit*s,struct mu_native_snapshot*n){
 if(!current(s)||mu_si_snapshot(&s->reader,s->key.controller,n)!=MU_SI_OK||!current(s))return MU_SNAPSHOT_CONFLICT;
 return mu_si_classify(n,s->key.id);
}
static int state(MuSiExit*s,uint32_t*st,uint32_t*vt,uint32_t*fn){
 uintptr_t a=(uintptr_t)s->getter((void*)(uintptr_t)s->key.controller);
 if(a>UINT32_MAX||!read32(s,(uint32_t)a,vt)||*vt>UINT32_MAX-MU_SI_DISCONNECT_SLOT||
 !read32(s,*vt+MU_SI_DISCONNECT_SLOT,fn)||*fn<0x10000u||(*fn&3u)||
 !s->state_verified||s->state_verified(s->ctx,&s->key,(uint32_t)a,*vt,*fn)!=1||!current(s))return 0;
 *st=(uint32_t)a;return 1;
}
int mu_si_exit_observe(MuSiExit*s){
 struct mu_native_snapshot n;
 if(!s||!s->retired)return -1;
 int c=snapshot(s,&n);
 if(c==MU_SNAPSHOT_IDLE&&s->retired(s->ctx,&s->key)==1&&snapshot(s,&n)==MU_SNAPSHOT_IDLE)return 1;
 if(c==MU_SNAPSHOT_CONFLICT)return -1;
 return 0;
}
int mu_si_exit_request(MuSiExit*s){
 struct mu_native_snapshot n;uint32_t st=0,vt=0,fn=0,st2=0,vt2=0,fn2=0;
 if(!current(s)||!s->getter||!s->invoke||!s->state_verified||!s->retired)return SI_DENIED;
 if(s->attempted)return mu_si_exit_observe(s)==1?SI_OK:SI_PENDING;
 int c=snapshot(s,&n);
 if(c==MU_SNAPSHOT_IDLE)return mu_si_exit_observe(s)==1?SI_OK:SI_PENDING;
 /* Never call an active-context disconnect while only deferred or wired.
  * The native deferred cancellation entry is a separate unresolved path. */
 if(c!=MU_SNAPSHOT_OWN_CONTEXT||!state(s,&st,&vt,&fn)||
 snapshot(s,&n)!=MU_SNAPSHOT_OWN_CONTEXT||!state(s,&st2,&vt2,&fn2)||
 st!=st2||vt!=vt2||fn!=fn2||snapshot(s,&n)!=MU_SNAPSHOT_OWN_CONTEXT)return SI_DENIED;
 s->attempted=1;
 if(s->invoke(s->ctx,st,fn,s->key.id)!=1||!current(s)){s->uncertain=1;return SI_UNAVAILABLE;}
 return SI_OK; /* accepted, NOT restoration complete */
}
