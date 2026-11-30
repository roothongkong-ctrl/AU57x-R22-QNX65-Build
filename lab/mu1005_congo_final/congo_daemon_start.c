#define _POSIX_C_SOURCE 200809L
#include "congo_daemon_start.h"
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <spawn.h>
#include <signal.h>
static int path_ok(const char*p){
 if(!p||*p!='/'||strlen(p)>200||strstr(p,"/../")||strstr(p,"/./"))return 0;
 for(;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p=='/'||*p=='_'||*p=='.'||*p=='-'))return 0;
 return 1;
}
static int mac_ok(const char*m){
 if(!m||strlen(m)!=17)return 0;
 unsigned any=0,all=255,byte=0;
 for(unsigned i=0;i<17;i++){
  if(i%3==2){if(m[i]!=':')return 0;continue;}
  unsigned char ch=(unsigned char)m[i];unsigned v;
  if(ch>='0'&&ch<='9')v=ch-'0';
  else if(ch>='a'&&ch<='f')v=ch-'a'+10;
  else if(ch>='A'&&ch<='F')v=ch-'A'+10;
  else return 0;
  if(i%3==0)byte=v<<4;
  else{byte|=v;any|=byte;all&=byte;}
 }
 return any&&all!=255;
}
static int make(char*out,size_t n,const char*fmt,const char*a,const char*b,const char*c){
 int k=snprintf(out,n,fmt,a,b,c);return k>=0&&(size_t)k<n;
}
static int config_ok(const MuCongoDaemonConfig*c){
 if(!c||!path_ok(c->root)||!path_ok(c->pairdir)||!path_ok(c->gate)||!path_ok(c->dio_up)||
    !mac_ok(c->btmac)||!c->libraries||strlen(c->libraries)>400||!c->base_env||
    !c->admit||!c->auth_device_owned||!c->listener_owned)return 0;
 /* One controlled environment; no inherited override of MFi, launch,
  * preload, or receiver paths. Library directories are covered by admit. */
 for(unsigned i=0;c->base_env[i];i++){
  if(i>=100||!strchr(c->base_env[i],'=')||
    !strncmp(c->base_env[i],"WCP_",4)||!strncmp(c->base_env[i],"LD_",3))return 0;
 }
 return 1;
}
static int authority(const MuCongoDaemonConfig*c){
 char pair[240],daemon[240],nv[240],helper[240];
 if(!config_ok(c)||!make(pair,sizeof pair,"%s/wcppaird",c->root,0,0)||
    !make(daemon,sizeof daemon,"%s/wcpd",c->root,0,0)||
    !make(nv,sizeof nv,"%s/nv/libairplay.so",c->root,0,0)||
    !make(helper,sizeof helper,"%s/mu1005-congo-exec",c->root,0,0))return 0;
 /* admit verifies exact donor executable+auth module hashes, real wired
  * priority, exclusive supervisor, paths, libraries and DIO callback. */
 return c->admit(c->ctx,pair,daemon,nv,helper)==1;
}
static pid_t child_start(const MuCongoDaemonConfig*c,int pair){
 char helper[240],path[240],libs[900],dir[240],nv[240],gate[240],dio[240],mac[64];
 char *env[112],*av[]={helper,(char*)c->root,path,NULL};unsigned n=0;
 if(!authority(c)||c->auth_device_owned(c->ctx)!=1||
    !make(helper,sizeof helper,"%s/mu1005-congo-exec",c->root,0,0)||
    !make(path,sizeof path,pair?"%s/wcppaird":"%s/wcpd",c->root,0,0)||
    !make(libs,sizeof libs,pair?"LD_LIBRARY_PATH=%s/nv:%s:%s":"LD_LIBRARY_PATH=%s:%s",c->root,pair?c->root:c->libraries,pair?c->libraries:0)||
    !make(dir,sizeof dir,"WCP_PAIRDIR=%s",c->pairdir,0,0)||
    !make(nv,sizeof nv,"WCP_NVAIRPLAY=%s/nv/libairplay.so",c->root,0,0)||
    !make(gate,sizeof gate,"WCP_GATE=%s",c->gate,0,0)||
    !make(dio,sizeof dio,"WCP_DIO_UP=%s",c->dio_up,0,0)||
    !make(mac,sizeof mac,"WCP_BTMAC=%s",c->btmac,0,0))return -1;
 for(;c->base_env[n];n++)env[n]=c->base_env[n];
 env[n++]=libs;env[n++]=dir;
 if(pair)env[n++]=nv;
 else{env[n++]="WCP_START=1";env[n++]=gate;env[n++]=dio;env[n++]=mac;}
 env[n]=0;
#if defined(__QNXNTO__)
 int map[]={0,1,2};
 return spawn(helper,3,map,NULL,av,env);
#else
 (void)av;(void)env;errno=ENOSYS;return -1; /* never run donor on host */
#endif
}
static int child_live(pid_t*p,int*detail){
 if(detail)*detail=0;
 if(*p<=0)return 0;
 int status;pid_t r=waitpid(*p,&status,WNOHANG);
 if(r==0)return 1;
 if(r==*p){if(detail)*detail=status;*p=0;return 0;}
 if(detail)*detail=errno;
 return -1;
}
static int observe(MuCongoDaemonStart*s,MuCongoStartReason why,int detail){
 s->reason=why;s->detail=detail;return 0;
}
static int fail(MuCongoDaemonStart*s,MuCongoStartReason why,int detail){
 observe(s,why,detail);s->phase=-1;return -1;
}
int mu_congo_daemon_begin(MuCongoDaemonStart*s,const MuCongoDaemonConfig*c,uint64_t now){
 if(!s||s->phase||s->pair||s->daemon||now>UINT64_MAX-90000u||!authority(c))return -1;
 s->config=*c;s->deadline=now+90000u;s->phase=1;s->timed_out=0;return observe(s,MU_CONGO_WAIT_DEVICE,0);
}
int mu_congo_daemon_tick(MuCongoDaemonStart*s,uint64_t now){
 if(!s||s->phase<1||s->phase>4)return -1;
 MuCongoDaemonConfig*c=&s->config;
 if(!authority(c))return fail(s,MU_CONGO_ADMISSION_LOST,0);
 if(s->phase!=4&&now>=s->deadline){s->timed_out=1;s->phase=-1;return -1;}
 if(s->phase==1){
  /* Presence is not authorization; keep the original admission contract. */
  if(access("/dev/i2c8",F_OK))return observe(s,MU_CONGO_WAIT_DEVICE,errno);
  if(c->auth_device_owned(c->ctx)!=1)return observe(s,MU_CONGO_WAIT_AUTH,0);
  errno=0;s->pair=child_start(c,1);
  if(s->pair<=0)return fail(s,MU_CONGO_PAIR_START,errno);
  s->phase=2;return observe(s,MU_CONGO_WAIT_PAIR_LISTENER,0);
 }
 int detail=0;
 int live=child_live(&s->pair,&detail);
 if(live!=1)return fail(s,live==0?MU_CONGO_PAIR_EXIT:MU_CONGO_PAIR_WAIT_ERROR,detail);
 if(c->auth_device_owned(c->ctx)!=1)return fail(s,MU_CONGO_AUTH_LOST,0);
 if(s->phase==2){
  if(c->listener_owned(c->ctx,s->pair,57343u)!=1)return observe(s,MU_CONGO_WAIT_PAIR_LISTENER,0);
  errno=0;s->daemon=child_start(c,0);
  if(s->daemon<=0)return fail(s,MU_CONGO_DAEMON_START,errno);
  s->phase=3;return observe(s,MU_CONGO_WAIT_DAEMON_LISTENER,0);
 }
 live=child_live(&s->daemon,&detail);
 if(live!=1)return fail(s,live==0?MU_CONGO_DAEMON_EXIT:MU_CONGO_DAEMON_WAIT_ERROR,detail);
 if(c->listener_owned(c->ctx,s->pair,57343u)!=1||c->listener_owned(c->ctx,s->daemon,57342u)!=1)
  return s->phase==4?fail(s,MU_CONGO_LISTENER_LOST,0):observe(s,MU_CONGO_WAIT_DAEMON_LISTENER,0);
 s->phase=4;observe(s,MU_CONGO_START_READY,0);return 1;
}
int mu_congo_daemon_reap(MuCongoDaemonStart*s){
 if(!s||!s->phase)return -1;
 s->phase=-1;
 int a=child_live(&s->daemon,NULL),b=child_live(&s->pair,NULL);
 return a<0||b<0?-1:(a||b?1:0);
}

