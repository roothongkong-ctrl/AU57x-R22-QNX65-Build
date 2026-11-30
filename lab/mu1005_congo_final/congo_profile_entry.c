#include "congo_first_start.h"
int mu_congo_first_begin_auto(MuCongoFirstStart*s,
 const MuCongoDaemonConfig*c,const MuBtNotifyBinding*n,
 const MuBtQueuePulseBinding*q,unsigned ticks,uint64_t now,
 MuCongoImageDigest digest,void*ctx,size_t*failed){
 if(!mu_congo_select_profile(digest,ctx,failed))return -1;
 return mu_congo_first_begin(s,c,n,q,ticks,now);
}
