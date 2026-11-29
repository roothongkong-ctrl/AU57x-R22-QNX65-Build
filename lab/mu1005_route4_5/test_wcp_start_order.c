/* Coordinator fixtures only, native startup evidence is not simulated into production. */
#define _POSIX_C_SOURCE 200809L
#include "wcp_start.h"
#include "bt_startup_snapshot.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
static int check_private;static char expected_si[108],expected_cprx[108];
static int endpoints(void*v,const char*s,const char*c){(void)v;return !strcmp(s,expected_si)&&!strcmp(c,expected_cprx);}
static int has(char*const e[],const char*k,const char*v){size_t n=strlen(k);for(unsigned i=0;e[i];i++)if(!strncmp(e[i],k,n)&&!strcmp(e[i]+n,v))return 1;return 0;}
static int auth,started,lease,held,spawns,retracts,revoke_after_spawn,poll_wait,polls;
static int authorized(void*p){(void)p;return auth;}
static int enter(void*p){(void)p;if(!lease)return 0;assert(!held);held=1;return 1;}
static void leave(void*p){(void)p;assert(held);held=0;}
static int read_live(void*p,uint32_t a,void*b,size_t n){(void)p;(void)a;(void)b;(void)n;assert(held);return 0;}
int mu_bt_sdk_lifecycle_sites(int(*r)(void*,uint32_t,void*,size_t),void*p){(void)r;(void)p;assert(held);return started;}
uint32_t mu_bt_sdk_service_address(int(*r)(void*,uint32_t,void*,size_t),void*p){(void)r;(void)p;assert(held);return started?0x1234:0;}
static int identity(void*p,const char*s){(void)p;(void)s;return 1;}
int mu_supervised_notify_prepare(MuDaemonSupervisor*d,MuBtNotifyBinding*n,const char*p,char*const e[],int(*i)(void*,const char*),void*ic,int(*a)(void*,const char*),void*ac){
 (void)p;(void)i;(void)ic;(void)a;(void)ac;assert(!held);if(check_private){assert(has(e,"MHI2Q_CP_SI_CONTROL=",expected_si)&&has(e,"MHI2Q_CP_SI_SOCKET=",expected_si)&&has(e,"MHI2Q_CP_CPRX_SOCKET=",expected_cprx)&&has(e,"MU1005_BRIDGE_READY=","1"));}spawns++;d->pid=99;d->fd=8;d->transferred=1;*n->prepared_fd=8;if(revoke_after_spawn)started=0;return 0;
}
int mu_daemon_supervisor_retract_unpublished(MuDaemonSupervisor*d,int f){assert(f==8&&d->transferred);retracts++;d->transferred=0;d->fd=-1;return 0;}
int mu_supervised_startup_tick(MuSupervisedStartup*s,MuDaemonSupervisor*d,const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,int(*t)(void),unsigned a,unsigned b,int(*fn)(void*),void*c){
 (void)s;(void)d;(void)n;(void)q;(void)t;(void)a;(void)b;polls++;assert(fn(c)==1);return poll_wait?0:1;
}
int main(void){
 MuWcpStart s={0};Au98Handoff h={0};
 MuBtNotifyBinding n={.handoff=&h};
 MuBtQueuePulseBinding q={.owner={.read_live=read_live},.enter=enter,.leave=leave};
 char*env[]={0};
 #define B() mu_wcp_start_begin(&s,&n,&q,"/donor",env,identity,0,identity,0,authorized,0)
 assert(B()==MU_WCP_START_WAIT&&!spawns);
 auth=1;assert(B()==MU_WCP_START_WAIT&&!spawns);
 lease=1;assert(B()==MU_WCP_START_WAIT&&!spawns);
 started=1;revoke_after_spawn=1;assert(B()==-1&&spawns==1&&retracts==1&&s.fd==-1);
 s=(MuWcpStart){0};started=1;revoke_after_spawn=0;
 assert(B()==0&&spawns==2&&s.phase==1);
 assert(mu_wcp_start_cancel_unpublished(&s)==0&&retracts==2&&s.fd==-1);
 s=(MuWcpStart){0};assert(B()==0);
 assert(mu_wcp_start_poll(&s,authorized,0)==1);
 assert(mu_wcp_start_cancel_unpublished(&s)==-1&&retracts==2);
 puts("ORIGINAL_STARTUP_BEFORE_DONOR_AND_UNPUBLISHED_RETRACTION_PASS_FIXTURE_ONLY");
 char tmp[]="/tmp/mu347-XXXXXX";assert(mkdtemp(tmp));
 snprintf(expected_si,sizeof expected_si,"%s/si.sock",tmp);
 snprintf(expected_cprx,sizeof expected_cprx,"%s/cprx.sock",tmp);
 struct sockaddr_un a={0};a.sun_family=AF_UNIX;strcpy(a.sun_path,expected_si);
 MuWcpPrivateConfig c={tmp,tmp,geteuid(),getegid(),0,endpoints};
 s=(MuWcpStart){0};check_private=1;
 #define P(e) mu_wcp_start_begin_private(&s,&n,&q,"/donor",e,&c,identity,0,identity,0,authorized,0)
 int before=spawns;
 assert(P(env)==-1&&spawns==before); /* missing SI endpoint */
 int listener=socket(AF_UNIX,SOCK_STREAM,0);assert(listener>=0&&!bind(listener,(struct sockaddr*)&a,sizeof a)&&!chmod(expected_si,0600)&&!listen(listener,1));
 char*bad[]={"MHI2Q_CP_SI_CONTROL=/wrong",0};
 assert(P(bad)==-1&&spawns==before);
 assert(P(env)==0&&spawns==before+1); /* CPRX intentionally absent */
 int old_polls=polls,old_retracts=retracts;
 char moved[128];snprintf(moved,sizeof moved,"%s/old.sock",tmp);
 assert(!rename(expected_si,moved));
 assert(mu_wcp_start_poll(&s,authorized,0)==-1&&polls==old_polls&&retracts==old_retracts+1);
 assert(!rename(moved,expected_si));
 s=(MuWcpStart){0};assert(P(env)==0);
 poll_wait=1;assert(mu_wcp_start_poll(&s,authorized,0)==0&&polls==old_polls+1);
 assert(!rename(expected_si,moved));
 assert(mu_wcp_start_poll(&s,authorized,0)==-1&&polls==old_polls+1&&retracts==old_retracts+1);
 assert(!rename(moved,expected_si));
 s=(MuWcpStart){0};assert(P(env)==0);
 poll_wait=0;assert(mu_wcp_start_poll(&s,authorized,0)==1&&polls==old_polls+2);
 close(listener);assert(!unlink(expected_si)&&!rmdir(tmp));
 puts("R105348_PRIVATE_ENDPOINT_LEASE_UNTIL_PUBLICATION_PASS");
 puts("R105347_DONOR_PRIVATE_ENV_START_ORDER_PASS");
}
