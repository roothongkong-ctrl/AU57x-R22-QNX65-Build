/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only! Synthetic OEM MFi, never a real Apple or vendor authentication.
 * Exercise REAL TCP socket, R44 iAP2, synthetic AA00-AA05, and R87 gate.
 */
#include "cp_wcp_r45_remote.h"
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
struct original {
 int fd;
 uint32_t epoch,gen;
 int alive,published,paired,usb_idle,transport,mfi_peer;
 uint8_t mac[6];
};
static int allow(void *p,uint32_t e){struct original *o=p;return o->alive&&e==o->epoch;}
static int sock_auth(void *p,int fd,uint32_t e){
 struct original *o=p;
 /* Fixture owns the one accepted descriptor; production must identify
  * the original btstack peer independently, not adopt an arbitrary fd. */
 if(o->fd<0&&o->alive&&e==o->epoch)o->fd=fd;
 return o->alive&&o->fd==fd&&e==o->epoch;
}
static int o_owner(void *p,uint32_t e,uint32_t g){
 struct original *o=p;return o->alive&&e==o->epoch&&g==o->gen;
}
static int o_server(void *p,uint32_t e,uint32_t g){
 struct original *o=p;return o->published&&e==o->epoch&&g==o->gen;
}
static int o_paired(void *p,uint32_t e,uint32_t g,const uint8_t mac[6]){
 struct original *o=p;
 return o->paired&&e==o->epoch&&g==o->gen&&memcmp(mac,o->mac,6)==0;
}
static int o_wired(void *p){return ((struct original*)p)->usb_idle;}
static int o_transport(void *p,int fd,uint32_t e,uint32_t g){
 struct original *o=p;
 return o->transport&&fd==o->fd&&e==o->epoch&&g==o->gen;
}
/* Fixture functions are intentionally not real OEM proof. */
static int cert_calls=0,sig_calls=0;
int APSMFiPlatform_CopyCertificate(uint8_t **ptr,size_t *n){
 *ptr=malloc(4);if(!*ptr)return -1;
 memcpy(*ptr,"MOCK",4);*n=4;cert_calls++;return 0;
}
int APSMFiPlatform_CreateSignature(const uint8_t *challenge,size_t len,
                                    uint8_t **ptr,size_t *n){
 if(len!=20)return -1;
 *ptr=malloc(20);if(!*ptr)return -1;
 for(unsigned i=0;i<20;i++)(*ptr)[i]=(uint8_t)(challenge[i]^0x66);
 *n=20;sig_calls++;return 0;
}
static int o_stock_alive(void *p){return ((struct original*)p)->alive;}
static int o_peer_auth(void *p,uint32_t e,uint32_t g){
 struct original *o=p;
 return o->mfi_peer&&o_owner(p,e,g);
}
static int o_other(void *p,const uint8_t *v,size_t n){
 (void)p;(void)v;(void)n;return 1;
}
static void o_free(void *p,void *v){(void)p;free(v);}
#ifdef MU_STOCK_COMBINED_TEST
#include "cp_wcp_r45_cloud.h"
#include "../lab/mu1005_si_dio_owner/si_dio_cloud.h"
static int unified_launch_calls;
static int unified_launch_admit(void*v,uint64_t e,const char*lib){
 struct original*o=v;
 assert(e==o->epoch&&!strcmp(lib,"/tmp/libmu1005_review.so"));
 ++unified_launch_calls;return 1;
}
static int unified_launch_cleanup(void*v,uint64_t e){
 return ((struct original*)v)->epoch==e;
}
static int unified_endpoint_owned(void*v,pid_t pid,uint32_t e,const MuCprxRemoteEndpoint*ep){
 (void)v;(void)pid;(void)e;(void)ep;return 0;
}
static int unified_ap_calls;
static int unified_5_queries,unified_dual;
static int unified_caps(void*v,enum cp_radio_band band){
 (void)v;
 if(band==CP_RADIO_5)unified_5_queries++;
 return band==CP_RADIO_5||band==CP_RADIO_24;
}
static int unified_ap(void*v,uint32_t epoch,enum cp_radio_band band){
 struct original*o=v;assert(epoch==o->epoch&&band==(unified_dual?CP_RADIO_5:CP_RADIO_24));
 ++unified_ap_calls;return 1;
}
static int unified_radio_wait(void*v,uint32_t epoch,enum cp_radio_band band){
 (void)v;(void)epoch;(void)band;return 0;
}
static int unified_epoch(void*v,uint32_t epoch){
 return ((struct original*)v)->epoch==epoch;
}
static int unified_iface(void*v,uint32_t e,const char*i){
 (void)v;(void)e;(void)i;return 0;
}
static int unified_listener(void*v,uint32_t e,const char*i,unsigned port){
 (void)v;(void)e;(void)i;(void)port;return 0;
}
static int unified_media(void*v,uint32_t e,enum cp_cloud_media channel){
 (void)v;(void)e;(void)channel;return 0;
}
static const char*const unified_ip[]={"10.0.0.1"};
static const uint8_t unified_mac[6]={2,4,6,8,10,12};
static const uint16_t unified_sent[]={0xaa01,0xaa03,0x5703,0x4301};
static const uint16_t unified_recv[]={0xaa00,0xaa02,0xaa05,0x5702,0x4300};
static const struct cp_session unified_config={
 .wifi={.ssid="R84_FIXTURE",.passphrase="not-a-real-key",.security=2,.channel=6},
 .ip_addresses=unified_ip,.ip_address_count=1,.airplay_port=5000,
 .public_key="only-a-host-test",.source_version="only-a-host-test"
};
static const struct cp_identification unified_id={
 .name="R84",.model="MU1005",.manufacturer="Audi",.serial="not-real",
 .firmware="MU1005",.hardware="offline",.bluetooth_name="offline-bt",
 .wireless_ssid="R84_FIXTURE",.bluetooth_mac6=unified_mac,
 .accessory_messages=unified_sent,.phone_messages=unified_recv,
 .accessory_message_count=4,.phone_message_count=5
};
#endif
static void r90_control_msg(uint8_t *msg,unsigned id,const uint8_t *data,size_t n){
 size_t count=n?n+10u:6u;
 msg[0]=0x40;msg[1]=0x40;
 msg[2]=(uint8_t)(count>>8);msg[3]=(uint8_t)count;
 msg[4]=(uint8_t)(id>>8);msg[5]=(uint8_t)id;
 if(n){msg[6]=0;msg[7]=(uint8_t)(4+n);msg[8]=0;msg[9]=0;memcpy(msg+10,data,n);}
}
static uint8_t r90_sum(const uint8_t *v,size_t n){
 uint8_t s=0;
 for(size_t i=0;i<n;i++)s=(uint8_t)(s+v[i]);
 return (uint8_t)(0u-s);
}
static size_t r90_packet(uint8_t *out,uint8_t control,uint8_t psn,
                         uint8_t ack,uint8_t sid,const uint8_t *payload,size_t n){
 size_t total=n?n+10u:9u;
 out[0]=0xff;out[1]=0x5a;
 out[2]=(uint8_t)(total>>8);out[3]=(uint8_t)total;
 out[4]=control;out[5]=psn;out[6]=ack;out[7]=sid;
 out[8]=r90_sum(out,8);
 if(n){memcpy(out+9,payload,n);out[9+n]=r90_sum(payload,n);}
 return total;
}
static void r90_send_data(int fd,struct cp_s4_socket_io *w,
                          const uint8_t *p,size_t n,uint64_t now){
 uint8_t frame[8+256]={2,0,0,0,7,0,0,0};
 assert(n<=256);
 frame[2]=(uint8_t)n;frame[3]=(uint8_t)(n>>8);
 memcpy(frame+8,p,n);
 /* Break header and payload at independent boundaries to exercise the
  * production stream parser over a real AF_INET TCP connection. */
 assert(send(fd,frame,3,0)==3);
 assert(cp_s4_socket_poll(w,now)==CP_LK_OK);
 assert(send(fd,frame+3,n+5,0)==(ssize_t)(n+5));
 assert(cp_s4_socket_poll(w,now+1)==CP_LK_OK);
}
static int connect_client(void){
 struct sockaddr_in a;
 int fd=socket(AF_INET,SOCK_STREAM,0);assert(fd>=0);
 int flag=1;
 memset(&a,0,sizeof a);a.sin_family=AF_INET;
 a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(CP_S4_LOCAL_PORT);
 assert(connect(fd,(struct sockaddr*)&a,sizeof a)==0);
 assert(setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,&flag,sizeof flag)==0);
 return fd;
}
static void reject_coalesced_unpaired(void){
 struct original o={0};struct cp_step04_session s={0};struct cp_stock_mfi stock={0};
 struct cp_s4_tcp_bridge t;struct cp_s4_socket_io w={0};struct cp_wcp_r45_remote r={0};
 struct cp_wcp_autoconnect ac={0};
 const uint8_t bytes[]={1,0,6,0,7,0,0,0,2,4,6,8,10,12,
                        2,0,6,0,7,0,0,0,0xff,0x55,2,0,0xee,0x10};
 o.epoch=8;o.gen=7;o.alive=o.published=o.usb_idle=o.transport=1;o.fd=-1;
 memcpy(o.mac,bytes+8,6);
 const struct cp_s4_external ext={&o,o_owner,o_owner,o_wired,o_peer_auth,o_other};
 const struct cp_wcp_r45_remote_owner ops={&o,o_owner,o_server,o_paired,o_wired,o_transport};
 assert(cp_s4_init(&s,&stock,o.epoch,&ext)==CP_LK_OK);
 assert(cp_s4_tcp_init(&t,&s,allow,&o)==CP_LK_OK);
 int l=cp_s4_listener_open();assert(l>=0);
 int fd=connect_client();
 assert(cp_s4_listener_accept(l,&w,&t,sock_auth,&o)==CP_LK_OK);close(l);
 assert(send(fd,bytes,sizeof bytes,0)==sizeof bytes);
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,1)==CP_WCP_DENIED);
 assert(!w.attached&&t.closed&&!t.generation&&!r.bound&&!s.auth_ready);
 close(fd);
 puts("PASS coalesced unpaired CONNECT+DATA rejected before iAP2 dispatch");
}
int main(int argc,char **argv){
#ifdef MU_STOCK_COMBINED_TEST
 unified_dual=argc==2&&!strcmp(argv[1],"--dual");
#else
 (void)argc;(void)argv;
#endif
 reject_coalesced_unpaired();
 struct original o={0};
 struct cp_step04_session s={0};
 struct cp_stock_mfi stock={0};
 void *lib=dlopen(NULL,RTLD_NOW);
 uint8_t msg[64],challenge[20];
 assert(lib);
 struct cp_s4_tcp_bridge t;
 struct cp_s4_socket_io w={0};
 struct cp_wcp_r45_remote r={0};
 struct cp_wcp_r45_remote_owner ops;
 struct cp_wcp_bt_ops out;
 struct cp_wcp_autoconnect ac={0};
 int listener,client;
 const uint8_t mac[6]={2,4,6,8,10,12};
 const uint8_t connect_frame[14]={1,0,6,0,7,0,0,0,2,4,6,8,10,12};
 const uint8_t syn_marker[6]={0xff,0x55,2,0,0xee,0x10};
 const uint8_t lsp[]={1,4,0x05,0x80,0x0f,0xa0,0x01,0xf4,4,3,10,0,1};
 uint8_t iap_frame[128];size_t iap_len;
 o.epoch=8;o.gen=7;o.alive=o.published=o.paired=o.usb_idle=o.transport=1;
 memcpy(o.mac,mac,6);
 {
  const struct cp_stock_owner owner={&o,o_owner,o_stock_alive,o_owner,o_wired,o_free};
  const struct cp_s4_external ext={&o,o_owner,o_owner,o_wired,o_peer_auth,o_other};
  assert(cp_s4_init(&s,&stock,o.epoch,&ext)==CP_LK_OK);
  assert(cp_s4_prepare_stock_mfi(&s,lib,&owner)==CP_LK_OK);
  assert(!stock.bound&&!cert_calls&&!sig_calls);
 }
#ifdef MU_STOCK_COMBINED_TEST
 struct cp_cloud_pipeline cloud;cp_cloud_init(&cloud);
 if(unified_dual)assert(cp_cloud_prefer_stock_dual_band(&cloud)==CP_CLOUD_OK);
 struct cp_cloud_owner cloud_ops={
  .ctx=&o,.bt_alive=o_owner,.wired_idle=o_wired,.radio_capability=unified_caps,
  .ap_prepare=unified_ap,.ap_association=unified_radio_wait,.ap_disconnected=unified_radio_wait,
  .carplay_request_sent=unified_epoch,.si_single_owner=unified_epoch,
  .bonjour_identity_verified=unified_iface,.airplay_listener_verified=unified_listener,
  .inner_iap2_mfi_verified=unified_epoch,.media_verified=unified_media,
  .teardown_confirmed=unified_epoch,.ap_hotspot_verified=unified_radio_wait,
  .airplay_session_connected=unified_listener
 };
 assert(cp_cloud_bind_bootstrap(&cloud,&s,&unified_config,&unified_id)==CP_CLOUD_OK);
#endif
 assert(cp_s4_tcp_init(&t,&s,allow,&o)==CP_LK_OK);
 o.fd=-1;
 listener=cp_s4_listener_open();assert(listener>=0);
 assert(cp_s4_listener_accept(listener,&w,&t,sock_auth,&o)==CP_LK_BACKPRESSURE);
 client=connect_client();
 assert(cp_s4_listener_accept(listener,&w,&t,sock_auth,&o)==CP_LK_OK);
 assert(w.fd==o.fd&&w.attached);
 close(listener);listener=-1;
 puts("PASS real single-consumer 57342 listener and accepted RFCOMM transport (fixture)");
 ops=(struct cp_wcp_r45_remote_owner){&o,o_owner,o_server,o_paired,o_wired,o_transport};
 assert(cp_wcp_r45_remote_bind(&r,&w,&t,&ops)==-1); /* no CONNECT */
 /* Fragmented real TCP stream; same R14 normalized framing as R45. */
 assert(send(client,connect_frame,3,0)==3);
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,100)==CP_WCP_WAIT&&!r.bound);
 assert(send(client,connect_frame+3,11,0)==11);
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,101)==CP_WCP_WAIT&&r.bound);
 assert(ac.generation==7&&ac.state==CP_WCP_DELAY);
 assert(cp_wcp_r45_remote_ops(&r,&out)==0);
 assert(!out.stock_open_iap2&&!out.phone_iap2_sdp&&!out.stock_cancel_iap2);
 /* Original R89 bug: a plain R45 CONNECT previously reported LINK_READY
  * even though ZERO iAP2 bytes had arrived. Must remain WAIT. */
 assert(out.stock_iap2_connected(out.ctx,7)==0);
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,103)==CP_WCP_WAIT);
 assert(ac.state==CP_WCP_DELAY);
 assert(cp_s4_authenticated(&s)==0);
 /* Marker only: R44 has NOT verified a peer SYN or control session. */
 r90_send_data(client,&w,syn_marker,sizeof syn_marker,104);
 assert(s.link.phase==CP_LK_NEGOTIATE);
 assert(!s.link.have_peer_syn);
 assert(out.stock_iap2_connected(out.ctx,7)==0);
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,106)==CP_WCP_WAIT);
 /* Valid LSP/SYN still needs an ACK of our original SYN sequence 99. */
 iap_len=r90_packet(iap_frame,0x80,42,99,0,lsp,sizeof lsp);
 r90_send_data(client,&w,iap_frame,iap_len,107);
 assert(s.link.have_peer_syn&&s.link.phase==CP_LK_NEGOTIATE);
 assert(out.stock_iap2_connected(out.ctx,7)==0);
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,109)==CP_WCP_WAIT);
 /* Only a valid peer ACK transitions the R44 iAP2 link to NORMAL. */
 iap_len=r90_packet(iap_frame,0x40,42,99,0,NULL,0);
 r90_send_data(client,&w,iap_frame,iap_len,110);
 assert(s.link.phase==CP_LK_NORMAL);
 assert(out.stock_iap2_connected(out.ctx,7)==1);
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,112)==CP_WCP_WAIT);
 assert(ac.state==CP_WCP_READY);
 /* Finished iAP2 LINK does not equal original Apple MFi success. */
 assert(cp_s4_authenticated(&s)==0);
 /* The phone must complete AA00 / original certificate and application ACK. */
 r90_control_msg(msg,0xaa00,NULL,0);
 iap_len=r90_packet(iap_frame,0x40,43,99,10,msg,6);
 r90_send_data(client,&w,iap_frame,iap_len,113);
 assert(stock.bound&&stock.bt_generation==t.generation&&stock.epoch==t.epoch);
 assert(!s.pending_stock_library&&cert_calls==1&&s.auth.stage==CP_AUTH_CERT_PENDING);
 puts("PASS deferred OEM MFi binding on negotiated RFCOMM generation (fixture)");
 assert(!cp_s4_authenticated(&s));
 iap_len=r90_packet(iap_frame,0x40,43,100,0,NULL,0);
 r90_send_data(client,&w,iap_frame,iap_len,115);
 assert(s.auth.stage==CP_AUTH_AWAIT_CHALLENGE);
 for(unsigned i=0;i<20;i++)challenge[i]=(uint8_t)i;
 r90_control_msg(msg,0xaa02,challenge,20);
 iap_len=r90_packet(iap_frame,0x40,44,100,10,msg,30);
 r90_send_data(client,&w,iap_frame,iap_len,117);
 assert(sig_calls==1&&s.auth.stage==CP_AUTH_SIGNATURE_PENDING);
 assert(!cp_s4_authenticated(&s));
 iap_len=r90_packet(iap_frame,0x40,44,101,0,NULL,0);
 r90_send_data(client,&w,iap_frame,iap_len,119);
 assert(s.auth.stage==CP_AUTH_AWAIT_PEER);
 assert(!cp_s4_authenticated(&s));
 o.mfi_peer=1;
 r90_control_msg(msg,0xaa05,NULL,0);
 iap_len=r90_packet(iap_frame,0x40,45,101,10,msg,6);
 r90_send_data(client,&w,iap_frame,iap_len,121);
 assert(cp_s4_authenticated(&s));
