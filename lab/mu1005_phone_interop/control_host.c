/* GPL-3.0-only. Isolated HOST test only, no OEM authentication or car build. */
#define _POSIX_C_SOURCE 200809L
#include "cp_wcp_r45_remote.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static int fd=-1,cert_calls,sign_calls;
static const unsigned char mac[]={6,5,4,3,2,1},local[]={2,0,0,0,0,1};
static int epoch(void*p,uint32_t e){(void)p;return e==1;}
static int owner(void*p,uint32_t e,uint32_t g){return epoch(p,e)&&g==1;}
static int yes(void*p){(void)p;return 1;}
static int sock(void*p,int f,uint32_t e){if(fd<0)fd=f;return epoch(p,e)&&f==fd;}
static int transport(void*p,int f,uint32_t e,uint32_t g){return owner(p,e,g)&&f==fd;}
static int paired(void*p,uint32_t e,uint32_t g,const uint8_t*m){return owner(p,e,g)&&!memcmp(m,mac,6);}
static int other(void*p,const uint8_t*b,size_t n){(void)p;(void)b;(void)n;return 1;}
static void release(void*p,void*b){(void)p;free(b);}
int APSMFiPlatform_CopyCertificate(uint8_t **b,size_t*n){
 *b=malloc(4);if(!*b)return -1;memcpy(*b,"CERT",4);*n=4;++cert_calls;return 0;
}
int APSMFiPlatform_CreateSignature(const uint8_t*c,size_t z,uint8_t**b,size_t*n){
 if(z!=20)return -1;
 for(size_t i=0;i<z;i++)if(c[i]!=0x12)return -1;
 *b=malloc(20);if(!*b)return -1;memset(*b,0x5a,20);*n=20;++sign_calls;return 0;
}
static int proof(void*p,uint32_t e,uint32_t g,struct cp_oem_assertions*v){
 if(!owner(p,e,g))return 0;
 *v=(struct cp_oem_assertions){.verified_control_session=1,.live_hotspot=1,.network_airplay_ready=1,.sole_dio_owner=1};
 return 1;
}
static uint64_t ms(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))exit(4);return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static void pause_tick(void){struct timespec t={0,2000000};nanosleep(&t,NULL);}
static const char*const ips[]={"127.0.0.1"};
static const uint16_t sent[]={0x1d01,0xaa01,0xaa03,0x5703,0x4301},recv_ids[]={0x1d00,0x1d02,0xaa00,0xaa02,0xaa05,0x5702,0x4300};
int main(void){
 struct cp_step04_session s={0};struct cp_stock_mfi stock={0};
 struct cp_s4_tcp_bridge t={0};struct cp_s4_socket_io w={0};
 struct cp_wcp_r45_remote r={0};struct cp_wcp_autoconnect ac={0};
 const struct cp_s4_external ext={NULL,owner,owner,yes,owner,other};
 const struct cp_stock_owner so={NULL,owner,yes,owner,yes,release};
 const struct cp_wcp_r45_remote_owner ro={NULL,owner,owner,paired,yes,transport};
 const struct cp_session conf={{"QemuCarPlay","LAB-only-password",2,11,NULL},ips,1,5000,"02:00:00:00:00:01","12345678-1234-4234-8234-123456789ABC","210.81"};
 const struct cp_identification id={.name="QEMU MMI",.model="MU1005-lab",.manufacturer="Test Manufacturer",.serial="TEST",.firmware="QEMU firmware",.hardware="test",.bluetooth_name="LAB",.wireless_ssid="QemuCarPlay",.bluetooth_mac6=local,.accessory_messages=sent,.phone_messages=recv_ids,.accessory_message_count=sizeof sent/sizeof *sent,.phone_message_count=sizeof recv_ids/sizeof *recv_ids};
 void*lib=dlopen(NULL,RTLD_NOW);if(!lib)return 2;
 if(cp_s4_init(&s,&stock,1,&ext)!=CP_LK_OK||cp_s4_prepare_stock_mfi(&s,lib,&so)!=CP_LK_OK||cp_s4_bind_wireless(&s,&conf,proof,NULL)!=CP_LK_OK||cp_s4_bind_identity(&s,&id)!=CP_LK_OK||cp_s4_tcp_init(&t,&s,epoch,NULL)!=CP_LK_OK)return 3;
 int l=cp_s4_listener_open();if(l<0)return 4;
 puts("AU57X_HOST_TEST_LISTENER_READY");fflush(stdout);
 uint64_t until=ms()+20000;
 while(!w.attached&&ms()<until){
  int rc=cp_s4_listener_accept(l,&w,&t,sock,NULL);
  if(rc!=CP_LK_OK&&rc!=CP_LK_BACKPRESSURE)return 5;
  pause_tick();
 }
 close(l);if(!w.attached)return 6;
 until=ms()+50000;int success=0,auth_seen=0,start_seen=0;
 while(ms()<until&&w.attached){
  int rc=cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ro,&ac,ms());
  if(cp_s4_authenticated(&s)&&!auth_seen){auth_seen=1;puts("AU57X_TEST_AUTH_TRANSCRIPT_COMPLETE");fflush(stdout);}
  if(s.wireless.start_sent&&!start_seen){start_seen=1;puts("AU57X_TEST_START_4301_QUEUED");fflush(stdout);}
  if(auth_seen&&start_seen&&s.identity_accepted&&cert_calls==1&&sign_calls==1&&!s.wireless_pending){
   success=1;puts("AU57X_TEST_START_4301_ACKED");fflush(stdout);break;
  }
  if(rc<0){fprintf(stderr,"bridge stopped rc=%d phase=%d auth=%d cert=%d sig=%d identity=%d start=%d\n",rc,s.link.phase,s.auth.stage,cert_calls,sign_calls,s.identity_accepted,start_seen);break;}
  pause_tick();
 }
 cp_s4_socket_abort(&w);dlclose(lib);
 if(!success)return 7;
 puts("AU57X_LUKA_HOST_INTEROP_PASS_TEST_ONLY");return 0;
}
