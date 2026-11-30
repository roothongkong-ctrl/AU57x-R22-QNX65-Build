/* Isolated callback interruption cases. No OEM hardware or auth emulation. */
#include "cp_wcp_autoconnect.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
struct fixture {int owner,paired,idle,mode,opens,cancels;};
static int own(void*p,uint32_t g){return g==7&&((struct fixture*)p)->owner;}
static int pair(void*p,uint32_t g){return g==7&&((struct fixture*)p)->paired;}
static int idle(void*p){return ((struct fixture*)p)->idle;}
static int link(void*p,uint32_t g){struct fixture*f=p;assert(g==7);if(f->mode==1){f->idle=0;return 1;}return 0;}
static int sdp(void*p,uint32_t g){struct fixture*f=p;assert(g==7);if(f->mode==2)f->owner=0;if(f->mode==3)f->paired=0;return 1;}
static int open_native(void*p,uint32_t g){struct fixture*f=p;assert(g==7);f->opens++;if(f->mode==4)f->idle=0;if(f->mode==5)f->owner=0;return f->mode==6?99:CP_WCP_OPEN_PENDING;}
static int cancel(void*p,uint32_t g){struct fixture*f=p;assert(g==7&&f->owner);f->cancels++;return 1;}
int main(int argc,char**argv){
 assert(argc==2&&strlen(argv[1])==1&&argv[1][0]>='1'&&argv[1][0]<='6');
 int mode=argv[1][0]-'0';
 struct fixture f={1,1,1,mode,0,0};
 struct cp_wcp_bt_ops o={&f,own,pair,idle,link,sdp,open_native,cancel};
 struct cp_wcp_autoconnect s;
 assert(cp_wcp_bt_init(&s,&o)==CP_WCP_OK);
 assert(cp_wcp_bt_acl_up(&s,7,0)==CP_WCP_OK);
 int rc=cp_wcp_bt_tick(&s,7,4000);
 if(mode<=3){
  assert(rc==CP_WCP_DENIED&&s.state==CP_WCP_BLOCKED&&!f.opens&&!f.cancels&&!s.requested);
 }else if(mode==4){
  assert(rc==CP_WCP_DENIED&&s.state==CP_WCP_BLOCKED&&f.opens==1&&f.cancels==1&&!s.requested);
 }else{
  assert(rc==(mode==5?CP_WCP_DENIED:CP_WCP_WAIT)&&s.state==CP_WCP_RESTORE_PENDING&&s.requested&&f.opens==1&&!f.cancels);
  if(mode==5){assert(cp_wcp_bt_restore_tick(&s,7)==CP_WCP_WAIT&&!f.cancels);f.owner=1;}
  assert(cp_wcp_bt_acl_up(&s,8,4001)==CP_WCP_DENIED);
  assert(cp_wcp_bt_restore_tick(&s,7)==CP_WCP_OK&&f.cancels==1&&!s.requested&&s.state==CP_WCP_BLOCKED);
 }
 printf("R487_CALLBACK_BOUNDARY_PASS mode=%d TEST_ONLY\n",mode);
 return 0;
}
