/* SPDX-License-Identifier: GPL-3.0-only
 * R105.370: byte-level Congo framing, based on R368 pinned disassembly.
 * No socket, OEM callback, hardware or authentication operation.
 * Byte 1 is opaque; types 4/5/6 are NOT translated into R45.
 */
#ifndef MU1005_CONGO_FRAME_H
#define MU1005_CONGO_FRAME_H
#include <sys/types.h>
#include <stddef.h>
#include <stdint.h>
#define CONGO_HEADER 8u
#define CONGO_MAX_PAYLOAD 5035u
typedef struct {
 uint8_t type,flags;
 uint16_t length;
 uint32_t connection;
} CongoHeader;
static inline int congo_header_decode(const uint8_t *b,size_t n,CongoHeader *h){
 if(!b||!h||n<CONGO_HEADER)return -1;
 uint16_t len=(uint16_t)(b[2]|((uint16_t)b[3]<<8));
 if(len>CONGO_MAX_PAYLOAD)return -1;
 h->type=b[0];h->flags=b[1];h->length=len;
 h->connection=(uint32_t)b[4]|((uint32_t)b[5]<<8)|((uint32_t)b[6]<<16)|((uint32_t)b[7]<<24);
 return 0;
}
static inline int congo_header_encode(const CongoHeader *h,uint8_t *b,size_t n){
 if(!b||!h||n<CONGO_HEADER||h->length>CONGO_MAX_PAYLOAD)return -1;
 b[0]=h->type;b[1]=h->flags;b[2]=(uint8_t)h->length;b[3]=(uint8_t)(h->length>>8);
 for(unsigned i=0;i<4;i++)b[4+i]=(uint8_t)(h->connection>>(8*i));
 return 0;
}
typedef int (*CongoFrameSink)(void*,const CongoHeader*,const uint8_t*);
typedef struct {
 uint8_t bytes[CONGO_HEADER+CONGO_MAX_PAYLOAD];
 size_t used;
 int failed;
} CongoStream;
/* Caller initializes with {0}. Callbacks receive a borrowed frame, never
 * retain pointers. Callback nonzero latches failure, no automatic retries.
 * This parser does not make a frame authentic or authorize any operation. */
static inline int congo_stream_feed(CongoStream *s,const uint8_t *p,size_t n,CongoFrameSink sink,void *ctx){
 if(!s||s->failed||(!p&&n)||!sink)return -1;
 if(s->used>sizeof s->bytes){s->failed=1;return -1;}
 while(n){
  CongoHeader h;
  size_t target=CONGO_HEADER;
  if(s->used>=CONGO_HEADER){
   if(congo_header_decode(s->bytes,s->used,&h)){s->failed=1;return -1;}
   target+=h.length;
  }
  if(s->used>=target){s->failed=1;return -1;}
  size_t k=target-s->used;if(k>n)k=n;
  for(size_t i=0;i<k;i++)s->bytes[s->used+i]=p[i];
  s->used+=k;p+=k;n-=k;
  if(s->used<CONGO_HEADER)continue;
  if(congo_header_decode(s->bytes,s->used,&h)){s->failed=1;return -1;}
  if(s->used==CONGO_HEADER+h.length){
   if(sink(ctx,&h,s->bytes+CONGO_HEADER)){s->failed=1;return -1;}
   s->used=0;
  }
 }
 return 0;
}
/* Existing normalized bridge only shares the three basic frame types.
 * Restrict to the locally defined zero flags, correct lengths and explicit
 * nonzero generation. Do not infer that donor connection ID is generation,
 * or assume byte1 is reserved. No type4 ACK/connect-out conflation. */
static inline int congo_common_candidate(const CongoHeader *h){
 if(!h||h->flags||!h->connection)return 0;
 return (h->type==1&&h->length==6)||
        (h->type==2&&h->length>0)||
        (h->type==3&&h->length==0);
}
#endif
