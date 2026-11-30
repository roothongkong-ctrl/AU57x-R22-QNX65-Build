/* Exercise the unchanged upstream module using a real PTY, not a mock phone.
 * 32-bit Linux only; no OEM or vehicle deployment. */
#define _DEFAULT_SOURCE 1
#include "ipod_transport_v2.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <pty.h>
#include <dlfcn.h>
#include <stdlib.h>
int main(int argc,char **argv){
 assert(argc==3);
 void*h=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(h);
 struct ipod_module_v2*m=(struct ipod_module_v2*)dlsym(h,"ipod_module");
 assert(m&&m->interface_version==0x200&&m->transport);
 struct ipod_transport_v2*t=m->transport;
 int master,slave; char path[256],options[512];struct termios term;
 assert(openpty(&master,&slave,path,NULL,NULL)==0);
 assert(tcgetattr(slave,&term)==0);cfmakeraw(&term);assert(tcsetattr(slave,TCSANOW,&term)==0);
 snprintf(options,sizeof options,"path=%s,linkparams=0102030405060708090a0b0c",path);
 if(!strcmp(argv[2],"io")){
  unsigned char v[12]={0},want[12]={1,2,3,4,5,6,7,8,9,10,11,12},type=0;
  char buf[16]={0};
  assert(t->init(t,"/dev/ipod",options)==0);
  assert(t->type_get(t,&type)==0&&type==3);
  assert(t->link_params(t,v)==0&&!memcmp(v,want,12));
  assert(t->data_recv(t,buf,sizeof buf,30)==0);
  assert(write(master,"phone",5)==5);
  assert(t->data_recv(t,buf,5,500)==5&&!memcmp(buf,"phone",5));
  assert(t->data_send(t,"head",4)==4);
  assert(read(master,buf,4)==4&&!memcmp(buf,"head",4));
  puts("R470_REAL_PTY_BIDIRECTIONAL_PASS");
 }else if(!strcmp(argv[2],"contract")){
  /* Measure the candidate's observable behavior without inventing OEM capability values. */
  assert(t->init(t,"/dev/ipod","unknown=1")!=0);
  assert(t->init(t,"/dev/ipod","path=/dev/null,linkparams=bad")!=0);
  assert(t->init(t,"/dev/ipod",options)==0);
  assert(t->init(t,"/dev/ipod",options)==EBUSY);
  unsigned char before[64],after[64];memset(before,0xa5,sizeof before);memcpy(after,before,sizeof before);
  int rc=t->caps_get(t,0,after);
  assert(rc==ENOTSUP&&memcmp(before,after,sizeof before)==0);
  int first=(int)t->private_words[0];
  assert(fcntl(first,F_GETFD)&FD_CLOEXEC);
  int (*shutdown)(void)=(int(*)(void))dlsym(h,"mu1005_btstream_close_serialized");
  assert(shutdown&&shutdown()==0);
  assert(fcntl(first,F_GETFD)<0&&errno==EBADF);
  assert(shutdown()==0);
  assert(t->init(t,"/dev/ipod",options)==0);
  assert(shutdown()==0);
  assert(t->init(t,"/dev/ipod","path=/dev/null,path=/dev/null,linkparams=0102030405060708090a0b0c")==EINVAL);
  assert(t->init(t,"/dev/ipod","path=/dev/null,linkparams=0102030405060708090a0b0c,linkparams=0102030405060708090a0b0c")==EINVAL);
  puts("R471_TRANSPORT_LIFECYCLE_FIXTURE_PASS_NOT_OEM_OWNER");
 }else return 2;
 if(t->private_words[1]){int (*shutdown)(void)=(int(*)(void))dlsym(h,"mu1005_btstream_close_serialized");assert(shutdown&&shutdown()==0);}
 close(master);close(slave);dlclose(h);return 0;
}
