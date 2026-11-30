/* Disposable QNX guest only. Exact original executable, no MFi substitute. */
#include <process.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <fcntl.h>
#include "profile.h"
#include "vdev.h"
#include <devctl.h>
static int exact(void){
 unsigned char b[4096];uint32_t h=2166136261u;unsigned long size=0;
 int f=open("/proc/boot/mm-ipod",O_RDONLY);if(f<0)return 0;
 ssize_t n;while((n=read(f,b,sizeof b))>0){size+=(unsigned long)n;for(ssize_t i=0;i<n;i++)h=(h^b[i])*16777619u;}
 close(f);return n==0&&size==PROGRAM_SIZE&&h==PROGRAM_FNV;
}
static void stop(pid_t*p){
 if(*p<=0)return;
 int st;pid_t r=waitpid(*p,&st,WNOHANG);
 if(r==0){kill(*p,SIGKILL);do{r=waitpid(*p,&st,0);}while(r<0&&errno==EINTR);}
 *p=0;
}
static void check(pid_t*p,const char*name){
 if(*p<=0)return;
 int st;pid_t r=waitpid(*p,&st,WNOHANG);
 if(r==*p){printf("R475_CHILD_EXIT %s code=%d signal=%d\n",name,WIFEXITED(st)?WEXITSTATUS(st):-1,WIFSIGNALED(st)?WTERMSIG(st):0);*p=0;}
}
static void log_stock(void){
 int f=open("/dev/shmem/r475-iap2.log",O_RDONLY);if(f<0)return;
 char b[2048];ssize_t n;size_t total=0;
 puts("R475_PRIVATE_LOG_BEGIN");
 while(total<16384&&(n=read(f,b,sizeof b))>0){if(total+(size_t)n>16384)n=(ssize_t)(16384-total);fwrite(b,1,(size_t)n,stdout);total+=(size_t)n;}
 close(f);printf("\nR475_PRIVATE_LOG_END bytes=%u\n",(unsigned)total);
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 if(!exact()||access("/dev/i2c8",F_OK)==0||access("/eso/bin/apps/btstack",F_OK)==0)return 2;
 puts("R475_EXACT_ORIGINAL_BYTES_OK");
 if(setenv("MHI2Q_PHONE_QEMU_AUTH_FIRST","1",1)||setenv("MHI2Q_PHONE_QEMU_HOLD_MEDIA","1",1))return 3;
 pid_t v=spawnl(P_NOWAIT,"/proc/boot/r482-vdev","r482-vdev","--server",(char*)NULL);
 if(v<=0){printf("R485_JOINT_DEVICE_SPAWN_FAILED errno=%d\n",errno);return 6;}
 int fd=-1;
 for(unsigned i=0;i<40;i++){fd=open(R482_PATH,O_RDWR);if(fd>=0)break;usleep(100000);}
 if(fd<0){stop(&v);return 7;}
 int vr=devctl(fd,R482_PING,NULL,0,NULL);close(fd);
 if(vr!=EOK){stop(&v);return 8;}
 puts("R482_OEM_WINDOW_BEGIN");
 pid_t b=spawnl(P_NOWAIT,"/proc/boot/r475-bridge","r475-bridge",(char*)NULL),p=0,s=0;
 if(b<=0){stop(&v);return 4;}
 p=spawnl(P_NOWAIT,"/proc/boot/phone-qemu-probe","phone-qemu-probe",(char*)NULL);
 if(p<=0){stop(&b);stop(&v);return 4;}
 char *args[]={"mm-ipod","-d","iap2,config=/etc/mm/iap2.cfg,probe,ppsdir=/ramdisk/pps/iap2","-a","i2c,addr=0x11,path=/dev/r482-test-i2c,speed=50000","-t","btstream,path=r475-loopback,linkparams=000000000000000000000000","-l","/dev/shmem/r475-iap2.log","-vvvvvv",NULL};
 s=spawnv(P_NOWAIT,"/proc/boot/mm-ipod",args);
 if(s<=0){stop(&p);stop(&b);stop(&v);return 5;}
 puts("R475_THREE_PROCESSES_STARTED");puts("R482_FOUR_PROCESSES_STARTED");
 for(unsigned i=0;i<45;i++){check(&s,"original");check(&b,"bridge");check(&p,"phone");if(!b&&!p)break;sleep(1);}
 stop(&s);stop(&p);stop(&b);stop(&v);
 log_stock();puts("R475_SUPERVISOR_COMPLETE");return 0;
}
