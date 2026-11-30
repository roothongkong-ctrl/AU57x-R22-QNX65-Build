/* SPDX-License-Identifier: GPL-3.0-only */
#include "cp_csm.h"
#include <stdio.h>
#include <assert.h>
static void save(const char *p,const uint8_t *b,size_t n){
    FILE *f=fopen(p,"wb");assert(f);assert(fwrite(b,1,n,f)==n);assert(!fclose(f));
}
int main(void){
    const char *ips[]={"192.0.2.1"};
    struct cp_session s={{"fixture","fixture-pass",2,11,0},ips,1,15000,0,"fixture-public-key","320.17"};
    uint8_t b[4096];size_t n=0;
    assert(cp_encode_wifi_5703(&s.wifi,b,sizeof b,&n)==CP_OK);save("output/wifi5703.bin",b,n);
    s.wifi.security=3;
    assert(cp_encode_start_4301(&s,b,sizeof b,&n)==CP_OK);save("output/start4301.bin",b,n);
}
