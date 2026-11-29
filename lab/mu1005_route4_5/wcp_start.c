/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#include "wcp_start.h"
#include "bt_startup_snapshot.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/un.h>
static int begin_prepared(MuWcpStart*s,const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,
 const char*path,char*const env[],int(*identity)(void*,const char*),void*ic,
 int(*ack)(void*,const char*),void*ac){
 char *child[128];
 unsigned i=0;
 if(!s||s->phase||s->daemon.pid>0||!n||!q||!path||!identity||!ack||
    !n->handoff||n->handoff->state!=AU98_EMPTY||n->worker||
    n->daemon_verified||n->ack_daemon_verified||n->daemon_context||
    !q->enter||!q->leave||!q->owner.read_live)return -1;
 /* Generate the exact inherited descriptor contract once, not a second
  * listener. Preserve the existing AP environment, reject ambiguity. */
 if(env)for(;env[i];++i){
  if(i>=125||!strncmp(env[i],"MU1005_BRIDGE_FD=",17)||
     !strncmp(env[i],"MU1005_BRIDGE_READY=",20))return -1;
  child[i]=env[i];
 }
 child[i++]="MU1005_BRIDGE_FD=3";
 child[i++]="MU1005_BRIDGE_READY=1";
 child[i]=0;
 s->notify=*n;s->queue=*q;s->fd=-1;s->notify.prepared_fd=&s->fd;
 int rc=mu_supervised_notify_prepare(&s->daemon,&s->notify,path,child,identity,ic,ack,ac);
 if(rc){s->phase=-1;return rc;}
 s->phase=1;
 return 0;
}
/* Real original initialized service, not a delay or DID trace.
 * The same lifetime lease is needed during the original read. */
static int stock_ready(const MuBtQueuePulseBinding*q,int(*authorized)(void*),void*ctx){
 if(!q||!q->enter||!q->leave||!q->owner.read_live||!authorized)return -1;
 int a=authorized(ctx);if(a!=1)return a==0?0:-1;
 int entered=q->enter(q->lease_context);if(entered!=1)return entered==0?0:-1;
 const MuBtOwner*o=&q->owner;
 uint32_t service=0;
 if(mu_bt_sdk_lifecycle_sites(o->read_live,o->opaque))
  service=mu_bt_sdk_service_address(o->read_live,o->opaque);
 q->leave(q->lease_context);
 if(!service||(o->services_address&&service!=o->services_address))return 0;
 a=authorized(ctx);return a==1?1:(a==0?0:-1);
}
int mu_wcp_start_begin(MuWcpStart*s,const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,
 const char*path,char*const env[],int(*identity)(void*,const char*),void*ic,
 int(*ack)(void*,const char*),void*ac,int(*authorized)(void*),void*ctx){
 if(!s||s->phase||s->daemon.pid>0)return -1;
 int r=stock_ready(q,authorized,ctx);
 if(r!=1)return r==0?MU_WCP_START_WAIT:-1;
 r=begin_prepared(s,n,q,path,env,identity,ic,ack,ac);
 if(r!=0)return r;
 /* READY wait may have outlived the original service. No publication
  * has taken place yet; retract the mailbox and reap safely. */
 if(stock_ready(q,authorized,ctx)!=1){
  (void)mu_wcp_start_cancel_unpublished(s);return -1;
 }
 return 0;
}
static int private_live(const MuWcpPrivateLease*);
typedef struct { MuWcpStart *s; int(*authorized)(void*); void *ctx; } PollProof;
static int poll_auth(void*v){
 PollProof*p=v;
 int r=p->authorized(p->ctx);
 if(r!=1)return r;
 return private_live(&p->s->private_lease)?1:-1;
}
int mu_wcp_start_poll(MuWcpStart*s,int(*authorized)(void*),void*ctx){
 if(!s||!authorized)return -1;
 if(s->phase==3)return 1;
 if(s->phase!=1&&s->phase!=2)return -1;
 PollProof p={s,authorized,ctx};
 if(s->private_lease.configured){
  int valid=poll_auth(&p);
  if(valid==0)return 0;
  if(valid!=1){
   if(s->phase==1)(void)mu_wcp_start_cancel_unpublished(s);
   else s->phase=-1; /* publication may have begun: retain for owner */
   return -1;
  }
 }
 s->phase=2; /* no cancellation from supervisor after first queue attempt */
 int rc=mu_supervised_startup_tick(&s->startup,&s->daemon,&s->notify,
  &s->queue,0,500,1,s->private_lease.configured?poll_auth:authorized,
  s->private_lease.configured?(void*)&p:ctx);
 if(rc==1)s->phase=3;
 else if(rc<0)s->phase=-1;
 return rc;
}
int mu_wcp_start_cancel_unpublished(MuWcpStart*s){
 if(!s||(s->phase!=1&&s->phase!=-2)||s->fd<0)return -1;
 /* No poll occurred. Supervisor identity check does not require the
  * child to be alive; close its exact endpoint even after child exit. */
 int rc=mu_daemon_supervisor_retract_unpublished(&s->daemon,s->fd);
 if(rc<0){s->phase=-2;return rc;}
 s->fd=-1;s->phase=-1;return rc;
}

