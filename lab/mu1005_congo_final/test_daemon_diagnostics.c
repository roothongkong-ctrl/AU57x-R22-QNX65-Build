/* R419 host-only diagnostics. Never access hardware or run donor. */
#define _POSIX_C_SOURCE 200809L
#include "congo_daemon_start.h"
#include <assert.h>
#include <errno.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
static int node,auth=1,admitted=1,listener=1,child_mode;
int __wrap_access(const char*p,int m){(void)m;assert(!strcmp(p,"/dev/i2c8"));if(node)return 0;errno=ENOENT;return -1;}
pid_t __wrap_waitpid(pid_t p,int*s,int opt){assert(p>0&&opt==WNOHANG);if(child_mode==1&&p==22){*s=256;return p;}if(child_mode==2&&p==22){errno=ECHILD;return -1;}return 0;}
static int admit(void*x,const char*a,const char*b,const char*c,const char*d){(void)x;(void)a;(void)b;(void)c;(void)d;return admitted;}
static int own(void*x){(void)x;return auth;}
static int listen_ok(void*x,pid_t p,unsigned port){(void)x;assert(p>0&&(port==57342||port==57343));return listener;}
int main(void){
 char*env[]={NULL};
 MuCongoDaemonConfig c={"/review","/review/lib","/review/pair","/review/gate","/review/dio","02:00:00:00:00:01",env,NULL,admit,own,listen_ok};
 MuCongoDaemonStart s={0};
 assert(!mu_congo_daemon_begin(&s,&c,0));
 assert(!mu_congo_daemon_tick(&s,1)&&s.reason==MU_CONGO_WAIT_DEVICE&&s.detail==ENOENT);
 node=1;auth=0;
 assert(!mu_congo_daemon_tick(&s,2)&&s.reason==MU_CONGO_WAIT_AUTH);
 assert(mu_congo_daemon_tick(&s,90000)==-1&&s.timed_out&&s.reason==MU_CONGO_WAIT_AUTH);
 memset(&s,0,sizeof s);auth=1;
 assert(!mu_congo_daemon_begin(&s,&c,0));assert(mu_congo_daemon_tick(&s,1)==-1&&s.reason==MU_CONGO_PAIR_START&&s.detail==ENOSYS);
 memset(&s,0,sizeof s);assert(!mu_congo_daemon_begin(&s,&c,0));s.phase=3;s.pair=11;s.daemon=22;
 child_mode=1;assert(mu_congo_daemon_tick(&s,1)==-1&&s.reason==MU_CONGO_DAEMON_EXIT&&WEXITSTATUS(s.detail)==1);
 memset(&s,0,sizeof s);assert(!mu_congo_daemon_begin(&s,&c,0));s.phase=3;s.pair=11;s.daemon=22;
 child_mode=2;assert(mu_congo_daemon_tick(&s,1)==-1&&s.reason==MU_CONGO_DAEMON_WAIT_ERROR&&s.detail==ECHILD);
 memset(&s,0,sizeof s);assert(!mu_congo_daemon_begin(&s,&c,0));s.phase=3;s.pair=11;s.daemon=22;
 child_mode=0;assert(mu_congo_daemon_tick(&s,1)==1&&s.reason==MU_CONGO_START_READY);
 listener=0;assert(mu_congo_daemon_tick(&s,2)==-1&&s.reason==MU_CONGO_LISTENER_LOST);
 memset(&s,0,sizeof s);assert(!mu_congo_daemon_begin(&s,&c,0));s.phase=3;s.pair=11;s.daemon=22;auth=0;
 assert(mu_congo_daemon_tick(&s,1)==-1&&s.reason==MU_CONGO_AUTH_LOST);
 return 0;
}
