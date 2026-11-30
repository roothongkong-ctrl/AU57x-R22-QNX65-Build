/* Test exact-build selection and automatic delegation, not OEM runtime. */
#include "congo_first_start.h"
#include <assert.h>
#include <stdio.h>
static unsigned begin_calls;
int mu_congo_first_begin(MuCongoFirstStart*s,const MuCongoDaemonConfig*c,
 const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,unsigned t,uint64_t now){
 (void)c;(void)n;(void)q;assert(s&&t==10&&now==100);++begin_calls;return 0;
}
typedef struct {size_t calls,bad,missing;} F;
static int digest(void*v,const char*name,char out[65]){
 F*f=v;size_t i=f->calls++;
 assert(i<mu1005_congo_profile.image_count);
 assert(!strcmp(name,mu1005_congo_images[i].name));
 if(f->missing==i+1)return 0;
 assert(strlen(mu1005_congo_images[i].sha256)==64);
 memcpy(out,mu1005_congo_images[i].sha256,65);
 if(f->bad==i+1)out[0]=out[0]=='0'?'1':'0';
 return 1;
}
int main(void){
 F f={0};MuCongoFirstStart s={0};size_t failed=9;
 assert(mu_congo_first_begin_auto(&s,NULL,NULL,NULL,10,100,digest,&f,&failed)==0);
 assert(begin_calls==1&&failed==0&&f.calls==5);
 for(size_t i=1;i<=5;i++){
  f=(F){.bad=i};
  assert(mu_congo_first_begin_auto(&s,NULL,NULL,NULL,10,100,digest,&f,&failed)==-1);
  assert(failed==i&&begin_calls==1);
  f=(F){.missing=i};
  assert(mu_congo_first_begin_auto(&s,NULL,NULL,NULL,10,100,digest,&f,&failed)==-1);
  assert(failed==i&&begin_calls==1);
 }
 assert(mu_congo_first_begin_auto(&s,NULL,NULL,NULL,10,100,NULL,&f,&failed)==-1);
 assert(begin_calls==1);
 puts("R513_EXACT_PROFILE_AUTOMATIC_DISPATCH_PASS_FIXTURE");
}