/* The existing QNX donor reads SI_CONTROL, SI_SOCKET, SI_UID/GID and
 * CPRX_SOCKET/UID/GID. Generate those exact keys in the spawn environment;
 * no global setenv, no TCP fallback, no guessed production path. */
typedef struct {
 const MuWcpPrivateConfig *config;
 int (*authorized)(void*);void *ctx;
 char si[108],cprx[108];
 struct stat sd,cd,ss;
} PrivateStart;
static int same_inode(const struct stat*a,const struct stat*b){
 return a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_uid==b->st_uid&&a->st_gid==b->st_gid&&a->st_mode==b->st_mode;
}
static int directory(const char*d,uid_t u,gid_t g,struct stat*s){
 size_t n;
 if(!d||d[0]!='/'||(n=strlen(d))<2||n>80||d[n-1]=='/'||
 strstr(d,"//")||strstr(d,"/../")||strstr(d,"/./")||
 !strcmp(d+n-2,"/.")||(n>=3&&!strcmp(d+n-3,"/..")))return 0;
 return !lstat(d,s)&&S_ISDIR(s->st_mode)&&(s->st_mode&07777)==0700&&s->st_uid==u&&s->st_gid==g;
}
static int socket_mode(const char*p,uid_t u,gid_t g,struct stat*s,int optional){
 if(lstat(p,s))return optional&&errno==ENOENT;
 return S_ISSOCK(s->st_mode)&&(s->st_mode&07777)==0600&&s->st_uid==u&&s->st_gid==g;
}
static int private_live(const MuWcpPrivateLease*l){
 struct stat a,b,s,t;
 return l->configured&&l->verified&&
 directory(l->si_dir,l->uid,l->gid,&a)&&same_inode(&a,&l->sd)&&
 directory(l->cprx_dir,l->uid,l->gid,&b)&&same_inode(&b,&l->cd)&&
 socket_mode(l->si,l->uid,l->gid,&s,0)&&same_inode(&s,&l->ss)&&
 socket_mode(l->cprx,l->uid,l->gid,&t,1)&&
 l->verified(l->ctx,l->si,l->cprx)==1;
}
static int private_auth(void*v){
 PrivateStart*x=v;const MuWcpPrivateConfig*c=x->config;
 struct stat a,b,s,t;
 int r=x->authorized(x->ctx);
 if(r!=1)return r;
 if(!directory(c->si_dir,c->uid,c->gid,&a)||!same_inode(&a,&x->sd)||
 !directory(c->cprx_dir,c->uid,c->gid,&b)||!same_inode(&b,&x->cd)||
 !socket_mode(x->si,c->uid,c->gid,&s,0)||!same_inode(&s,&x->ss)||
 !socket_mode(x->cprx,c->uid,c->gid,&t,1))return -1;
 return c->verified(c->ctx,x->si,x->cprx)==1?1:-1;
}
int mu_wcp_start_begin_private(MuWcpStart*s,const MuBtNotifyBinding*n,const MuBtQueuePulseBinding*q,
 const char*path,char*const env[],const MuWcpPrivateConfig*c,int(*identity)(void*,const char*),void*ic,
 int(*ack)(void*,const char*),void*ac,int(*authorized)(void*),void*ctx){
 PrivateStart x={0};char vars[7][160];char*child[128];unsigned count=0;
 if(!c||!c->verified||!authorized||c->uid!=geteuid()||c->gid!=getegid()||
 !directory(c->si_dir,c->uid,c->gid,&x.sd)||!directory(c->cprx_dir,c->uid,c->gid,&x.cd))return -1;
 x.config=c;x.authorized=authorized;x.ctx=ctx;
 int a=snprintf(x.si,sizeof x.si,"%s/si.sock",c->si_dir);
 int b=snprintf(x.cprx,sizeof x.cprx,"%s/cprx.sock",c->cprx_dir);
 if(a<1||b<1||(size_t)a>=sizeof ((struct sockaddr_un*)0)->sun_path||
 (size_t)b>=sizeof ((struct sockaddr_un*)0)->sun_path||(size_t)a>=sizeof x.si||(size_t)b>=sizeof x.cprx||
 !socket_mode(x.si,c->uid,c->gid,&x.ss,0))return -1;
 if(env)for(;env[count];count++){
  if(count>=118||!strncmp(env[count],"MHI2Q_CP_SI_CONTROL=",20)||
   !strncmp(env[count],"MHI2Q_CP_SI_SOCKET=",19)||
   !strncmp(env[count],"MHI2Q_CP_SI_UID=",16)||!strncmp(env[count],"MHI2Q_CP_SI_GID=",16)||
   !strncmp(env[count],"MHI2Q_CP_CPRX_SOCKET=",21)||
   !strncmp(env[count],"MHI2Q_CP_CPRX_UID=",18)||!strncmp(env[count],"MHI2Q_CP_CPRX_GID=",18))return -1;
  child[count]=env[count];
 }
 (void)snprintf(vars[0],sizeof vars[0],"MHI2Q_CP_SI_CONTROL=%s",x.si);
 (void)snprintf(vars[1],sizeof vars[1],"MHI2Q_CP_SI_SOCKET=%s",x.si);
 (void)snprintf(vars[2],sizeof vars[2],"MHI2Q_CP_SI_UID=%lu",(unsigned long)c->uid);
 (void)snprintf(vars[3],sizeof vars[3],"MHI2Q_CP_SI_GID=%lu",(unsigned long)c->gid);
 (void)snprintf(vars[4],sizeof vars[4],"MHI2Q_CP_CPRX_SOCKET=%s",x.cprx);
 (void)snprintf(vars[5],sizeof vars[5],"MHI2Q_CP_CPRX_UID=%lu",(unsigned long)c->uid);
 (void)snprintf(vars[6],sizeof vars[6],"MHI2Q_CP_CPRX_GID=%lu",(unsigned long)c->gid);
 for(unsigned i=0;i<7;i++)child[count++]=vars[i];
 child[count]=0;
 /* Preserve the exact endpoint identity across the asynchronous startup
  * polling phase. Copy paths, not the caller's stack-backed config. The
  * original verifier and its context must remain live until publication. */
 int rc=mu_wcp_start_begin(s,n,q,path,child,identity,ic,ack,ac,private_auth,&x);
 if(rc==0){
  MuWcpPrivateLease*l=&s->private_lease;
  memset(l,0,sizeof *l);
  strcpy(l->si_dir,c->si_dir);strcpy(l->cprx_dir,c->cprx_dir);
  strcpy(l->si,x.si);strcpy(l->cprx,x.cprx);
  l->sd=x.sd;l->cd=x.cd;l->ss=x.ss;l->uid=c->uid;l->gid=c->gid;
  l->ctx=c->ctx;l->verified=c->verified;l->configured=1;
 }
 return rc;
}