#ifdef MU_STOCK_COMBINED_TEST
 char *launch_env[]={"PATH=/bin",NULL};
 MuSiDioCloud dio={.original={&o,unified_launch_admit,unified_launch_cleanup},
  .env=launch_env,.library="/tmp/libmu1005_review.so",.endpoint_owned=unified_endpoint_owned};
 assert(mu_si_dio_cloud_tick(&dio,&r,&w,&t,&ops,&ac,&cloud,&cloud_ops,NULL,NULL,123)==CP_CLOUD_RETRY);
 assert(cloud.started&&cloud.prefer_stock_dual_band==(unified_dual?CP_CLOUD_STOCK_DUAL_BAND:CP_CLOUD_FIRST_CONNECT_24)&&cloud.require_live_ap_refresh);
 assert(mu_si_dio_cloud_tick(&dio,&r,&w,&t,&ops,&ac,&cloud,&cloud_ops,NULL,NULL,124)==CP_CLOUD_RETRY);
 assert(mu_si_dio_cloud_tick(&dio,&r,&w,&t,&ops,&ac,&cloud,&cloud_ops,NULL,NULL,125)==CP_CLOUD_RETRY);
 assert(!unified_launch_calls&&!dio.child.launch.attempted);
 MuCprxRemoteEndpoint unrelated={0};
 assert(mu_si_dio_cloud_tick(&dio,&r,&w,&t,&ops,&ac,&cloud,&cloud_ops,&unrelated,"uap0",126)==CP_CLOUD_PROOF);
 assert(!unified_launch_calls&&!dio.child.launch.attempted);
 puts("R105303_NO_DIO_BEFORE_ASSOCIATION_OR_UNVERIFIED_ENDPOINT_PASS");
 assert(unified_ap_calls==1&&cloud.band==(unified_dual?CP_RADIO_5:CP_RADIO_24)&&!cloud.live_ap_config);
 assert(unified_dual?unified_5_queries>0:unified_5_queries==0);
 if(!unified_dual){assert(cloud.radio.cap24&&!cloud.radio.cap5);
  puts("R105353_DIRECT_FIRST24_NO_5GHZ_QUERY_OR_FALLBACK_PASS");
 }
 assert(!cloud.remote_phase&&!cp_cloud_first_session_seen(&cloud));
 if(unified_dual)puts("R105299_REAL_TCP_TO_STOCK_DUAL_BAND_OWNER_ROUTE_FIXTURE_PASS");
