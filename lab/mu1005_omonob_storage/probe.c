/* Disposable QNX guest only. Never invoke on the vehicle. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <spawn.h>
#include <sys/wait.h>
static int stage_receiver(void){
 int in=open("/proc/boot/wcp_receiver",O_RDONLY);
 if(in<0)return -1;
 int out=open("/dev/shmem/wcp_receiver",O_WRONLY|O_CREAT|O_EXCL,0700);
 if(out<0){close(in);return -1;}
 char b[8192];ssize_t n;int fail=0;
 while((n=read(in,b,sizeof b))>0){
  ssize_t off=0;
  while(off<n){ssize_t k=write(out,b+off,(size_t)(n-off));if(k<=0){fail=1;break;}off+=k;}
  if(fail)break;
 }
 if(n<0)fail=1;
 if(close(out))fail=1;
 close(in);return fail?-1:0;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 if(access("/dev/i2c8",F_OK)==0||access("/dev/sdio0",F_OK)==0||access("/eso/bin/apps/btstack",F_OK)==0)return 9;
 if(mkdir("/ramdisk/r442-probe",0700)){printf("RAMDISK_FAILED errno=%d\n",errno);return 7;}
 if(rmdir("/ramdisk/r442-probe"))return 7;
 puts("RAMDISK_WRITABLE");
 /* Fresh isolated directory, never an OEM/persistent pairing store. */
 if(mkdir("/ramdisk/r443-data",0700)){printf("PAIR_DIR_FAILED errno=%d\n",errno);return 7;}
 int fd=open("/ramdisk/r443-data/write-test",O_WRONLY|O_CREAT|O_EXCL,0600);
 if(fd<0)return 7;
 int ok=write(fd,"x",1)==1;
 if(close(fd)||!ok||unlink("/ramdisk/r443-data/write-test"))return 7;
 puts("PAIR_DIR_WRITABLE");
 if(stage_receiver()){printf("STAGE_FAILED errno=%d\n",errno);return 8;}
 char path[]="/mnt/app/carplaymaps/wireless-receiver-exec";
 char *av[]={path,NULL};
 char *env[]={"PATH=/proc/boot","LD_LIBRARY_PATH=/proc/boot","WCP_DATA=/ramdisk/r443-data",NULL};
 int map[]={0,1,2};
 puts("ORIGINAL_LAUNCHER_EXEC");
 pid_t pid=spawn(path,3,map,NULL,av,env);
 if(pid<=0){printf("ORIGINAL_LAUNCHER_SPAWN_FAILED errno=%d\n",errno);return 2;}
 for(int i=0;i<8;i++){
  int status=0;pid_t p=waitpid(pid,&status,WNOHANG);
  if(p==pid){
   if(WIFEXITED(status))printf("ORIGINAL_LAUNCHER_EXIT code=%d\n",WEXITSTATUS(status));
   else if(WIFSIGNALED(status))printf("ORIGINAL_LAUNCHER_SIGNAL signal=%d\n",WTERMSIG(status));
   else printf("ORIGINAL_LAUNCHER_EXIT raw=%d\n",status);
   return 0;
  }
  if(p<0){printf("ORIGINAL_LAUNCHER_WAIT_FAILED errno=%d\n",errno);return 3;}
  sleep(1);
 }
 puts("ORIGINAL_LAUNCHER_ALIVE NO_PHONE_NO_MFI");
 /* The upstream controller reads WCP_DATA/pk.txt. Report metadata only;
  * never export private keys, public keys, or generated device identities. */
 struct stat st;
 if(lstat("/ramdisk/r443-data/pk.txt",&st)||!S_ISREG(st.st_mode)||st.st_size<=0){
  puts("PAIR_PUBLIC_KEY_FILE_NOT_CONFIRMED");return 6;
 }
 puts("PAIR_PUBLIC_KEY_FILE_CREATED");
 return 0;
}
