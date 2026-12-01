/* SPDX-License-Identifier: GPL-3.0-only
 * Configuration-only host regression; no real auth or native owner. */
#include "cp_step04_session.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int unavailable(void *p,uint32_t e,uint32_t g,struct cp_oem_assertions *o){
 (void)p;(void)e;(void)g;(void)o;return 0;
}
int main(int argc,char **argv){
 struct cp_step04_session s={0};s.epoch=1;
 const char *ips[]={"192.0.2.1"};
 const char key[]="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 struct cp_session cfg={.wifi={.ssid="TEST_ONLY",.passphrase="test-only",.security=2,.channel=6},.ip_addresses=ips,.ip_address_count=1,.airplay_port=15000,.device_identifier="TEST_ONLY",.public_key=key,.source_version="320.17"};
 assert(argc==2);
 if(!strcmp(argv[1],"security")){
   cfg.wifi.security=5;
   assert(cp_s4_bind_wireless(&s,&cfg,unavailable,NULL)==CP_LK_BAD);
   assert(!s.wireless_bound&&!s.wireless.session);
   cfg.wifi.security=2;cfg.wifi.passphrase="";
   assert(cp_s4_bind_wireless(&s,&cfg,unavailable,NULL)==CP_LK_BAD);
   assert(!s.wireless_bound&&!s.wireless.session);
   cfg.wifi.passphrase="test-only";
 }else if(!strcmp(argv[1],"frame")){
   static char too_long[CP_LK_FRAME_MAX+1];memset(too_long,'a',sizeof too_long-1);
   cfg.device_identifier=too_long;
   assert(cp_s4_bind_wireless(&s,&cfg,unavailable,NULL)==CP_LK_BAD);
   assert(!s.wireless_bound&&!s.wireless.session);
   cfg.device_identifier="TEST_ONLY";
   cfg.public_key=NULL;
   assert(cp_s4_bind_wireless(&s,&cfg,unavailable,NULL)==CP_LK_BAD);
   assert(!s.wireless_bound&&!s.wireless.session);
   cfg.public_key=key;
 }else return 2;
 assert(cp_s4_bind_wireless(&s,&cfg,unavailable,NULL)==CP_LK_OK);
 assert(s.wireless_bound&&s.wireless.session==&cfg);
 assert(cp_s4_wireless_pump(&s)==CP_WL_NOT_READY);
 printf("R607_CONFIG_PREFLIGHT_PASS %s\n",argv[1]);return 0;
}
