/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cp_allplay_codec.h"
int main(void){
    const char *ips[]={"192.0.2.1","fe80::1"};
    uint8_t mac[]={2,1,2,3,4,5},a[4096],b[4096];
    size_t x=0,y=0;
    unsigned count=0;
    for(unsigned sec=0;sec<5;sec++)for(unsigned ch=0;ch<2;ch++)for(unsigned opt=0;opt<2;opt++){
        struct cp_session s={{"fixture",sec?"fixture-pass":"",sec,ch?36:11,opt?mac:0},ips,opt?2:1,15000,opt?"fixture-device":0,"fixture-public-key","320.17"};
        assert(cp_encode_wifi_5703(&s.wifi,a,sizeof a,&x)==CP_OK);
        assert(cp_allplay_wifi_5703(&s.wifi,b,sizeof b,&y)==CP_OK&&x==y&&!memcmp(a,b,x));
        assert(cp_encode_start_4301(&s,a,sizeof a,&x)==CP_OK);
        assert(cp_allplay_start_4301(&s,b,sizeof b,&y)==CP_OK&&x==y&&!memcmp(a,b,x));
        assert(cp_allplay_start_4301(&s,b,x-1,&y)==CP_OVERFLOW&&y==0);
        count+=2;
    }
    struct cp_wifi bad={"","x",2,11,0};
    assert(cp_allplay_wifi_5703(&bad,b,sizeof b,&y)==CP_BAD_ARGS&&y==0);
    printf("ALLPLAY_CODEC_MATCH_CASES=%u\n",count);
}
