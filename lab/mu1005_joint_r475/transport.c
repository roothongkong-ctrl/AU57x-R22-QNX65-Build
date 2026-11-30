/* GPL-3.0-only. Disposable guest loopback transport. NOT a production Bluetooth owner. */
#include <fcntl.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/time.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
static int lab_open(const char *path,int flags){
 (void)flags;
 if(strcmp(path,"r475-loopback")){errno=EINVAL;return -1;}
 int f=socket(AF_INET,SOCK_STREAM,0);if(f<0)return -1;
 struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons(57344);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 struct timeval tv={3,0};
 if(setsockopt(f,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv)<0||
    setsockopt(f,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv)<0||
    connect(f,(struct sockaddr*)&a,sizeof a)<0){int e=errno;close(f);errno=e;return -1;}
 return f;
}
#define open(path, flags) lab_open((path), (flags))
#include "fixed.c"
#undef open
static int observe_init(struct ipod_transport_v2 *s,const char *base,const char *opts){
 printf("R475_STOCK_TRANSPORT_INIT_ENTER pid=%d\n",(int)getpid());fflush(stdout);
 int r=btstream_init(s,base,opts);
 printf("R475_STOCK_TRANSPORT_INIT_RETURN rc=%d\n",r);fflush(stdout);return r;
}
static ssize_t observe_send(struct ipod_transport_v2 *s,const void *b,size_t n){
 ssize_t r=btstream_data_send(s,b,n);
 if(r>0){printf("R475_STOCK_TX bytes=%d\n",(int)r);fflush(stdout);}return r;
}
static ssize_t observe_recv(struct ipod_transport_v2 *s,void *b,size_t n,int timeout){
 ssize_t r=btstream_data_recv(s,b,n,timeout);
 if(r>0){printf("R475_STOCK_RX bytes=%d\n",(int)r);fflush(stdout);}return r;
}
__attribute__((constructor)) static void instrument(void){
 bt_transport.init=observe_init;bt_transport.data_send=observe_send;bt_transport.data_recv=observe_recv;
 printf("R475_STOCK_PLUGIN_LOADED pid=%d\n",(int)getpid());fflush(stdout);
}
