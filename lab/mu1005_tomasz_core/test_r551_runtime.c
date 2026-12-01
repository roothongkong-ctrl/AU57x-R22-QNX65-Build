/* Host integration of actual R550 runtime and TCP. OEM inputs are fixtures;
 * no certificate/signature, receiver process or physical phone is simulated
 * as successfully authenticated. */
#include "r546_audi_si_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
/* Same fail-closed host-only capture fixture as test_cloud_pipeline.c.
 * This regression must not execute any OEM network command. */
int mhi2q_qnx_capture(const char *path,char *const argv[],char *out,unsigned cap,int *incomplete){
 (void)path;(void)argv;(void)out;(void)cap;
 if(incomplete)*incomplete=1;
 return -1;
}
typedef struct {int idle,owner,peer;} F;
static int idle(void*v){return ((F*)v)->idle;}
static int owner(void*v,uint32_t e){return ((F*)v)->owner&&e==8;}
static int gen(void*v,uint32_t e,uint32_t g){return owner(v,e)&&g!=0;}
static int denied(void*v,uint32_t e,uint32_t g){(void)v;(void)e;(void)g;return 0;}
static int image(void*v){return ((F*)v)->owner;}
static int cs(void*v,const uint8_t*p,size_t n){(void)v;(void)p;(void)n;return 0;}
static void release(void*v,void*p){(void)v;(void)p;assert(0);}
static int peer(void*v,int fd,uint32_t e){return owner(v,e)&&fd>=0&&((F*)v)->peer;}
static int admit(void*v,uint64_t e,const char*l){(void)v;(void)e;(void)l;return 0;}
static int cleanup(void*v,uint64_t e){(void)v;(void)e;return 0;}
static int endpoint(void*v,pid_t p,uint32_t e,const MuCprxRemoteEndpoint*x){(void)v;(void)p;(void)e;(void)x;return 0;}
static const uint8_t mac[6]={1,2,3,4,5,6};
static const uint16_t sent[]={0xaa01,0xaa03,0x5703,0x4301},phone_messages_fixture[]={0xaa00,0xaa02,0xaa05,0x5702,0x4300};
static const char *const ip[]={"10.0.0.1"};
static const struct cp_session ap={.wifi={"AUDI_REVIEW","review-only",2,6,NULL},.ip_addresses=ip,.ip_address_count=1,.airplay_port=5000,.public_key="review-only",.source_version="review-only"};
static const struct cp_identification id={.name="Review",.model="MU1005",.manufacturer="Audi",.serial="not-real",.firmware="MU1005",.hardware="lab",.bluetooth_name="review-bt",.wireless_ssid="AUDI_REVIEW",.bluetooth_mac6=mac,.accessory_messages=sent,.phone_messages=phone_messages_fixture,.accessory_message_count=4,.phone_message_count=5};
static void prepare(struct r546_audi_si_runtime*r,F*f){
 static int handle;static char *env[]={"PATH=/bin",NULL};
 struct cp_s4_external ext={f,gen,gen,idle,denied,cs};
 struct cp_stock_owner stock={f,gen,image,gen,idle,release};
 MuSiDioOps d={f,admit,cleanup};
 memset(r,0,sizeof *r);
 assert(r546_audi_si_prepare(r,8,&handle,&ext,&stock,&ap,&id,owner,f,&d,env,"/tmp/review.so",endpoint)==CP_WCP_OK);
}
static int connect_local(void){
 int fd=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in a={0};
 assert(fd>=0);a.sin_family=AF_INET;a.sin_port=htons(CP_S4_LOCAL_PORT);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 assert(connect(fd,(struct sockaddr*)&a,sizeof a)==0);return fd;
}
int main(void){
 static struct r546_audi_si_runtime r;
 F f={1,1,0};struct cp_cloud_owner co={.ctx=&f,.wired_idle=idle,.bt_alive=gen};
 struct cp_wcp_r45_remote_owner ro={0};
 prepare(&r,&f);f.owner=0;
 assert(r546_audi_si_listen(&r,&f,owner,peer)==CP_CLOUD_PROOF&&!r.listener_open);
 f.owner=1;
 assert(r546_audi_si_listen(&r,&f,owner,peer)==CP_CLOUD_OK);
 assert(r546_audi_si_tick(&r,&ro,&co,NULL,NULL,1)==CP_CLOUD_RETRY);
 int fd=connect_local();
 assert(r546_audi_si_tick(&r,&ro,&co,NULL,NULL,2)==CP_CLOUD_RETRY);
 assert(r.listener_open&&!r.si.worker.attached&&!r.si.bridge.closed);close(fd);
 f.peer=1;fd=connect_local();
 assert(r546_audi_si_tick(&r,&ro,&co,NULL,NULL,3)==CP_CLOUD_RETRY);
 assert(!r.listener_open&&r.si.worker.attached&&!r.si.cloud.started&&!r.si.stock.bound);
 f.idle=0;
 assert(r546_audi_si_tick(&r,&ro,&co,NULL,NULL,4)==CP_CLOUD_PROOF);
 assert(!r.si.worker.attached&&r.si.bridge.closed&&!r.si.stock.bound&&!r.dio.child.launch.attempted);
 close(fd);
 puts("R551_REAL_TCP_SINGLE_ACCEPT_WIRED_REVOKE_PASS_OEM_FIXTURE");
 f.idle=1;prepare(&r,&f);
 assert(r546_audi_si_listen(&r,&f,owner,peer)==CP_CLOUD_OK);
 f.owner=0;
 assert(r546_audi_si_tick(&r,&ro,&co,NULL,NULL,5)==CP_CLOUD_PROOF);
 assert(!r.listener_open&&r.si.bridge.closed&&!r.si.session.pending_stock_library);
 puts("R551_OWNER_REVOKE_BEFORE_ACCEPT_PASS_OEM_FIXTURE");
}
