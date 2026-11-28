/* SPDX-License-Identifier: GPL-3.0-only */
#include "objects.h"
#include <string.h>
static void *slot(MuSiw2Objects*s,unsigned i){
 static const unsigned off[]={MU_INFO_STRING0,MU_INFO_STRING1,MU_INFO_STRING2};
 return i? (void*)(s->info.bytes+off[i-1]):(void*)s->key.bytes;
}
static void cleanup(MuSiw2Objects*s){
 /* The owner must retain the native image/lease until this destructor
  * sequence completes, including admission failure during fill. */
 while(s->live)s->ops.destroy(slot(s,--s->live));
 memset(s->key.bytes,0,sizeof s->key.bytes);
 memset(s->info.bytes,0,sizeof s->info.bytes);
 s->busy=0;
}
int mu_siw2_objects_init(MuSiw2Objects*s,const MuSiw2ObjectOps*o){
 if(!s||!o||!o->admitted||!o->image_current||!o->construct||!o->destroy||!o->fill||
    o->image_current(o->ctx)!=1)return -1;
 /* Call exactly once on zero-initialized owner storage, before use. */
 if(s->busy||s->live||s->ops.construct)return -1;
 s->ops=*o;return 0;
}
int mu_siw2_objects_prepare(void*v,const char*k,const char*n,MuSiw2Prepared*out){
 MuSiw2Objects*s=v;
 if(!out)return 0;
 memset(out,0,sizeof *out);
 if(!s||s->busy||!s->ops.construct||!k||!n||!*k||!*n||
    s->ops.image_current(s->ops.ctx)!=1||s->ops.admitted(s->ops.ctx,k,n)!=1)return 0;
 s->busy=1;
 memset(s->key.bytes,0,sizeof s->key.bytes);
 memset(s->info.bytes,0,sizeof s->info.bytes);
 for(unsigned i=0;i<4;i++){
  if(s->ops.image_current(s->ops.ctx)!=1||s->ops.admitted(s->ops.ctx,k,n)!=1)goto failed;
  s->ops.construct(slot(s,i));s->live++;
 }
 if(s->ops.admitted(s->ops.ctx,k,n)!=1||
    s->ops.fill(s->ops.ctx,s->key.bytes,s->info.bytes,sizeof s->info.bytes,k,n)!=1||
    s->ops.image_current(s->ops.ctx)!=1||s->ops.admitted(s->ops.ctx,k,n)!=1)goto failed;
 *out=(MuSiw2Prepared){s->key.bytes,s->info.bytes,sizeof s->info.bytes};
 return 1;
failed:
 cleanup(s);return 0;
}
void mu_siw2_objects_release(void*v,MuSiw2Prepared*p){
 MuSiw2Objects*s=v;
 if(!s||!p||!s->busy||s->live!=4||p->key!=s->key.bytes||
    p->info!=s->info.bytes||p->size!=sizeof s->info.bytes)return;
 cleanup(s);memset(p,0,sizeof *p);
}
