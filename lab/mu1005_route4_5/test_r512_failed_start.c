#define _POSIX_C_SOURCE 200809L
#include "daemon_supervisor.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
static int verify(void*ctx,const char*p){(void)ctx;return p&&p[0]=='/';}
int main(int argc,char**argv){
 assert(argc==2);
 char *env[]={"MU1005_BRIDGE_FD=3","MU1005_BRIDGE_READY=1",NULL};
 MuDaemonSupervisor s={.fd=-1};
 assert(mu_daemon_supervisor_start(&s,argv[1],env,verify,NULL)==-1);
 assert(s.pid>0&&s.fd==-1&&!s.active&&!s.transferred&&s.reaped);
 int status;errno=0;assert(waitpid(s.pid,&status,WNOHANG)==-1&&errno==ECHILD);
 assert(mu_daemon_supervisor_close(&s)==0);
 puts("R512_FAILED_START_CHILD_REAP_PASS");
 return 0;
}
