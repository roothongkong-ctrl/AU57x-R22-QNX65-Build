/* SPDX-License-Identifier: GPL-3.0-only
 * Synthetic fixture only; never installed or used as a real identity.
 */
#include "cp_omonob_session.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static unsigned rd16(const unsigned char *p){return (unsigned)p[0]*256u+p[1];}
int main(void){
 struct cp_omonob_session o={0};
 const char *ips[]={"192.0.2.1"};
 const char pk[]="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n";
 struct cp_session s={.wifi={.ssid="TEST_ONLY",.passphrase="test-only",.security=2,.channel=6},.ip_addresses=ips,.ip_address_count=1,.airplay_port=5000,.device_identifier="TEST_ONLY",.public_key=0,.source_version="320.17"};
 unsigned char buf[1024];size_t n=0,off;int found=0;
 assert(cp_omonob_session_init(&o,&s,pk,sizeof pk-1)==CP_OK);
 assert(cp_encode_start_4301(&o.value,buf,sizeof buf,&n)==CP_OK);
 assert(n>=6&&rd16(buf)==0x4040&&rd16(buf+4)==0x4301);
 for(off=6;off<n;){
  unsigned len=rd16(buf+off),id=rd16(buf+off+2);
  assert(len>=4&&len<=n-off);
  if(id==4){assert(len==69&&memcmp(buf+off+4,pk,64)==0&&buf[off+68]==0);found++;}
  off+=len;
 }
 assert(found==1);
 assert(cp_encode_wifi_5703(&o.value.wifi,buf,sizeof buf,&n)==CP_OK);
 assert(rd16(buf+4)==0x5703);
 assert(cp_omonob_session_init(&o,&s,pk,63)==CP_BAD_ARGS);
 char bad[65];memcpy(bad,pk,64);bad[4]='Z';bad[64]=0;
 assert(cp_omonob_session_init(&o,&s,bad,64)==CP_BAD_ARGS);
 /* R448 observed RAM receiver listening on 15000, not 5000.
  * Assert the transmitted 4301 port field is exactly 15000. */
 s.airplay_port=15000;
 assert(cp_omonob_session_init(&o,&s,pk,65)==CP_OK);
 assert(cp_encode_start_4301(&o.value,buf,sizeof buf,&n)==CP_OK);
 found=0;
 for(off=6;off<n;){
  unsigned len=rd16(buf+off),id=rd16(buf+off+2);
  assert(len>=4&&len<=n-off);
  if(id==2){
   assert(len==8&&buf[off+4]==0&&buf[off+5]==0&&rd16(buf+off+6)==15000);
   found++;
  }
  off+=len;
 }
 assert(found==1);
 puts("R449_RAM_RECEIVER_PORT_MATCH_15000");
 s.airplay_port=7000;
 assert(cp_omonob_session_init(&o,&s,pk,65)==CP_BAD_ARGS);
 s.airplay_port=5000;s.source_version="unknown";
 assert(cp_omonob_session_init(&o,&s,pk,65)==CP_BAD_ARGS);
 puts("R445_EXISTING_ENCODER_RECEIVER_KEY_ADAPTER_OK_FIXTURE_ONLY");
 return 0;
}
