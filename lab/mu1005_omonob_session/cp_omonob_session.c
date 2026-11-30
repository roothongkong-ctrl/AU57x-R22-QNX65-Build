/* SPDX-License-Identifier: GPL-3.0-only */
#include "cp_omonob_session.h"
#include <string.h>
static int hexchar(unsigned char ch){
 return (ch>='0'&&ch<='9')||(ch>='a'&&ch<='f')||(ch>='A'&&ch<='F');
}
int cp_omonob_session_init(struct cp_omonob_session *out,
 const struct cp_session *live,const char *pk,size_t n){
 size_t i;char key[65];struct cp_session current;
 if(!out||!live||!pk||live==&out->value)return CP_BAD_ARGS;
 /* Keep the original 5000 path and the observed isolated R448 15000 path.
  * Caller must prove the actual live port; neither constant implies readiness. */
 if((live->airplay_port!=5000&&live->airplay_port!=15000)||!live->source_version||
    strcmp(live->source_version,"320.17")||
    !live->device_identifier||!live->device_identifier[0]||
    !live->wifi.ssid||!live->wifi.ssid[0]||!live->wifi.passphrase||
    !live->wifi.channel||!live->ip_addresses||!live->ip_address_count||
    live->ip_address_count>32)return CP_BAD_ARGS;
 for(i=0;i<live->ip_address_count;i++)
  if(!live->ip_addresses[i]||!live->ip_addresses[i][0])return CP_BAD_ARGS;
 if(n==65&&pk[64]=='\n')n=64;
 else if(n==66&&pk[64]=='\r'&&pk[65]=='\n')n=64;
 if(n!=64)return CP_BAD_ARGS;
 for(i=0;i<n;i++)if(!hexchar((unsigned char)pk[i]))return CP_BAD_ARGS;
 memcpy(key,pk,64);key[64]=0;
 current=*live;
 memcpy(out->public_key,key,sizeof key);
 out->value=current;out->value.public_key=out->public_key;
 return CP_OK;
}
