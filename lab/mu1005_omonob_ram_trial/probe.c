/* Disposable QNX guest only: try RAM-only receiver paths without transport shim.
 * Never execute this probe on a car. No Bluetooth, hardware, MFi or media claim. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <spawn.h>
#include <signal.h>
#include <sys/wait.h>
static int copyfile(const char *src,const char *dst){
 int in=open(src,O_RDONLY);if(in<0)return -1;
 int out=open(dst,O_WRONLY|O_CREAT|O_EXCL,0700);
 if(out<0){close(in);return -1;}
 char b[8192];ssize_t n;int fail=0;
 while((n=read(in,b,sizeof b))>0){
  ssize_t off=0;
  while(off<n){
   ssize_t k=write(out,b+off,(size_t)(n-off));
   if(k<0&&errno==EINTR)continue;
   if(k<=0){fail=1;break;}off+=k;
  }
  if(fail)break;
 }
 if(n<0)fail=1;
 if(close(out))fail=1;
 close(in);return fail?-1:0;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 if(access("/dev/i2c8",F_OK)==0||access("/dev/sdio0",F_OK)==0||
    access("/eso/bin/apps/btstack",F_OK)==0)return 9;
 if(mkdir("/ramdisk/r448-test",0700)||
    mkdir("/ramdisk/r448-test/data",0700)||
    mkdir("/ramdisk/.v75-native-00000000000000000000000000000448",0700)){
  printf("RAM_PATH_FAILED errno=%d\n",errno);return 7;
 }
 if(copyfile("/proc/boot/wcp_receiver","/ramdisk/r448-test/wcp_receiver")||
    copyfile("/mnt/app/carplaymaps/libomonob-wireless-maps.so","/ramdisk/r448-test/libomonob-wireless-maps.so")){
  printf("RAM_STAGE_FAILED errno=%d\n",errno);return 8;
 }
 char path[]="/ramdisk/r448-test/wcp_receiver";
 char *av[]={path,NULL};
 char *env[]={"PATH=/proc/boot","LD_LIBRARY_PATH=/proc/boot",
  "LD_PRELOAD=/ramdisk/r448-test/libomonob-wireless-maps.so",
  "V75_WCP_NATIVE=1","V75_WCP_CARD=791",
  "V75_WCP_SCOPE=/ramdisk/.v75-native-00000000000000000000000000000448",
  "WCP_DATA=/ramdisk/r448-test/data","WCP_PORT=15000","WCP_VIDEO=0",NULL};
 int map[]={0,1,2};
 puts("R448_RAM_ONLY_SPAWN_NO_TRANSPORT_SHIM");
 pid_t pid=spawn(path,3,map,NULL,av,env);
 if(pid<=0){printf("RAM_SPAWN_FAILED errno=%d\n",errno);return 2;}
 int status=0;
 for(int i=0;i<8;i++){
  pid_t p=waitpid(pid,&status,WNOHANG);
  if(p==pid){printf("RAM_RECEIVER_EARLY_EXIT raw=%d\n",status);return 3;}
  if(p<0){printf("RAM_WAIT_FAILED errno=%d\n",errno);return 4;}
  sleep(1);
 }
 puts("R448_RAM_RECEIVER_ALIVE_NO_PHONE_NO_MFI");
 struct stat st;
 int key=lstat("/ramdisk/r448-test/data/pk.txt",&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0;
 if(key)puts("R448_RAM_KEY_FILE_CREATED");
 /* Only this unreaped direct child can be signalled. No process-name kill. */
 pid_t p=waitpid(pid,&status,WNOHANG);
 if(p!=0)return 5;
 if(kill(pid,SIGTERM))return 5;
 for(int i=0;i<5;i++){
  p=waitpid(pid,&status,WNOHANG);
  if(p==pid){printf("R448_RAM_CHILD_REAPED raw=%d\n",status);return key?0:6;}
  if(p<0)return 5;
  sleep(1);
 }
 puts("R448_RAM_CHILD_STOP_TIMEOUT");return 5;
}
