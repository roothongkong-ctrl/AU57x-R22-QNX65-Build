/* Object lifecycle test with actual MU1005 layout; constructor bodies are fixtures. */
#include "objects.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {MuSiw2Objects*o;unsigned ct,dt,live;int allowed,fail_fill,rev_after;} F;
static F*f;
static void *slot(unsigned i){static const unsigned off[]={24,64,104};return i?(void*)(f->o->info.bytes+off[i-1]):(void*)f->o->key.bytes;}
static int image(void*v){(void)v;return 1;}
static int admit(void*v,const char*k,const char*n){F*x=v;return x->allowed&&*k&&*n;}
static void ctor(void*p){assert(f->live<4&&p==slot(f->live));memset(p,0x5a,40);++f->live;++f->ct;if(f->rev_after&&(int)f->live==f->rev_after)f->allowed=0;}
static void dtor(void*p){assert(f->live&&p==slot(--f->live)&&*(unsigned char*)p==0x5a);++f->dt;}
static int fill(void*v,void*k,void*i,size_t n,const char*key,const char*name){
 F*x=v;assert(k==slot(0)&&i==x->o->info.bytes&&n==160&&x->live==4&&*key&&*name);
 assert(!memcmp((unsigned char*)i+24,(unsigned char*)i+64,40));
 return !x->fail_fill;
}
int main(void){
 MuSiw2Objects o={0};F state={.o=&o,.allowed=1};f=&state;
 MuSiw2ObjectOps ops={&state,admit,image,ctor,dtor,fill};
 MuSiw2Prepared p,q={0};
 assert(!mu_siw2_objects_init(&o,&ops));
 assert(mu_siw2_objects_prepare(&o,"bt:01:02:03:04:05:06","iPhone",&p)==1&&state.ct==4);
 assert(!mu_siw2_objects_prepare(&o,"x","y",&q)&&state.live==4);
 mu_siw2_objects_release(&o,&q);assert(state.live==4);
 mu_siw2_objects_release(&o,&p);assert(!state.live&&state.dt==4&&!p.info&&!o.busy);
 mu_siw2_objects_release(&o,&p);assert(state.dt==4);
 state.fail_fill=1;assert(!mu_siw2_objects_prepare(&o,"x","y",&p)&&state.ct==8&&state.dt==8);
 state.fail_fill=0;state.rev_after=2;assert(!mu_siw2_objects_prepare(&o,"x","y",&p)&&state.ct==10&&state.dt==10);
 state.allowed=1;state.rev_after=0;assert(mu_siw2_objects_prepare(&o,"x","y",&p));
 mu_siw2_objects_release(&o,&p);assert(state.ct==14&&state.dt==14);
 puts("R105333_MU1005_OBJECT_CONSTRUCT_DESTROY_ORDER_PASS_FIXTURE_ONLY");return 0;
}
