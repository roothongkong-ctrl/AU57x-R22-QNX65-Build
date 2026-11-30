/* Disposable guest only. No actual MFi or Bluetooth hardware access. */
#include <process.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdio.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <string.h>
#include "profile.h"
static int exact(const char *path){
 unsigned char b[4096];uint32_t h=2166136261u;unsigned long size=0;
 int fd=open(path,O_RDONLY);if(fd<0)return 0;ssize_t n;
 while((n=read(fd,b,sizeof b))>0){size+=(unsigned long)n;for(ssize_t i=0;i<n;i++)h=(h^b[i])*16777619u;}
 close(fd);return n==0&&size==PROGRAM_SIZE&&h==PROGRAM_FNV;
}
struct descriptor {const char *name;uint32_t version;uint32_t reserved[6];void *transport;};
static void private_log(void){
 int fd=open("/dev/shmem/r468-iap2.log",O_RDONLY);
 if(fd<0){printf("R469_STOCK_LOG_UNAVAILABLE errno=%d\n",errno);return;}
 char b[4096];size_t total=0;ssize_t n;
 puts("R469_PRIVATE_LOG_BEGIN");
 while(total<16384 && (n=read(fd,b,sizeof b))>0){
  if(total+(size_t)n>16384)n=(ssize_t)(16384-total);
  fwrite(b,1,(size_t)n,stdout);total+=(size_t)n;
 }
 close(fd);printf("\nR469_PRIVATE_LOG_END bytes=%u\n",(unsigned)total);
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);alarm(55);
 if(!exact("/proc/boot/mm-ipod"))return 2;
 if(access("/dev/slog",F_OK)==0)puts("R469_LOG_SERVICE_READY");else puts("R469_LOG_SERVICE_ABSENT");
 puts("R469_STOCK_BYTES_OK");
 void *h=dlopen("/proc/boot/upstream.so",RTLD_NOW|RTLD_LOCAL);
 if(!h){puts("R469_UPSTREAM_DLOPEN_BLOCKED");return 3;}
 struct descriptor *d=(struct descriptor*)dlsym(h,"ipod_module");
 if(!d||d->version!=0x200||!d->transport||!d->name||strcmp(d->name,"transport_btstream"))return 4;
 puts("R469_UPSTREAM_DLOPEN_DESCRIPTOR_OK");dlclose(h);
 int f=open("/dev/shmem/r468-stream",O_CREAT|O_EXCL|O_RDWR,0600);
 if(f<0){printf("R469_FIXTURE_OPEN_FAILED errno=%d\n",errno);return 5;}close(f);
 char *args[]={"mm-ipod","-d","iap2,config=/etc/mm/iap2.cfg,probe,ppsdir=/ramdisk/pps/iap2","-a","i2c,addr=0x11,path=/dev/i2c8,speed=50000","-t","btstream,path=/dev/shmem/r468-stream,linkparams=000000000000000000000000","-l","/dev/shmem/r468-iap2.log","-vvvvvv",NULL};
 int pid=spawnv(P_NOWAIT,"/proc/boot/mm-ipod",args);
 if(pid<0){printf("R469_STOCK_SPAWN_BLOCKED errno=%d\n",errno);return 6;}
 printf("R469_STOCK_SPAWN pid=%d\n",pid);
 int status=0,reaped=0;
 for(unsigned i=0;i<12;i++){
  pid_t r=waitpid(pid,&status,WNOHANG);
  if(r==pid){reaped=1;break;}
  if(r<0&&errno!=EINTR)return 7;
  sleep(1);
 }
 if(!reaped){kill(pid,SIGTERM);sleep(1);pid_t r=waitpid(pid,&status,WNOHANG);if(r==0){kill(pid,SIGKILL);do{r=waitpid(pid,&status,0);}while(r<0&&errno==EINTR);}if(r!=pid)return 8;}
 printf("R469_STOCK_CHILD_EXIT code=%d signal=%d\n",WIFEXITED(status)?WEXITSTATUS(status):-1,WIFSIGNALED(status)?WTERMSIG(status):0);
 /* A zero exit can be daemonization; observe the node for a bounded window. */
 int seen=0;
 for(unsigned i=0;i<8;i++){if(access("/dev/ipod0",F_OK)==0)seen=1;sleep(1);}
 puts(seen?"R469_DEVICE_NODE_OBSERVED":"R469_DEVICE_NODE_NOT_OBSERVED");
 private_log();
 /* The guest is discarded; do not kill any detached original processes by name. */
 unlink("/dev/shmem/r468-stream");
 puts("R469_DIAGNOSTIC_COMPLETE");alarm(0);return 0;
}
