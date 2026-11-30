/* Host-only policy fixtures, not real Apple pairing. */
#include "usb_pair_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct {uint32_t gen;int idle,saved,ended,owner,paired,opens,swap_on_idle;} F;
static int snap(void*v,uint32_t*g){F*f=v;*g=f->gen;return 1;}
static unsigned take(void*v){(void)v;return 0;}
static int owner(void*v,uint32_t g){F*f=v;return f->gen==g&&f->owner;}
static int pair(void*v,uint32_t g){F*f=v;return f->gen==g&&f->paired;}
static int idle(void*v){F*f=v;if(f->swap_on_idle){f->gen++;f->swap_on_idle=0;}return f->idle;}
static int link(void*v,uint32_t g){(void)v;(void)g;return 0;}
static int sdp(void*v,uint32_t g){return pair(v,g);}
static int open_it(void*v,uint32_t g){F*f=v;assert(pair(v,g));f->opens++;return CP_WCP_OPEN_PENDING;}
static int cancel(void*v,uint32_t g){return owner(v,g);}
static int released(void*v,uint32_t g){return owner(v,g);}
static int saved(void*v,uint64_t c,uint32_t g){F*f=v;return c==1&&f->gen==g?f->saved:0;}
static int ended(void*v,uint64_t c,uint32_t g){F*f=v;return c==1&&f->gen==g?f->ended:0;}
int main(int argc,char**argv){
 assert(argc==2);int mode=atoi(argv[1]);assert(mode>=1&&mode<=7);
 F f={7,0,1,1,1,1,0,0};MuPairedStart s;MuUsbPairHandoff h={0};
 struct cp_wcp_bt_ops o={&f,owner,pair,idle,link,sdp,open_it,cancel};
 assert(mu_paired_start_init(&s,&o,snap,take,released)==CP_WCP_OK);
 if(mode==2||mode==3){
  f.saved=mode==2?0:-1;
  assert(mu_usb_pair_arm(&h,&s,1,saved)==CP_WCP_DENIED);
  assert(!h.armed&&!f.opens);return 0;
 }
 assert(mu_usb_pair_arm(&h,&s,1,saved)==CP_WCP_OK);
 assert(mu_usb_pair_finish(&h,&s,100,saved,ended)==CP_WCP_WAIT&&!f.opens);
 f.idle=1;
 if(mode==7){f.swap_on_idle=1;assert(mu_usb_pair_finish(&h,&s,100,saved,ended)==CP_WCP_DENIED&&!h.armed&&!f.opens);assert(f.gen==8);return 0;}
 if(mode==4){f.gen=8;assert(mu_usb_pair_finish(&h,&s,100,saved,ended)==CP_WCP_DENIED&&!h.armed&&!f.opens);return 0;}
 if(mode==5){f.saved=0;assert(mu_usb_pair_finish(&h,&s,100,saved,ended)==CP_WCP_DENIED&&!h.armed&&!f.opens);return 0;}
 if(mode==6){f.ended=0;assert(mu_usb_pair_finish(&h,&s,100,saved,ended)==CP_WCP_DENIED&&h.armed&&!f.opens);f.ended=1;}
 assert(mu_usb_pair_finish(&h,&s,100,saved,ended)==CP_WCP_OK&&!h.armed&&!f.opens);
 assert(mu_usb_pair_arm(&h,&s,1,saved)==CP_WCP_STALE);
 assert(mu_paired_start_tick(&s,4100)==CP_WCP_WAIT&&f.opens==1);
 assert(s.bt.state==CP_WCP_OPENING);
 puts("R491_USB_PAIR_HANDOFF_PASS_FIXTURE_ONLY");return 0;
}
