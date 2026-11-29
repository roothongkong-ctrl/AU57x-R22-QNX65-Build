/* SPDX-License-Identifier: GPL-3.0-only
 * R105.372: one-session DATA-only adapter between confirmed Congo framing
 * and existing normalized RF ingress. No type4, no new session creation,
 * no OEM calls beyond the existing ingress API; caller provides live IDs.
 */
#ifndef MU1005_CONGO_DATA_H
#define MU1005_CONGO_DATA_H
#include "congo_frame.h"
#include "mu1005_rf_ingress.h"
typedef struct { uint32_t connection,generation; } CongoDataMap;
/* Build a normalized frame only after caller independently established
 * the same session. A mismatched or stale ID never changes the output. */
static inline int congo_data_normalize(const CongoDataMap *m,const CongoHeader *h,
 const uint8_t *payload,AuRfWire *out){
 if(!m||!h||!payload||!out||!m->connection||!m->generation||
    h->connection!=m->connection||h->type!=2||h->flags||!h->length||
    h->length>AU_RF_MAX_DATA)return -1;
 CongoHeader normalized={2,0,h->length,m->generation};
 if(congo_header_encode(&normalized,out->bytes,sizeof out->bytes))return -1;
 for(size_t i=0;i<h->length;i++)out->bytes[8+i]=payload[i];
 out->len=8u+h->length;
 return 0;
}
static inline int congo_data_denormalize(const CongoDataMap *m,const AuRfWire *in,AuRfWire *out){
 CongoHeader h;
 if(!m||!in||!out||!m->connection||!m->generation||in->len>sizeof in->bytes||
    congo_header_decode(in->bytes,in->len,&h)||h.type!=2||h.flags||!h.length||
    h.connection!=m->generation||in->len!=8u+h.length)return -1;
 h.connection=m->connection;
 if(congo_header_encode(&h,out->bytes,sizeof out->bytes))return -1;
 for(size_t i=0;i<h.length;i++)out->bytes[8+i]=in->bytes[8+i];
 out->len=in->len;return 0;
}
#endif
