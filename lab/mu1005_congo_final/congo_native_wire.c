#include "congo_native_wire.h"
#include "native_binding.h"
/* A concrete ARM link from original resident binder to the new transport.
 * Actual stock owner and exact daemon proof still supplied by caller. */
int mu_congo_native_inbound_attach(const MuBtOwner*o,int fd,CongoNativeWire*w){
 if(!o||!w||w->initialized||congo_native_witness(w,fd)!=1)return -1;
 return mu_bt_native_attach_wire(o,fd,congo_native_witness,congo_native_wire_step,w);
}

/* Existing original owner dispatch adopts the exact prepared socket. */
int mu_congo_native_wire_adopt(const MuBtOwner*o,int fd,int(*verified)(void*,int),void*ctx){
 CongoNativeWire*w=ctx;
 if(!w||w->initialized||!verified||verified(ctx,fd)!=1||congo_native_witness(w,fd)!=1)return -1;
 return mu_bt_native_attach_wire(o,fd,verified,congo_native_wire_step,w);
}
