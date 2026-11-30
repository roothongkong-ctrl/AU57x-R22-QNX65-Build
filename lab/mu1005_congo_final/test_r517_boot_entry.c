/* Actual pthread boot dispatch with only the downstream controller stubbed. */
#define _POSIX_C_SOURCE 200809L
#include "congo_boot_entry.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
extern void mu_congo_boot_test_arm(void);
static int pinned,calls;
int au57x_r92_stock_image_verified(void){return pinned;}
static int yes(void*x){(void)x;return 1;}
static int digest(void*x,const char*n,char out[65]){(void)x;(void)n;(void)out;return 0;}
int mu_congo_auto_start_run(MuCongoAutoStart*s,const MuCongoAutoConfig*c,int(*stop)(void*),void*x){
 assert(s&&c&&c->digest==digest);__sync_fetch_and_add(&calls,1);
 for(int i=0;i<500;i++){
  if(stop(x)==1)return 2;
  struct timespec d={0,1000000L};nanosleep(&d,0);
 }
 return -1;
}
int main(int argc,char**argv){
 (void)argv;
 MuCongoDaemonConfig d={0};MuBtNotifyBinding n={0};MuBtQueuePulseBinding q={0};
 MuCongoAutoConfig c={&d,&n,&q,digest,0,yes,yes,yes,0};
 assert(mu_congo_boot_status()==0);
 mu_congo_boot_test_arm();assert(mu_congo_boot_status()==0&&mu_congo_boot_bind(&c)==1);
 pinned=1;mu_congo_boot_test_arm();assert(mu_congo_boot_status()==1);
 if(argc>1){
  mu_congo_boot_request_stop();
  assert(mu_congo_boot_status()==3&&mu_congo_boot_bind(&c)==-1&&calls==0);
  mu_congo_boot_test_arm();assert(mu_congo_boot_status()==3);
  puts("R544_CANCEL_BEFORE_BIND_PASS");return 0;
 }
 assert(mu_congo_boot_bind(&c)==0);
 assert(mu_congo_boot_bind(&c)==-1);
 mu_congo_boot_request_stop();
 for(int i=0;i<500&&mu_congo_boot_status()==2;i++){struct timespec d={0,1000000L};nanosleep(&d,0);}
 assert(mu_congo_boot_status()==3&&calls==1);
 puts("R517_BOOT_WORKER_ONCE_PASS");
}
