/* Receiver-start-only, stationary vehicle experiment. No OEM hook or MFi calls.
 * Based on R448 actual guest observation. Third-party runtime side effects
 * have NOT been validated on this vehicle. Keep all phones disconnected. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <spawn.h>
#include <signal.h>
#include <sys/wait.h>
#include "sha256.h"
#define RAM "/ramdisk/r450-receiver"
#define SCOPE "/ramdisk/.v75-native-00000000000000000000000000000450"
#define SD "/net/mmx/fs/sda0/mod/r450/"
#define BT_HASH "51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566"
#define RX_HASH "f195665b0e9fb8a592618e64b7201ddfc536a9b082c6dd35db214b99d5e01de1"
#define MAP_HASH "b40e381e0d8b9c56b55b797570fcafe8861b2f026b3125feb9efeceeadfa1fa7"
static int checked_copy(const char *src,const char *dst,const char *want){
 sha256_ctx sha;unsigned char buf[8192],digest[32];char hex[65];const char tab[]="0123456789abcdef";
 struct stat st;int in=open(src,O_RDONLY),out=-1,ok=0;ssize_t n;
 if(in<0)return 0;
 if(fstat(in,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>64*1024*1024)goto done;
 if(dst){out=open(dst,O_WRONLY|O_CREAT|O_EXCL,0700);if(out<0)goto done;}
 sha256_init(&sha);
 while((n=read(in,buf,sizeof buf))!=0){
  if(n<0){if(errno==EINTR)continue;goto done;}
  sha256_update(&sha,buf,(size_t)n);
  if(out>=0){ssize_t off=0;while(off<n){ssize_t k=write(out,buf+off,(size_t)(n-off));if(k<0&&errno==EINTR)continue;if(k<=0)goto done;off+=k;}}
 }
 sha256_final(&sha,digest);
 for(unsigned i=0;i<32;i++){hex[2*i]=tab[digest[i]>>4];hex[2*i+1]=tab[digest[i]&15];}hex[64]=0;
 ok=strcmp(hex,want)==0;
 done:
 if(out>=0&&close(out))ok=0;
 close(in);
 if(!ok&&out>=0)unlink(dst);
 return ok;
}
static int port_free(int kind,unsigned port){
 int fd=socket(AF_INET,kind,0);struct sockaddr_in a;int ok;
 if(fd<0)return 0;
 memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_ANY);a.sin_port=htons((uint16_t)port);
 ok=bind(fd,(struct sockaddr*)&a,sizeof a)==0;
 close(fd);return ok;
}
static volatile sig_atomic_t stop_requested;
static void stop_signal(int sig){(void)sig;stop_requested=1;}
/* Only signal the direct, unreaped child. No PID/name search or OEM process stop. */
static int poll_child(pid_t child,int *status){
 pid_t p;do{p=waitpid(child,status,WNOHANG);}while(p<0&&errno==EINTR);
 return p==child?1:p==0?0:-1;
}
static int finish_child(pid_t child,int *status){
 int p=poll_child(child,status);if(p!=0)return p==1;
 if(kill(child,SIGTERM)&&errno!=ESRCH)return 0;
 for(int i=0;i<5;i++){p=poll_child(child,status);if(p!=0)return p==1;sleep(1);}
 p=poll_child(child,status);if(p!=0)return p==1;
 puts("R450_CHILD_TERM_TIMEOUT_KILL_OWN_CHILD_ONLY");
 if(kill(child,SIGKILL)&&errno!=ESRCH)return 0;
 for(int i=0;i<5;i++){p=poll_child(child,status);if(p!=0)return p==1;sleep(1);}
 return 0;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 umask(077);
 puts("R450 RECEIVER ONLY / NO PHONE / NO MFI / NO INSTALL");
 if(!checked_copy("/eso/bin/apps/btstack",NULL,BT_HASH)||access("/dev/i2c8",F_OK)){
  puts("R450_STOP_NOT_PINNED_MU1005_MMX");return 2;
 }
 puts("R450_OEM_BT_IMAGE_MATCH");
 if(!port_free(SOCK_STREAM,15000)||!port_free(SOCK_DGRAM,7102)||!port_free(SOCK_DGRAM,7104)){
  puts("R450_STOP_PORT_BUSY_OR_UNAVAILABLE");return 3;
 }
 if(mkdir(RAM,0700)||mkdir(RAM "/data",0700)||mkdir(SCOPE,0700)){
  puts("R450_STOP_RAM_DIR_EXISTS_OR_UNAVAILABLE_REBOOT_BEFORE_RETRY");return 4;
 }
 if(!checked_copy(SD "wcp_receiver",RAM "/wcp_receiver",RX_HASH)||
    !checked_copy(SD "libomonob-wireless-maps.so",RAM "/libomonob-wireless-maps.so",MAP_HASH)){
  puts("R450_STOP_PAYLOAD_HASH_OR_COPY_FAILED");return 5;
 }
 puts("R450_PAYLOAD_MATCH");
 int log=open(RAM "/private.log",O_RDWR|O_CREAT|O_EXCL,0600);
 int input=open("/dev/null",O_RDONLY);
 if(log<0||input<0){puts("R450_STOP_LOG_FAILED");return 6;}
 struct sigaction sa;memset(&sa,0,sizeof sa);sa.sa_handler=stop_signal;sigemptyset(&sa.sa_mask);
 if(sigaction(SIGINT,&sa,NULL)||sigaction(SIGTERM,&sa,NULL)||sigaction(SIGHUP,&sa,NULL)){
  puts("R450_STOP_SIGNAL_SETUP_FAILED");return 6;
 }
 char exe[]=RAM "/wcp_receiver";
 char *av[]={exe,NULL};
 char *env[]={"PATH=/proc/boot:/bin:/usr/bin","LD_LIBRARY_PATH=/proc/boot",
 "LD_PRELOAD=" RAM "/libomonob-wireless-maps.so","V75_WCP_NATIVE=1",
 "V75_WCP_CARD=791","V75_WCP_SCOPE=" SCOPE,"WCP_DATA=" RAM "/data",
 "WCP_PORT=15000","WCP_VIDEO=0",NULL};
 int map[]={input,log,log};
 pid_t child=spawn(exe,3,map,NULL,av,env);close(input);close(log);
 if(child<=0){printf("R450_SPAWN_FAILED errno=%d\n",errno);return 7;}
 puts("R450_RECEIVER_STARTED");
 int status=0,early=0,alive=0,stopped=0;
 for(int i=0;i<8&&!stop_requested;i++){
  int p=poll_child(child,&status);if(p!=0){early=1;stopped=p==1;break;}sleep(1);
 }
 if(!early){
  int p=poll_child(child,&status);
  if(p==0){alive=!stop_requested;stopped=finish_child(child,&status);}
  else{early=1;stopped=p==1;}
 }
 if(stopped)puts("R450_CHILD_REAPED");else puts("R450_STOP_UNCONFIRMED_REBOOT");
 if(alive)puts("R450_ALIVE_8_SECONDS");
 if(early)printf("R450_EARLY_EXIT status=%d\n",status);
 /* Only allowlisted observations leave RAM, not raw logs, phone IDs or keys. */
 int server=0,listen=0,mdns_fail=0,write_fail=0;
 FILE *fp=fopen(RAM "/private.log","r");char line[2048];
 if(fp){while(fgets(line,sizeof line,fp)){
  if(strstr(line,"AirPlay servers started"))server=1;
  if(strstr(line,"TCP 15000"))listen=1;
  if(strstr(line,"errno=249"))mdns_fail=1;
  if(strstr(line,"kWriteErr"))write_fail=1;
 }fclose(fp);}
 if(stopped)unlink(RAM "/private.log");
 struct stat st;int key=lstat(RAM "/data/pk.txt",&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0;
 printf("R450 AIRPLAY=%d TCP15000=%d KEY=%d MDNS249=%d WRITE_ERROR=%d\n",server,listen,key,mdns_fail,write_fail);
 if(alive&&stopped&&server&&listen&&key&&!write_fail){
  puts("R450_RECEIVER_START_PASS_NO_PHONE_NO_MFI");return 0;
 }
 puts("R450_RECEIVER_START_NOT_CONFIRMED");return 8;
}
