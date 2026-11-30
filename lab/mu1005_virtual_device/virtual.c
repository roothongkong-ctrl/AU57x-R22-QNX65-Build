/* QNX cloud lab only: independent virtual device, NOT an Apple MFi chip.
 * No certificates, signatures, key storage, production I2C alias or emulation
 * of proprietary authentication commands. Native commands fail closed.
 */
#if !defined(__QNXNTO__) || !defined(__arm__)
#error QNX ARM lab only
#endif
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/resmgr.h>
#include <devctl.h>
#include <process.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "vdev.h"
static iofunc_attr_t attr;
static int cmd(resmgr_context_t *ctp, io_devctl_t *msg, iofunc_ocb_t *ocb){
 int ret=iofunc_devctl_default(ctp,msg,ocb);
 /* QNX defines the resource-manager sentinel as unsigned. Compare
  * the returned bit pattern without changing the handler return ABI. */
 if((unsigned int)ret!=(unsigned int)_RESMGR_DEFAULT)return ret;
 if(msg->i.dcmd==R482_PING){
  memset(&msg->o,0,sizeof(msg->o));
  msg->o.nbytes=0;
  puts("R482_VIRTUAL_TEST_COMMAND_OK");
  return _RESMGR_PTR(ctp,&msg->o,sizeof(msg->o));
 }
 /* This is deliberately not a successful I2C or authentication operation. */
 puts("R482_NATIVE_COMMAND_REJECTED");
 return ENOTSUP;
}
static int server(void){
 if(access("/dev/i2c8",F_OK)==0||access("/eso/bin/apps/btstack",F_OK)==0||access(R482_PATH,F_OK)==0)return 2;
 dispatch_t *d=dispatch_create();if(!d)return 3;
 resmgr_attr_t ra;memset(&ra,0,sizeof ra);ra.nparts_max=1;ra.msg_max_size=2048;
 resmgr_connect_funcs_t cf;resmgr_io_funcs_t io;
 iofunc_func_init(_RESMGR_CONNECT_NFUNCS,&cf,_RESMGR_IO_NFUNCS,&io);
 iofunc_attr_init(&attr,S_IFCHR|0600,NULL,NULL);io.devctl=cmd;
 if(resmgr_attach(d,&ra,R482_PATH,_FTYPE_ANY,0,&cf,&io,&attr)<0)return 4;
 dispatch_context_t *ctx=dispatch_context_alloc(d);if(!ctx)return 5;
 puts("R482_VIRTUAL_DEVICE_READY");
 for(;;){ctx=dispatch_block(ctx);if(!ctx)return 6;dispatch_handler(ctx);}
}
int main(int argc,char**argv){
 setvbuf(stdout,NULL,_IONBF,0);
 if(argc==2&&!strcmp(argv[1],"--server"))return server();
 if(argc!=1||access("/dev/i2c8",F_OK)==0||access("/eso/bin/apps/btstack",F_OK)==0)return 2;
 pid_t p=spawnl(P_NOWAIT,"/proc/boot/r485-vserver","r485-vserver","--server",(char*)NULL);
 if(p<=0){printf("R485_SERVER_SPAWN_FAILED errno=%d\n",errno);return 7;}
 int fd=-1,rc=8,status;
 for(unsigned i=0;i<40;i++){fd=open(R482_PATH,O_RDWR);if(fd>=0)break;usleep(100000);}
 if(fd>=0){
  int a=devctl(fd,R482_PING,NULL,0,NULL);
  /* An independent, unsupported LAB command exercises the refusal path.
   * No fabricated QNX I2C constants are needed. All actual original native
   * commands remain rejected by the same handler. */
  int b=devctl(fd,R482_UNSUPPORTED,NULL,0,NULL);
  close(fd);
  printf("R485_DEVCTL_RESULT ping=%d unsupported=%d\n",a,b);
  if(a==EOK&&b==ENOTSUP){puts("R482_QNX_VIRTUAL_DEVICE_CONTRACT_PASS");rc=0;}
 }
 if(fd<0)printf("R485_OPEN_FAILED errno=%d\n",errno);
 kill(p,SIGTERM);while(waitpid(p,&status,0)<0&&errno==EINTR){}
 return rc;
}
