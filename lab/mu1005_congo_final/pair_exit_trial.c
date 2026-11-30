/* Execute the untouched upstream daemons in a disposable QNX guest.
 * No physical devices, no phone, no MFi substitution, no car installation. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <spawn.h>
#include <time.h>
#include <signal.h>
#ifndef DONOR_NAME
#error missing original daemon name
#endif
#ifndef DONOR_PORT
#error missing original daemon port
#endif
/* Only capture fixed donor diagnostics in the isolated guest. No phone or
 * MFi device is emulated. Never copy a vehicle's pairing database. */
static void diagnostics(void){
 const char*files[]={"/tmp/wcpd.log","/tmp/wcppaird.log",NULL};
 for(unsigned i=0;files[i];i++){
  FILE*f=fopen(files[i],"r");
  if(!f){printf("DONOR_LOG_UNAVAILABLE %s errno=%d\n",files[i],errno);continue;}
  printf("DONOR_LOG_BEGIN %s\n",files[i]);
  char buf[256];unsigned total=0;
  while(total<16384&&fgets(buf,sizeof buf,f)){fputs(buf,stdout);total+=strlen(buf);}
  printf("\nDONOR_LOG_END %s\n",files[i]);fclose(f);
 }
}
/* Only disposable guest: exact direct child, no vehicle context. */
static int port_open(void){
 int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return -1;
 struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;
 a.sin_port=htons(DONOR_PORT);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 int r=connect(fd,(struct sockaddr*)&a,sizeof a),err=errno;close(fd);
 return r==0?1:(err==ECONNREFUSED?0:-1);
}
static int check_exit(pid_t child){
 int status=0;
 if(waitpid(child,&status,WNOHANG)!=0)return 6;
 if(kill(child,SIGTERM))return 7;
 for(int i=0;i<40;i++){
  pid_t r=waitpid(child,&status,WNOHANG);
  if(r==child){
   printf("PAIR_EXIT_STATUS exited=%d code=%d signaled=%d signal=%d\\n",WIFEXITED(status),WIFEXITED(status)?WEXITSTATUS(status):-1,WIFSIGNALED(status),WIFSIGNALED(status)?WTERMSIG(status):0);
   if(!(WIFEXITED(status)&&WEXITSTATUS(status)==0)&&!(WIFSIGNALED(status)&&WTERMSIG(status)==SIGTERM))return 8;
   if(port_open()!=0)return 9;
   puts("PAIR_EXIT_REAPED_PORT_RELEASED");return 0;
  }
  if(r<0)return 10;
  struct timespec t={0,100000000L};nanosleep(&t,NULL);
 }
 puts("PAIR_EXIT_TIMEOUT");return 11;
}
int main(void){
 const char *name=DONOR_NAME;
 char path[96];char *av[2];int map[]={0,1,2};
 char *env[]={"PATH=/proc/boot","LD_LIBRARY_PATH=/proc/boot",
 "WCP_START=0","WCP_GATE=/tmp/wcp_go",
 "WCP_PAIRDIR=/tmp","WCP_NVAIRPLAY=/proc/boot/libairplay.so",NULL};
 setvbuf(stdout,NULL,_IONBF,0);
 if(access("/dev/i2c8",F_OK)==0||access("/dev/sdio0",F_OK)==0||
    access("/eso/bin/apps/btstack",F_OK)==0)return 9;
 if(chdir("/proc/boot")){printf("DONOR_CWD_FAILED errno=%d\n",errno);return 8;}
 int test=open("/tmp/r400-write-probe",O_WRONLY|O_CREAT|O_EXCL,0600);
 if(test<0){printf("DONOR_TMP_NOT_WRITABLE errno=%d\n",errno);return 8;}
 close(test);unlink("/tmp/r400-write-probe");
 printf("DONOR_TMP_WRITABLE DEBUG_MARKER=%d\n",access("/mnt/ota/app/debug_wificp",F_OK)==0);
 if(snprintf(path,sizeof path,"/proc/boot/%s",name)>=(int)sizeof path)return 9;
 av[0]=path;av[1]=NULL;
 printf("ORIGINAL_DAEMON_START %s\n",name);
 pid_t pid=spawn(path,3,map,NULL,av,env);
 if(pid<=0){printf("ORIGINAL_DAEMON_SPAWN_FAILED %s errno=%d\n",name,errno);return 2;}
 for(int i=0;i<20;i++){
  int status=0;pid_t r=waitpid(pid,&status,WNOHANG);
  if(r==pid){printf("ORIGINAL_DAEMON_EXIT %s status=%d\n",name,status);diagnostics();return 3;}
  if(r<0){printf("ORIGINAL_DAEMON_WAIT_FAILED %s errno=%d\n",name,errno);diagnostics();return 4;}
  int fd=socket(AF_INET,SOCK_STREAM,0);
  if(fd>=0){
   struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;
   a.sin_port=htons(DONOR_PORT);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
   int ready=connect(fd,(struct sockaddr*)&a,sizeof a)==0;close(fd);
   if(ready){
    /* No protocol data sent. Only the original listener was observed.
     * Guest lifetime bounds the child; no vehicle cleanup is involved. */
    printf("ORIGINAL_DAEMON_LOOPBACK_LISTEN %s %d NO_PHONE_NO_MFI\n",name,DONOR_PORT);
    diagnostics();return check_exit(pid);
   }
  }
  struct timespec t={0,250000000L};nanosleep(&t,NULL);
 }
 printf("ORIGINAL_DAEMON_ALIVE_BUT_NO_LISTENER %s\n",name);diagnostics();return 5;
}
