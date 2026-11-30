/* Host-only test for exact positive proofs; never a real OEM authentication. */
#include "cp_oem_boundary.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned sent;
static int sender(void*ctx,const uint8_t*f,size_t n){(void)ctx;assert(f&&n>=6);sent++;return 0;}
static const uint8_t wifi[]={0x40,0x40,0,6,0x57,2};
static const uint8_t available[]={0x40,0x40,0,15,0x43,0,0,9,0,1,0,5,0,0,1};
int main(int argc,char**argv){
 assert(argc==2);
 const char*ips[]={"192.0.2.9"};
 struct cp_session config={0};
 config.wifi.ssid="TEST_ONLY";config.wifi.passphrase="fake-password";
 config.wifi.security=2;config.wifi.channel=11;config.ip_addresses=ips;config.ip_address_count=1;
 config.airplay_port=5000;config.device_identifier="fixture";config.public_key="TEST_ONLY";
 config.source_version="host-test";
 struct cp_wireless w;struct cp_oem_assertions p={1,1,1,1,1,0};
 const int invalid[]={-1,0,2};
 if(!strcmp(argv[1],"auth")||!strcmp(argv[1],"wifi")){
  int*flags[2];
  if(!strcmp(argv[1],"auth")){flags[0]=&p.verified_mfi;flags[1]=&p.verified_control_session;}
  else{flags[0]=&p.live_hotspot;flags[1]=&p.sole_dio_owner;}
  for(int i=0;i<2;i++)for(int j=0;j<3;j++){
   cp_wireless_init(&w,&config,sender,NULL);
   assert(cp_oem_dispatch(&w,&p,wifi,sizeof wifi)==CP_WL_OK);
   unsigned before=sent;*flags[i]=invalid[j];
   assert(cp_oem_dispatch(&w,&p,wifi,sizeof wifi)==CP_WL_NOT_READY);
   assert(sent==before&&!w.authenticated&&!w.hotspot_ready&&!w.airplay_ready);
   *flags[i]=1;
  }
 }else if(!strcmp(argv[1],"receiver")){
  for(int i=0;i<3;i++){
   cp_wireless_init(&w,&config,sender,NULL);
   p.network_airplay_ready=invalid[i];unsigned before=sent;
   assert(cp_oem_dispatch(&w,&p,available,sizeof available)==CP_WL_NOT_READY);
   assert(sent==before&&!w.airplay_ready);
   p.network_airplay_ready=1;
   assert(cp_oem_dispatch(&w,&p,available,sizeof available)==CP_WL_OK);
   assert(sent==before+1);
  }
 }else{
  assert(!strcmp(argv[1],"state"));
  for(int i=0;i<3;i++){
   cp_wireless_init(&w,&config,sender,NULL);
   w.authenticated=w.hotspot_ready=w.airplay_ready=w.availability_seen=w.wireless_available=1;
   unsigned before=sent;w.authenticated=invalid[i];
   assert(cp_wireless_start_if_ready(&w)==CP_WL_NOT_READY);
   w.authenticated=1;w.hotspot_ready=invalid[i];
   assert(cp_wireless_start_if_ready(&w)==CP_WL_NOT_READY);
   w.hotspot_ready=1;w.airplay_ready=invalid[i];
   assert(cp_wireless_start_if_ready(&w)==CP_WL_NOT_READY);
   w.airplay_ready=1;w.availability_seen=invalid[i];
   assert(cp_wireless_start_if_ready(&w)==CP_WL_NOT_READY);
   assert(sent==before);
   w.availability_seen=1;
   assert(cp_wireless_start_if_ready(&w)==CP_WL_OK);
   p.wired_active=invalid[i]==0?1:invalid[i];before=sent;
   assert(cp_oem_dispatch(&w,&p,wifi,sizeof wifi)==CP_WL_NOT_READY);
   assert(sent==before);
   p.wired_active=0;
  }
 }
 printf("R488_EXACT_PROOF_PASS %s TEST_ONLY\n",argv[1]);return 0;
}
