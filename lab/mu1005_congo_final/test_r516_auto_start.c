/* Startup orchestration fixture; no claim of live Bluetooth/MFi. */
#include "congo_auto_start.h"
#include <assert.h>
#include <stdio.h>
static int auth=1,idle=1,lease=1,started,begin_count,tick_count,stop_count,retired,released,fail_tick;
static int yes(void*x){(void)x;return 1;}
static int a(void*x){(void)x;return auth;}
static int w(void*x){(void)x;return idle;}
static int e(void*x){(void)x;return lease;}
static void l(void*x){(void)x;}
static int rd(void*x,uint32_t p,void*b,size_t n){(void)x;(void)p;(void)b;(void)n;return 0;}
static int d(void*x,const char*n,char o[65]){(void)x;(void)n;(void)o;return 0;}
static int r(void*x){(void)x;return retired;}
static int u(void*x){(void)x;return released;}
int mu_bt_sdk_lifecycle_sites(int(*f)(void*,uint32_t,void*,size_t),void*x){(void)f;(void)x;return 1;}
uint32_t mu_bt_sdk_service_address(int(*f)(void*,uint32_t,void*,size_t),void*x){(void)f;(void)x;return started?0x1234:0;}
int mu_congo_first_begin_auto(MuCongoFirstStart*s,const MuCongoDaemonConfig*c,const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,unsigned t,uint64_t now,MuCongoImageDigest f,void*x,size_t*bad){
 (void)c;(void)n;(void)q;(void)now;(void)f;(void)x;(void)bad;assert(t==500&&s->phase==0);s->phase=1;++begin_count;return 0;
}
int mu_congo_first_tick(MuCongoFirstStart*s,uint64_t now,int(*f)(void*),void*x){
 (void)now;assert(f(x)==1);++tick_count;if(!fail_tick)s->admission=1;return fail_tick?-1:tick_count>=2?1:0;
}
int mu_congo_first_stop_tick(MuCongoFirstStart*s,uint64_t now,int(*rfn)(void*),int(*ufn)(void*),void*x){
 (void)now;assert(s->admission==2u);++stop_count;return rfn(x)==1&&ufn(x)==1?0:1;
}
int main(void){
 MuCongoDaemonConfig dc={0};MuBtNotifyBinding n={0};MuBtQueuePulseBinding q={0};
 n.policy.wired_idle=w;n.proof.original_image_verified=yes;
 q.enter=e;q.leave=l;q.owner.read_live=rd;
 MuCongoAutoConfig c={&dc,&n,&q,d,0,a,r,u,0};MuCongoAutoStart s={0};
 assert(mu_congo_auto_start_tick(&s,&c,1,0)==0&&begin_count==0);
 started=1;idle=0;
 assert(mu_congo_auto_start_tick(&s,&c,2,0)==0&&begin_count==0);
 idle=1;lease=0;
 assert(mu_congo_auto_start_tick(&s,&c,3,0)==0&&begin_count==0);
 lease=1;auth=0;
 assert(mu_congo_auto_start_tick(&s,&c,4,0)==0&&begin_count==0);
 auth=1;
 assert(mu_congo_auto_start_tick(&s,&c,5,0)==0&&begin_count==1);
 assert(mu_congo_auto_start_tick(&s,&c,6,0)==1&&begin_count==1);
 assert(mu_congo_auto_start_tick(&s,&c,7,0)==1&&begin_count==1);
 assert(mu_congo_auto_start_tick(&s,&c,8,1)==0&&stop_count==1);
 retired=1;released=1;
 assert(mu_congo_auto_start_tick(&s,&c,9,1)==2);
 assert(mu_congo_auto_start_tick(&s,&c,10,0)==2&&begin_count==1);
 MuCongoAutoStart t={0};started=0;
 assert(mu_congo_auto_start_tick(&t,&c,1,0)==0);
 assert(mu_congo_auto_start_tick(&t,&c,90001,0)==-1&&begin_count==1);
 MuCongoAutoStart f={0};started=1;fail_tick=1;retired=released=0;
 assert(mu_congo_auto_start_tick(&f,&c,1,0)==0&&f.phase==3);
 retired=released=1;
 assert(mu_congo_auto_start_tick(&f,&c,2,0)==-1&&begin_count==2);
 /* New fault cases start with already published admission. They must
  * close the gate without calling untrusted cleanup or inventing release. */
 fail_tick=0;
 for(int lane=0;lane<4;lane++){
  MuCongoAutoStart bad={0};
  bad.phase=2;bad.first.phase=3;bad.first.admission=1;bad.last_now=50;
  int before=stop_count;
  int rc=lane==0?mu_congo_auto_start_tick(&bad,&c,49,0):
         lane==1?mu_congo_auto_start_tick(&bad,NULL,51,0):
         lane==2?mu_congo_auto_start_tick(&bad,&c,51,2):
                 mu_congo_auto_start_run(&bad,&c,NULL,NULL);
  assert(rc==-1&&bad.first.admission==2u&&bad.phase==-1&&stop_count==before);
 }
 MuCongoAutoStart timeout={0};
 timeout.phase=3;timeout.first.phase=3;timeout.first.admission=1;
 timeout.last_now=50;timeout.stop_deadline=51;
 assert(mu_congo_auto_start_tick(&timeout,&c,51,0)==-1&&timeout.first.admission==2u);
 puts("R598_TERMINAL_ADMISSION_REVOKED_FIXTURE_PASS");
 puts("R516_AUTO_START_ON_REAL_READY_CONTRACT_FIXTURE_PASS");
}
