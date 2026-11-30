/* SPDX-License-Identifier: GPL-3.0-only
 * Optional AllPlay codec backend. No network, authentication or OEM calls.
 * Original AllPlay wire.cpp/wire.h are fetched unmodified at a locked commit.
 */
extern "C" {
#include "cp_csm.h"
}
#include "iap2/wire.h"
#include <cstring>
#include <vector>
#include <exception>
using core::iap2::Params;
static bool bounded(const char *s, bool empty_ok=false) {
    return s && (empty_ok || *s) && std::strlen(s)<=1024;
}
static bool wifi_ok(const cp_wifi *w) {
    return w && bounded(w->ssid) && bounded(w->passphrase,w->security==0) && w->security<=4;
}
static int finish(uint16_t id, const Params& p, uint8_t *out,size_t cap,size_t *n) {
    auto body=p.encode();
    if(body.size()>4090 || body.size()+6>cap)return CP_OVERFLOW;
    auto frame=core::iap2::csmFrame(id,body);
    std::memcpy(out,frame.data(),frame.size());*n=frame.size();
    return CP_OK;
}
extern "C" int cp_allplay_wifi_5703(const cp_wifi *w,uint8_t *out,size_t cap,size_t *n) {
    if(n)*n=0;
    if(!n||!out||cap<6||!wifi_ok(w))return CP_BAD_ARGS;
    try {
        Params p;
        if(w->bssid6)p.bytes(0,std::vector<uint8_t>(w->bssid6,w->bssid6+6));
        p.str(1,w->ssid).str(2,w->passphrase).u8(3,w->security).u8(4,w->channel);
        return finish(0x5703,p,out,cap,n);
    } catch(const std::exception&) {return CP_OVERFLOW;}
}
extern "C" int cp_allplay_start_4301(const cp_session *s,uint8_t *out,size_t cap,size_t *n) {
    if(n)*n=0;
    if(!n||!out||cap<6||!s||!wifi_ok(&s->wifi)||!s->airplay_port||
       !bounded(s->public_key)||!bounded(s->source_version)||
       (s->device_identifier&&!bounded(s->device_identifier,true))||
       !s->ip_addresses||!s->ip_address_count||s->ip_address_count>32)return CP_BAD_ARGS;
    // Preflight sizes so upstream u16 length arithmetic cannot wrap.
    size_t total=6+4+5+5+8+5+std::strlen(s->wifi.ssid)+5+std::strlen(s->wifi.passphrase)+5+std::strlen(s->public_key)+5+std::strlen(s->source_version);
    if(s->device_identifier)total+=5+std::strlen(s->device_identifier);
    for(size_t i=0;i<s->ip_address_count;i++){
        if(!bounded(s->ip_addresses[i]))return CP_BAD_ARGS;
        total+=5+std::strlen(s->ip_addresses[i]);
    }
    if(total>4096||total>cap)return CP_OVERFLOW;
    try {
        Params w,p;
        w.str(0,s->wifi.ssid).str(1,s->wifi.passphrase).u8(2,s->wifi.channel);
        for(size_t i=0;i<s->ip_address_count;i++)w.str(3,s->ip_addresses[i]);
        w.u8(4,s->wifi.security);
        p.group(1,w).u32(2,s->airplay_port);
        if(s->device_identifier)p.str(3,s->device_identifier);
        p.str(4,s->public_key).str(5,s->source_version);
        return finish(0x4301,p,out,cap,n);
    } catch(const std::exception&) {return CP_OVERFLOW;}
}
