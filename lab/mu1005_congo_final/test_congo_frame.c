#include "congo_frame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { unsigned count; CongoHeader last; unsigned first; } Capture;
static int sink(void *p,const CongoHeader *h,const uint8_t *b){
 Capture *c=p;c->count++;c->last=*h;c->first=h->length?b[0]:0;return 0;
}
static int reject(void*p,const CongoHeader*h,const uint8_t*b){(void)p;(void)h;(void)b;return -1;}
int main(void){
 uint8_t raw[17]={2,0,1,0,0x78,0x56,0x34,0x12,'X',3,0,0,0,0x78,0x56,0x34,0x12};
 for(size_t cut=0;cut<=sizeof raw;cut++){
  CongoStream s={0};Capture c={0};
  assert(!congo_stream_feed(&s,raw,cut,sink,&c));
  assert(!congo_stream_feed(&s,raw+cut,sizeof raw-cut,sink,&c));
  assert(c.count==2&&c.last.type==3&&c.last.connection==0x12345678&&s.used==0);
 }
 CongoHeader h={4,0,6,7};uint8_t header[8];
 assert(!congo_header_encode(&h,header,sizeof header));
 assert(!congo_common_candidate(&h));
 h.type=2;h.flags=9;assert(!congo_common_candidate(&h));
 assert(!congo_header_encode(&h,header,sizeof header));
 CongoHeader copy;assert(!congo_header_decode(header,8,&copy)&&copy.flags==9&&copy.connection==7);
 h.flags=0;assert(congo_common_candidate(&h));
 h.length=CONGO_MAX_PAYLOAD;uint8_t max[CONGO_HEADER+CONGO_MAX_PAYLOAD]={0};
 assert(!congo_header_encode(&h,max,sizeof max));max[8]='Y';
 CongoStream s={0};Capture c={0};
 for(size_t i=0;i<sizeof max;i++)assert(!congo_stream_feed(&s,max+i,1,sink,&c));
 assert(c.count==1&&c.last.length==CONGO_MAX_PAYLOAD&&c.first=='Y');
 max[2]=0xff;max[3]=0xff;assert(congo_stream_feed(&s,max,8,sink,&c)==-1&&s.failed);
 assert(congo_stream_feed(&s,raw,sizeof raw,sink,&c)==-1);
 CongoStream q={0};assert(congo_stream_feed(&q,raw,9,reject,0)==-1&&q.failed);
 puts("R105370_CONGO_HEADER_FRAGMENT_COALESCE_BOUNDARY_PASS");
 return 0;
}
