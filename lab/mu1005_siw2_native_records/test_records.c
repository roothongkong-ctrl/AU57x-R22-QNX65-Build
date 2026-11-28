/* Integration fixture, not OEM runtime proof. */
#include "native_records.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define C 0x10000u
#define DP (C+MU_SI_DP_OFF)
#define ARRAY 0x12000u
#define REC 0x12100u
typedef struct {unsigned char mem[0x3000];int owner,adds,updates,renames,pubs,releases,failpub;
 char key[SI_PHONE_KEY_SIZE];union{uint64_t align;unsigned char bytes[MU_INFO_SIZE];} info;
 union{uint64_t align;unsigned char bytes[40];} native_key;} F;
static F *f;
static void put(uint32_t a,uint32_t v){assert(a>=C&&a-C+4<=sizeof f->mem);for(unsigned i=0;i<4;i++)f->mem[a-C+i]=(unsigned char)(v>>(i*8));}
static int rd(void*v,uint32_t a,void*out,size_t len){F*x=v;if(a<C||a-C>sizeof x->mem||len>sizeof x->mem-(a-C))return 0;memcpy(out,x->mem+a-C,len);return 1;}
static int owner(void*v,uint32_t p,uint64_t e,uint32_t s){return ((F*)v)->owner&&p==DP&&e==5&&s==7;}
static int32_t add(void*p,void*k,void*sec){assert((uintptr_t)p==DP&&k==f->native_key.bytes&&sec==f->info.bytes+MU_INFO_STRING0);f->adds++;put(DP+MU_RECORD_ARRAY_COUNT_OFF,1);put(DP+MU_RECORD_ARRAY_PTR_OFF,ARRAY);put(ARRAY,REC);put(REC,100);return 100;}
static void update(void*p,uint32_t id,void*info){assert((uintptr_t)p==DP&&id==100&&info==f->info.bytes);f->updates++;}
static int prepare(void*v,const char*k,const char*n,MuSiw2Prepared*p){F*x=v;assert(n[0]);strcpy(x->key,k);*p=(MuSiw2Prepared){x->native_key.bytes,x->info.bytes,MU_INFO_SIZE};return 1;}
static void release(void*v,MuSiw2Prepared*p){((F*)v)->releases++;memset(p,0,sizeof *p);}
static int owns(void*v,uint32_t id,const char*k){return id==100&&!strcmp(((F*)v)->key,k);}
static int rename_phone(void*v,uint32_t id,const char*k,const char*n){F*x=v;assert(owns(v,id,k)&&n[0]);x->renames++;return 1;}
static int pub(void*v){F*x=v;x->pubs++;return !x->failpub;}
int main(void){
 F a={.owner=1};f=&a;
 put(DP+MU_NATIVE_APP_OFF,UINT32_MAX);put(C+MU_SI_DEFERRED_APP_OFF,UINT32_MAX);put(C+MU_SI_DEFERRED_ID_OFF,UINT32_MAX);
 MuSiw2NativeRecords n={.ctx=&a,.controller=C,.session=7,.epoch=5,
 .reg={&a,owner,add,update,{&a,rd}},.prepare=prepare,.release=release,.owns=owns,.rename=rename_phone,.publish=pub};
 struct si_native_status s;
 char key[SI_PHONE_KEY_SIZE]="bt:01:02:03:04:05:06",name[SI_PHONE_NAME_SIZE]="iPhone",wrong[SI_PHONE_KEY_SIZE]="bt:01:02:03:04:05:07";uint32_t id=0;
 assert(mu_siw2_native_snapshot(&n,&s)==1&&s.app==-1);
 assert(mu_siw2_native_upsert(&n,&id,key,name)==SI_OK&&id==100&&a.adds==1&&a.updates==1&&a.releases==1&&a.pubs==1);
 assert(mu_siw2_native_upsert(&n,&id,key,name)==SI_OK&&a.adds==1&&a.renames==1);
 assert(mu_siw2_native_upsert(&n,&id,wrong,name)==SI_DENIED&&a.renames==1);
 a.owner=0;assert(!mu_siw2_native_snapshot(&n,&s)&&mu_siw2_native_upsert(&n,&id,key,name)==SI_DENIED);
 a.owner=1;a.failpub=1;assert(mu_siw2_native_upsert(&n,&id,key,name)==SI_UNAVAILABLE&&n.uncertain);
 assert(mu_siw2_native_upsert(&n,&id,key,name)==SI_DENIED&&a.adds==1&&a.renames==2);
 puts("R105330_MU1005_NATIVE_RECORD_ABI_REUSED_FIXTURE_ONLY");
}
