/* QNX guest supervisor for TEST ONLY binaries, never deployed to a vehicle. */
#define _POSIX_C_SOURCE 200809L
#include <process.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#ifndef AUTH_FIRST
#define AUTH_FIRST "0"
#endif
static unsigned long long now_ms(void){
 struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))exit(4);
 return (unsigned long long)t.tv_sec*1000ull+(unsigned long long)t.tv_nsec/1000000ull;
}
static void stop(pid_t p){if(p>0){(void)kill(p,SIGKILL);while(waitpid(p,NULL,0)<0&&errno==EINTR){}}}
int main(void){
 setvbuf(stdout,NULL,_IOLBF,0);
 if(setenv("MHI2Q_PHONE_QEMU_AUTH_FIRST",AUTH_FIRST,1)||setenv("MHI2Q_PHONE_QEMU_HOLD_MEDIA","1",1))return 2;
 if(unlink("/dev/shmem/stock210_start_pi")&&errno!=ENOENT)return 3;
 printf("R462_QNX_PHONE_SUPERVISOR_START auth_first=%s\n",AUTH_FIRST);
 pid_t control=spawnl(P_NOWAIT,"/proc/boot/control-lab","control-lab",(char*)NULL);
 if(control<0){perror("control spawn");return 4;}
 pid_t phone=spawnl(P_NOWAIT,"/proc/boot/phone-qemu-probe","phone-qemu-probe",(char*)NULL);
 if(phone<0){perror("phone spawn");stop(control);return 5;}
 unsigned long long until=now_ms()+65000ull;
 while(now_ms()<until&&(control>0||phone>0)){
  int status=0;pid_t p=waitpid(-1,&status,WNOHANG);
  if(p<0&&errno==EINTR)continue;
  if(p<0){perror("waitpid");break;}
  if(p>0){
   const char *name=p==control?"control":p==phone?"phone":"unexpected";
   if(p==control)control=0;else if(p==phone)phone=0;
   printf("R462_QNX_CHILD_EXIT %s raw=%d\n",name,status);
   if(!WIFEXITED(status)||WEXITSTATUS(status)!=0){stop(control);stop(phone);return 6;}
  }else{struct timespec ts={0,10000000};nanosleep(&ts,NULL);}
 }
 if(control>0||phone>0){stop(control);stop(phone);return 7;}
 puts("R462_QNX_DUAL_PROCESS_INTEROP_PASS_TEST_ONLY");return 0;
}
