/* Disposable guest diagnostic copy. Never use on a vehicle. */
#include "ipod_transport_btstream.c"
#include <stdio.h>
static int observed_init(struct ipod_transport_v2 *self,const char *base,const char *opts){
 printf("R468_STOCK_TRANSPORT_INIT_CALLED pid=%d\n",(int)getpid());fflush(stdout);
 int rc=btstream_init(self,base,opts);
 printf("R468_STOCK_TRANSPORT_INIT_RETURN rc=%d\n",rc);fflush(stdout);
 return rc;
}
__attribute__((constructor)) static void instrument(void){
 bt_transport.init=observed_init;
 printf("R468_DIAGNOSTIC_PLUGIN_LOADED pid=%d\n",(int)getpid());fflush(stdout);
}
