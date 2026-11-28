/* Host fixture, not native OEM evidence. */
#include "siw2_bridge.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {int owner,peer,adds,starts,events,child_ok;struct si_native_status state;} F;
static int own(void*v){return ((F*)v)->owner;}
static int peer(void*v,int fd,const struct si_request*r){
 return ((F*)v)->peer&&fd==9&&!strcmp(r->phone_key,"bt:01:02:03:04:05:06");
}
static int snap(void*v,struct si_native_status*s){*s=((F*)v)->state;return 1;}
static int add(void*v,uint32_t*id,const char*k,const char*n){
 F*f=v;assert(*k&&*n);f->adds++;*id=100;return SI_OK;
}
static int remove_phone(void*v,uint32_t id){(void)v;(void)id;return SI_OK;}
static int activate(void*v,uint32_t id,uint32_t app){
 F*f=v;f->starts++;f->state.app=(int32_t)app;f->state.device=id;f->state.state=16;return SI_OK;
}
static int cancel(void*v,uint32_t id){(void)v;(void)id;return SI_OK;}
static int alive(void*v,uint32_t pid){return ((F*)v)->child_ok&&pid==123;}
static int child(void*v,uint32_t a,uint32_t s,uint32_t c){F*f=v;assert(a==SI_ASI_STATE&&s==2&&!c);f->events++;return SI_OK;}
static int spawnproof(void*v,uint32_t s,uint32_t l,uint32_t p){return ((F*)v)->child_ok&&s==1&&l==3&&p==123;}
static int childproof(void*v,int fd,const struct si_child_state*s){return ((F*)v)->child_ok&&fd==10&&s->child==123&&s->session==1&&s->link==3;}
static void put(unsigned char*p,uint32_t n){for(unsigned i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
static void request(unsigned char*f,unsigned op,unsigned id,unsigned epoch){
 memset(f,0,SI_WIRE_SIZE);memcpy(f,"SIW2",4);f[4]=2;f[5]=(unsigned char)op;
 put(f+8,SI_WIRE_SIZE);put(f+12,id);put(f+16,epoch);put(f+24,7);put(f+28,3);
 strcpy((char*)f+32,"bt:01:02:03:04:05:06");strcpy((char*)f+64,"iPhone");
}
int main(void){
 F f={.owner=1,.peer=1,.state={.app=-1}};
 MuSiw2Binding b={&f,own,peer,{snap,add,remove_phone,activate,cancel,alive,child}};
 unsigned char in[SI_WIRE_SIZE],out[SI_WIRE_SIZE],first[SI_WIRE_SIZE];
 assert(mu_siw2_bind(&b,5)==0);
 request(in,SI_HELLO,1,0);
 assert(mu_siw2_dispatch(9,in,out)==0&&!memcmp(out,"SIR2",4)&&out[32]==SI_OK&&out[16]==5);
 request(in,SI_UPSERT_PHONE,2,5);
 assert(mu_siw2_dispatch(9,in,out)==0&&out[32]==SI_OK&&f.adds==1);
 memcpy(first,out,sizeof first);
 assert(mu_siw2_dispatch(9,in,out)==0&&!memcmp(out,first,sizeof first)&&f.adds==1);
 request(in,SI_ACTIVATE,3,5);
 f.peer=0;assert(mu_siw2_dispatch(9,in,out)==-1&&!f.starts);
 f.peer=1;f.owner=0;assert(mu_siw2_dispatch(9,in,out)==-1&&!f.starts);
 f.owner=1;assert(mu_siw2_dispatch(9,in,out)==0&&out[32]==SI_OK&&f.starts==1);
 assert(mu_siw2_dispatch(9,in,out)==0&&f.starts==1);
 assert(mu_siw2_dispatch(8,in,out)==-1&&f.starts==1);
 assert(mu_siw2_tick()==0);
 MuSiw2ChildBinding cb={spawnproof,childproof};
 assert(mu_siw2_bind_child(&cb)==0);
 assert(mu_siw2_note_child_started(1,3,123)==-1);
 f.child_ok=1;
 assert(mu_siw2_note_child_started(2,3,123)==-1);
 assert(mu_siw2_note_child_started(1,3,123)==0);
 struct si_child_state e={.epoch=5,.child=123,.session=1,.link=3,.sequence=1,.state=2,.kind=SI_ASI_STATE};
 si_child_state_encode(&e,in);
 assert(mu_siw2_child_dispatch(9,in,out)==-1&&!f.events);
 assert(mu_siw2_child_dispatch(10,in,out)==0&&out[32]==SI_OK&&f.events==1);
 memcpy(first,out,sizeof first);
 assert(mu_siw2_child_dispatch(10,in,out)==0&&!memcmp(out,first,sizeof first)&&f.events==1);
 e.state=3;si_child_state_encode(&e,in);
 assert(mu_siw2_child_dispatch(10,in,out)==0&&out[32]==SI_BAD_REQUEST&&f.events==1);
 e.state=2;e.sequence=2;e.child=124;si_child_state_encode(&e,in);
 assert(mu_siw2_child_dispatch(10,in,out)==-1&&f.events==1);
 e.child=123;si_child_state_encode(&e,in);
 f.child_ok=0;assert(mu_siw2_child_dispatch(10,in,out)==-1&&f.events==1);
 puts("R105331_UPSTREAM_SIA3_CHILD_STATE_LEDGER_PASS_FIXTURE_ONLY");
 puts("R105329_UPSTREAM_SIW2_LEDGER_AND_OWNER_DISPATCH_PASS_FIXTURE_ONLY");
}
