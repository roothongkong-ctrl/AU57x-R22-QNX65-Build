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

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <poll.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
/* Read a whole bounded response before sending the next read-only request. */
static int read_response(int f,const char *label,const char *req){
 size_t off=0,len=strlen(req);
 while(off<len){ssize_t n=send(f,req+off,len-off,0);if(n<0&&errno==EINTR)continue;if(n<=0)return 0;off+=(size_t)n;}
 char b[8193];size_t used=0,header=0,body=0;int status=0;
 while(used<sizeof b-1){
  ssize_t n=recv(f,b+used,sizeof b-1-used,0);
  if(n<0&&errno==EINTR)continue;
  if(n<=0)break;
  used+=(size_t)n;b[used]=0;
  if(!header){
   char *end=strstr(b,"\r\n\r\n");
   if(end){
    header=(size_t)(end-b)+4;
    char proto[16];if(sscanf(b,"%15s %d",proto,&status)!=2)return 0;
    if(strncmp(b,"RTSP/1.0 ",9)&&strncmp(b,"HTTP/1.",7))return 0;
    char *line=strstr(b,"\r\n");
    while(line&&line+2<end){
     line+=2;
     if(!strncasecmp(line,"Content-Length:",15)){
      char *tail;unsigned long v=strtoul(line+15,&tail,10);
      if(tail==line+15||v>sizeof b-1-header)return 0;
      body=(size_t)v;
     }
     line=strstr(line,"\r\n");
    }
   }
  }
  if(header&&used>=header+body){printf("R464 %s STATUS=%d BODY_BYTES=%u\n",label,status,(unsigned)body);return status;}
 }
 printf("R464 %s INCOMPLETE_RESPONSE status=%d\n",label,status);return 0;
}
static int dial(void){
 int f=socket(AF_INET,SOCK_STREAM,0);if(f<0)return -1;
 struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons(15000);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 int flags=fcntl(f,F_GETFL,0);
 if(flags<0||fcntl(f,F_SETFL,flags|O_NONBLOCK)<0){close(f);return -1;}
 int r=connect(f,(struct sockaddr*)&a,sizeof a);
 if(r<0&&errno==EINPROGRESS){
  struct pollfd p={f,POLLOUT,0};int err=0;socklen_t z=sizeof err;
  if(poll(&p,1,3000)>0&&getsockopt(f,SOL_SOCKET,SO_ERROR,&err,&z)==0&&err==0)r=0;
 }
 struct timeval tv={3,0};
 if(r<0||fcntl(f,F_SETFL,flags)<0||setsockopt(f,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv)<0||setsockopt(f,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv)<0){close(f);return -1;}
 return f;
}
static int read_only_session(void){
 int f=dial();if(f<0)return 0;
 int opt=read_response(f,"OPTIONS_ABSOLUTE","OPTIONS rtsp://127.0.0.1:15000/ RTSP/1.0\r\nCSeq: 1\r\nUser-Agent: AllPlay-fake-phone/1.0\r\nContent-Length: 0\r\n\r\n");
 int info=opt==200?read_response(f,"INFO_SAME_SOCKET","GET rtsp://127.0.0.1:15000/info RTSP/1.0\r\nCSeq: 2\r\nUser-Agent: AllPlay-fake-phone/1.0\r\nContent-Length: 0\r\n\r\n"):0;
 close(f);
 f=dial();int http=0;
 if(f>=0){http=read_response(f,"INFO_HTTP","GET /info HTTP/1.1\r\nHost: 127.0.0.1:15000\r\nConnection: close\r\n\r\n");close(f);}
 printf("R464_READ_ONLY_RESULT options=%d rtsp_info=%d http_info=%d\n",opt,info,http);
 return opt==200&&(info==200||http==200);
}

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
 (void)signal(SIGPIPE,SIG_IGN);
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
 int info=read_only_session();
 /* Only this unreaped direct child can be signalled. No process-name kill. */
 pid_t p=waitpid(pid,&status,WNOHANG);
 if(p!=0)return 5;
 if(kill(pid,SIGTERM))return 5;
 for(int i=0;i<5;i++){
  p=waitpid(pid,&status,WNOHANG);
  if(p==pid){printf("R448_RAM_CHILD_REAPED raw=%d\n",status);if(key&&info){puts("R464_RECEIVER_CONTROL_READ_ONLY_PASS");return 0;}return 6;}
  if(p<0)return 5;
  sleep(1);
 }
 puts("R448_RAM_CHILD_STOP_TIMEOUT");return 5;
}