#else
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,123)==CP_WCP_OK);
#endif
 puts("PASS unified TCP owner tick reaches authenticated bootstrap handoff (fixture)");
 /* Unlike the original R89 test, this is a synthetic OEM certificate/MFi
  * used only to prove C code ordering, NOT an Apple authentication. */
 assert(out.stock_iap2_connected(out.ctx,6)==0);
 o.paired=0;assert(out.stock_iap2_connected(out.ctx,7)==0);
 o.paired=1;o.mfi_peer=0;assert(!cp_s4_authenticated(&s));
 o.mfi_peer=1;assert(!cp_s4_authenticated(&s)); /* owner loss is irreversible */
 o.paired=1;o.usb_idle=0;assert(out.stock_iap2_connected(out.ctx,7)==0);
 o.usb_idle=1;o.transport=0;assert(out.stock_iap2_connected(out.ctx,7)==0);
 o.transport=1;o.published=0;assert(out.stock_iap2_connected(out.ctx,7)==0);
 o.published=1;assert(out.stock_iap2_connected(out.ctx,7)==1);
 assert(cp_wcp_bt_abort(&ac,7,1)==CP_WCP_OK);
 assert(ac.state==CP_WCP_BLOCKED); /* physical USB never starts wireless */
 assert(out.stock_iap2_connected(out.ctx,7)==1); /* iAP2, NOT MFi */
 /* Genuine socket loss: even intact heap data may not authorize session. */
 o.paired=0;
 assert(cp_wcp_r45_bootstrap_tick(&r,&w,&t,&ops,&ac,130)==CP_WCP_DENIED);
 assert(!w.attached&&t.closed&&ac.state==CP_WCP_BLOCKED);
 assert(!stock.bound&&!stock.existing_library&&!stock.create_signature&&!stock.copy_certificate);
 assert(!cp_s4_authenticated(&s));
 puts("PASS established RFCOMM owner revoked before subsequent iAP2 socket pump");
 assert(out.stock_iap2_connected(out.ctx,7)==0);
 assert(cp_wcp_r45_remote_ops(&r,&out)==-1);
 cp_wcp_r45_remote_unbind(&r);
 close(client);dlclose(lib);
 puts("R90 real TCP->R44 iAP2 SYN/LSP/ACK->fixture AA00-AA05->R87: PASS");
 return 0;
}
