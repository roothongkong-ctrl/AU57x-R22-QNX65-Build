#include "congo_owner_session.h"
#include <assert.h>
#include <stdio.h>
static unsigned opens,maps;static int allowed=1,wire_idle=1,bond=1;
static const uint8_t sdkpeer[6]={6,5,4,3,2,1};
static int map(void*ctx,uint32_t g,const uint8_t p[6],uint8_t out[6]){
 (void)ctx;maps++;if(!allowed||g!=3||memcmp(p,"\x01\x02\x03\x04\x05\x06",6))return 0;
 memcpy(out,sdkpeer,6);return 1;
}
static int idle(void*p){(void)p;return wire_idle;}
static int snap(void*p,uint32_t g,MuStockIap2Request*out){
 (void)p;*out=(MuStockIap2Request){.generation=g,.handler=4,.descriptor=8,.scn=3,.profile=4};
 memcpy(out->peer,sdkpeer,6);return 1;
}
static int rd(void*p,uint32_t a,void*out,size_t n){(void)p;(void)a;(void)out;(void)n;return 0;}
static int cert(void*p,uint32_t h){(void)p;return h==4;}
static int client(void*p,uint32_t h,uint32_t r,uint32_t d,unsigned s,unsigned pr){(void)p;(void)h;(void)r;(void)d;(void)s;(void)pr;return 1;}
/* Only original hardware boundaries are fixtures. Link the actual stock snapshot/open-peer source. */
int mu38_stock_bond_present(const uint8_t p[6],int(*r)(void*,uint32_t,void*,size_t),void*ctx){(void)r;(void)ctx;return bond&&!memcmp(p,sdkpeer,6);}
int mu1005_rf_client_open(const MuRfClientOwner*o,uint32_t h,const uint8_t p[6],uint32_t d,unsigned s,unsigned pr){(void)o;assert(h==4&&d==8&&s==3&&pr==4&&!memcmp(p,sdkpeer,6));opens++;return CP_WCP_OPEN_PENDING;}
static int test_connect(void){
 uint8_t p[6]={1,2,3,4,5,6};CongoHeader h={4,0,6,0};CongoConnect s={3,0};
 MuStockIap2 stock={.rf={.cmgr={.read_live=rd,.certify=cert},.client_ready=client},.snapshot=snap,.wired_idle=idle};
 assert(congo_connect_dispatch(&s,&h,p,&stock,map,0)==CP_WCP_OPEN_PENDING&&opens==1);
 assert(congo_connect_dispatch(&s,&h,p,&stock,map,0)==CP_WCP_OPEN_REJECTED&&opens==1);
 s=(CongoConnect){3,0};h.connection=1;assert(congo_connect_dispatch(&s,&h,p,&stock,map,0)==CP_WCP_OPEN_REJECTED&&!s.attempted);
 h.connection=0;allowed=0;assert(congo_connect_dispatch(&s,&h,p,&stock,map,0)==CP_WCP_OPEN_REJECTED&&!s.attempted);
 allowed=1;wire_idle=0;assert(congo_connect_dispatch(&s,&h,p,&stock,map,0)==CP_WCP_OPEN_REJECTED&&opens==1);
 s=(CongoConnect){3,0};wire_idle=1;bond=0;assert(congo_connect_dispatch(&s,&h,p,&stock,map,0)==CP_WCP_OPEN_REJECTED&&opens==1);
 bond=1;uint8_t wrong[6]={1,1,1,1,1,1};assert(mu_stock_iap2_open_peer(&stock,3,wrong)==CP_WCP_OPEN_REJECTED&&opens==1);
 puts("R105376_TYPE4_TO_STOCK_SNAPSHOT_OPEN_ONCE_PASS");
 return 0;
}

static int owner=1,live=1;
static int on_owner(void*p){(void)p;return owner;}
static int link(void*p,uint32_t acl,uint32_t conn,uint32_t gen){(void)p;return live&&acl==3&&conn==7&&gen==1;}
static int tx(void*p,const uint8_t*b,size_t n){unsigned *calls=p;assert(n==3&&!memcmp(b,"abc",3));++*calls;return 0;}
int main(void){
 assert(!test_connect());
 allowed=wire_idle=bond=1;opens=0;
 MuStockIap2 stock={.rf={.cmgr={.read_live=rd,.certify=cert},.client_ready=client},.snapshot=snap,.wired_idle=idle};
 CongoOwnerOps o={.on_owner=on_owner,.wired_idle=idle,.link_matches=link,.map=map,.stock=&stock};
 CongoOwnerSession s={0};AuRfIngress rf;AuIpcStream ipc;unsigned calls=0;
 uint8_t peer[6]={6,5,4,3,2,1};
 uint8_t request[14]={4,0,6,0,0,0,0,0,1,2,3,4,5,6};
 uint8_t data[11]={2,0,3,0,7,0,0,0,'a','b','c'};
 assert(!congo_owner_init(&s,&o,3));
 owner=0;assert(congo_owner_feed(&s,request,14)==-1&&!s.revoked&&!opens);
 owner=1;assert(!congo_owner_feed(&s,request,5)&&!opens);
 assert(!congo_owner_feed(&s,request+5,9)&&opens==1&&s.pending);
 au_rf_init(&rf,tx,&calls);au_ipc_init(&ipc,&rf);
 assert(!au_rf_connected(&rf,peer)&&!au_rf_set_max_payload(&rf,32));
 live=0;assert(congo_owner_bind(&s,&ipc,7,1)==-1&&!s.data.ipc);
 live=1;assert(!congo_owner_bind(&s,&ipc,7,1));
 assert(!congo_owner_feed(&s,data,8)&&calls==0);
 assert(!congo_owner_feed(&s,data+8,3)&&calls==1);
 assert(!au_rf_send_complete(&rf,1));
 wire_idle=0;assert(congo_owner_feed(&s,data,11)==-1&&s.revoked&&ipc.failed&&calls==1);
 wire_idle=1;assert(congo_owner_feed(&s,request,14)==-1&&opens==1);
 puts("R105377_SINGLE_OWNER_TYPE4_DATA_USB_REVOCATION_PASS");
 return 0;
}
