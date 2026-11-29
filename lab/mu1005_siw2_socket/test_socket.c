/* Actual AF_UNIX + actual LuKa diagnostic client; OEM ops are fixture. */
#include "siw2_socket.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <errno.h>
typedef struct {int auth,adds,restored;struct si_native_status state;} F;
extern int mu1005_local_connect(const char*,uint32_t,uint32_t,unsigned);
static int restored(void*v){return ((F*)v)->restored;}
static int owner(void*v){return ((F*)v)->auth;}
static int socket_peer(void*v,int fd){return ((F*)v)->auth&&fd>=0;}
static int peer(void*v,int fd,const struct si_request*r){return socket_peer(v,fd)&&!strcmp(r->phone_key,"bt:01:02:03:04:05:06");}
static int snap(void*v,struct si_native_status*s){*s=((F*)v)->state;return 1;}
static int upsert(void*v,uint32_t*id,const char*k,const char*n){F*f=v;assert(*k&&*n);++f->adds;*id=100;return SI_OK;}
static int remove_id(void*v,uint32_t i){(void)v;(void)i;return SI_OK;}
static int activate(void*v,uint32_t i,uint32_t a){(void)v;(void)i;(void)a;return SI_DENIED;}
static int alive(void*v,uint32_t p){(void)v;(void)p;return 0;}
static int child(void*v,uint32_t a,uint32_t s,uint32_t c){(void)v;(void)a;(void)s;(void)c;return SI_DENIED;}
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*1000+(unsigned)t.tv_nsec/1000000;}
static void pump(MuSiw2Socket*s){assert(!mu_siw2_socket_tick(s,now()));usleep(1000);}
static int connect_to(const struct sockaddr_un*a){int fd=socket(AF_UNIX,SOCK_STREAM,0);assert(fd>=0&&!connect(fd,(const struct sockaddr*)a,sizeof *a));return fd;}
static void run_client(MuSiw2Socket*s,const char*bin,const char*path,const char*op,const char*req,const char*epoch){
 pid_t p=fork();assert(p>=0);
 if(!p){execl(bin,bin,op,req,epoch,"7","3","0","bt:01:02:03:04:05:06","iPhone",path,(char*)0);_exit(127);}
 int status=0;uint64_t limit=now()+5000;
 for(;;){pid_t w=waitpid(p,&status,WNOHANG);if(w==p)break;assert(w==0&&now()<limit);pump(s);}
 assert(WIFEXITED(status)&&WEXITSTATUS(status)==0);
 for(unsigned i=0;i<10&&s->client>=0;i++)pump(s);
 assert(s->client<0);
}
int main(int argc,char**argv){
 assert(argc==2);F f={.auth=1,.state={.app=-1}};
 MuSiw2Binding b={&f,owner,peer,{snap,upsert,remove_id,activate,remove_id,alive,child}};
 assert(!mu_siw2_bind(&b,5));MuSiw2SocketProof proof={&f,owner,socket_peer};
 MuSiw2Socket s;mu_siw2_socket_init(&s);
 char dir[]="/tmp/mu-siw2-XXXXXX";assert(mkdtemp(dir));
 struct sockaddr_un a={0};a.sun_family=AF_UNIX;assert(snprintf(a.sun_path,sizeof a.sun_path,"%s/si.sock",dir)>0);
 assert(!chmod(dir,0755));
 assert(mu_siw2_socket_open(&s,dir,geteuid(),getegid(),&proof)==-1);
 assert(!chmod(dir,0700));
 assert(!mu_siw2_socket_open(&s,dir,geteuid(),getegid(),&proof));
 MuSiw2Socket other;mu_siw2_socket_init(&other);
 assert(mu_siw2_socket_open(&other,dir,geteuid(),getegid(),&proof)==-1);
 assert(mu1005_local_connect(a.sun_path,(uint32_t)geteuid()+1u,getegid(),1000)<0);
 int exact=mu1005_local_connect(a.sun_path,geteuid(),getegid(),1000);
 assert(exact>=0);close(exact);pump(&s);assert(s.client<0);
 run_client(&s,argv[1],a.sun_path,"1","1","0");
 run_client(&s,argv[1],a.sun_path,"3","2","5");assert(f.adds==1);
 run_client(&s,argv[1],a.sun_path,"3","2","5");assert(f.adds==1);
 unsigned char frame[SI_WIRE_SIZE+1]={0};memcpy(frame,"SIW2",4);frame[4]=2;frame[5]=3;
 si_cs_put(frame+8,SI_WIRE_SIZE);si_cs_put(frame+12,3);si_cs_put(frame+16,5);si_cs_put(frame+24,7);si_cs_put(frame+28,3);
 strcpy((char*)frame+32,"bt:01:02:03:04:05:06");strcpy((char*)frame+64,"iPhone");
 int fd=connect_to(&a);assert(write(fd,frame,17)==17);pump(&s);assert(f.adds==1&&s.received==17);
 assert(write(fd,frame+17,SI_WIRE_SIZE-17)==SI_WIRE_SIZE-17);pump(&s);assert(f.adds==2);
 unsigned char reply[SI_WIRE_SIZE];size_t got=0;
 while(got<sizeof reply){ssize_t n=read(fd,reply+got,sizeof reply-got);assert(n>0);got+=(size_t)n;}
 assert(!memcmp(reply,"SIR2",4)&&reply[32]==SI_OK);close(fd);pump(&s);
 fd=connect_to(&a);assert(write(fd,frame,sizeof frame)==sizeof frame);pump(&s);assert(s.client<0&&f.adds==2);close(fd);
 fd=connect_to(&a);assert(write(fd,frame,1)==1);pump(&s);assert(s.client>=0);
 assert(!mu_siw2_socket_tick(&s,s.deadline));assert(s.client<0&&f.adds==2);close(fd);
 assert(!mu_siw2_socket_close(&s));
 assert(mu_siw2_socket_release(&s,restored)==-1&&!access(a.sun_path,F_OK));
 assert(mu_siw2_socket_open(&other,dir,geteuid(),getegid(),&proof)==-1);
 f.restored=1;assert(!mu_siw2_socket_release(&s,restored)&&access(a.sun_path,F_OK)<0);
 assert(!mu_siw2_socket_open(&other,dir,geteuid(),getegid(),&proof));
 assert(!mu_siw2_socket_close(&other));
 /* A substituted pathname is never removed. Keep original inode alive
  * via rename so an inode cannot be immediately recycled in this test. */
 char moved[128];assert(snprintf(moved,sizeof moved,"%s/old.sock",dir)>0);
 assert(!rename(a.sun_path,moved));int file=open(a.sun_path,O_CREAT|O_EXCL|O_WRONLY,0600);
 assert(file>=0);close(file);
 assert(mu_siw2_socket_release(&other,restored)==-1&&!access(a.sun_path,F_OK));
 assert(!unlink(a.sun_path)&&!rename(moved,a.sun_path));
 assert(!mu_siw2_socket_release(&other,restored)&&!rmdir(dir));
 puts("R105346_PRIVATE_SI_ENDPOINT_ACTUAL_DONOR_CONNECT_AND_RESTORE_PASS");
 puts("R105332_REAL_UNIX_UPSTREAM_CLIENT_AND_FRAGMENTED_FRAME_PASS_NO_OEM");
 return 0;
}
