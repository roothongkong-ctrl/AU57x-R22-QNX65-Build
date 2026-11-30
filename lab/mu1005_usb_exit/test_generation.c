/* Regression for actual paired-start USB watcher, simulated OEM inputs only. */
#define _POSIX_C_SOURCE 200809L
#include "usb_exit_watch.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
typedef struct { uint32_t gen; int wired,change,opens; } F;
static int snap(void*v,uint32_t*g){*g=((F*)v)->gen;return 1;}
static unsigned take(void*v){(void)v;return 0;}
static int owner(void*v,uint32_t g){return ((F*)v)->gen==g;}
static int idle(void*v){return ((F*)v)->wired;}
static int link_ready(void*v,uint32_t g){(void)v;(void)g;return 0;}
static int open_it(void*v,uint32_t g){assert(owner(v,g));((F*)v)->opens++;return 1;}
static int released(void*v,uint32_t g){(void)v;(void)g;return 1;}
static int usb(void*v,pid_t p,uint64_t c,uint32_t g){(void)p;return c==1&&owner(v,g);}
static int verify(void*v,uint64_t c,uint32_t g){
 F*f=v;if(c!=1||!f->wired||f->gen!=g)return 0;
 if(f->change){f->gen++;f->change=0;}
 return 1;
}
int main(void){
 F f={.gen=7};MuPairedStart s;MuUsbExitWatch w={0};
 struct cp_wcp_bt_ops o={&f,owner,owner,idle,link_ready,owner,open_it,released};
 assert(mu_paired_start_init(&s,&o,snap,take,released)==CP_WCP_OK);
 int fd[2];assert(pipe(fd)==0);pid_t p=fork();assert(p>=0);
 if(!p){char b;close(fd[1]);(void)read(fd[0],&b,1);_exit(0);}
 close(fd[0]);assert(mu_usb_exit_arm(&w,&s,p,1,usb)==CP_WCP_OK);
 close(fd[1]);assert(waitpid(p,0,0)==p);
 f.wired=1;f.change=1;
 assert(mu_usb_exit_tick(&w,&s,100,verify)==CP_WCP_DENIED);
 assert(s.bt.generation==0&&s.last_usb_cycle==0&&f.opens==0);
 puts("R547_USB_PEER_CHANGE_DENIED");
}