/* Supervisor is the sole waiter for these spawn-created direct children.
 * Never search by name, signal a process group, or escalate to SIGKILL.
 * Release proof must cover the OEM transport/receiver and absence of
 * ongoing hardware operations; a mere idle snapshot is not sufficient. */
int mu_congo_daemon_stop_tick(MuCongoDaemonStart*s,uint64_t now,
 int(*released)(void*),void*ctx){
 if(!s||s->phase!=-1||!released)return -1;
 if(s->stop_failed)return -1;
 if(!s->daemon&&!s->pair)return 0;
 if(!s->stop_deadline){
  if(now>UINT64_MAX-10000u){s->stop_failed=1;return -1;}
  s->stop_deadline=now+10000u;
 }
 if(now>=s->stop_deadline){s->stop_failed=1;return -1;}
 if(released(ctx)!=1)return 1;
 /* Stop wireless main first, then its pairing helper. Retain the PID
  * until waitpid confirms exit; no PID reuse window with sole waiter. */
 pid_t *pid=s->daemon?&s->daemon:&s->pair;
 unsigned bit=s->daemon?1u:2u;
 int live=child_live(pid,NULL);
 if(live<0){s->stop_failed=1;return -1;}
 if(!live)return s->daemon||s->pair?1:0;
 if(!(s->stop_sent&bit)){
  if(released(ctx)!=1)return 1;
  if(kill(*pid,SIGTERM)!=0){s->stop_failed=1;return -1;}
  s->stop_sent|=bit;
 }
 return 1;
}
