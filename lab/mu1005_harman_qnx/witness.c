/* Actual QNX ABI and file-descriptor lifecycle check, synthetic stream only. */
#include "ipod_transport_v2.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);alarm(20);
 void *h=dlopen("/proc/boot/fixed.so",RTLD_NOW|RTLD_LOCAL);
 if(!h){puts("R472_DLOPEN_FAILED");return 2;}
 struct ipod_module_v2 *m=(struct ipod_module_v2*)dlsym(h,"ipod_module");
 assert(m&&m->interface_version==0x200&&m->transport);
 struct ipod_transport_v2 *t=m->transport;
 int (*shutdown)(void)=(int(*)(void))dlsym(h,"mu1005_btstream_close_serialized");
 assert(shutdown);
 const char *path="/dev/shmem/r472-fixture";
 const char *options="path=/dev/shmem/r472-fixture,linkparams=0102030405060708090a0b0c";
 int f=open(path,O_CREAT|O_EXCL|O_RDWR,0600);assert(f>=0);
 assert(write(f,"phone",5)==5);close(f);
 assert(t->init(t,"/dev/ipod",options)==0);
 int fd=(int)t->private_words[0];assert(fcntl(fd,F_GETFD)&FD_CLOEXEC);
 assert(t->init(t,"/dev/ipod",options)==EBUSY);
 unsigned char bytes[12]={0},type=0,expected[12]={1,2,3,4,5,6,7,8,9,10,11,12};
 assert(t->type_get(t,&type)==0&&type==3);
 assert(t->link_params(t,bytes)==0&&!memcmp(bytes,expected,12));
 char b[64];memset(b,0xa5,sizeof b);
 assert(t->caps_get(t,0,b)==ENOTSUP);
 for(unsigned i=0;i<sizeof b;i++)assert((unsigned char)b[i]==0xa5);
 assert(t->data_recv(t,b,5,500)==5&&!memcmp(b,"phone",5));
 assert(t->data_send(t,"head",4)==4);
 f=open(path,O_RDONLY);assert(f>=0);
 assert(read(f,b,9)==9&&!memcmp(b,"phonehead",9));close(f);
 assert(shutdown()==0&&fcntl(fd,F_GETFD)<0&&errno==EBADF);
 assert(shutdown()==0);
 assert(t->init(t,"/dev/ipod",options)==0&&shutdown()==0);
 assert(t->init(t,"/dev/ipod","path=/dev/null,path=/dev/null,linkparams=0102030405060708090a0b0c")==EINVAL);
 assert(unlink(path)==0);assert(dlclose(h)==0);
 puts("R472_QNX_ARM_FIXED_MODULE_PASS_FILE_FIXTURE_ONLY");
 alarm(0);return 0;
}
