/* Independent software-policy integration only. No device or vendor auth. */
#include "cp_session_handoff.h"
#include "cp_radio_policy.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
 assert(argc==3);int stage=atoi(argv[1]);assert(stage>=1&&stage<=7);
 struct cp_handoff h; struct cp_radio_policy r;
 cp_ho_init(&h);cp_radio_init(&r);
 assert(cp_ho_begin(&h,1)==CP_HO_OK);
 assert(cp_radio_begin(&r,1,1,1,1,1)==CP_RADIO_OK);
 for(int i=1;i<=stage;i++){
  if(i==3){
   enum cp_radio_band band;
   assert(cp_radio_select(&r,1,1,&band)==CP_RADIO_OK);
   assert(cp_radio_connect_requested(&r,1,1)==CP_RADIO_OK);
   assert(cp_radio_association_result(&r,1,1,1,band,0)==CP_RADIO_OK);
  }
  assert(cp_ho_signal(&h,1,(enum cp_ho_event)i,1)==CP_HO_OK);
 }
 assert((int)h.phase==stage);
 if(!strcmp(argv[2],"owner")){
  for(int evidence=-2;evidence<=2;evidence++){
   if(evidence==1)continue;
   assert(cp_ho_signal(&h,1,CP_HO_EV_FAILURE,evidence)==CP_HO_MISSING_OWNER);
   assert((int)h.phase==stage);
  }
  assert(cp_ho_signal(&h,2,CP_HO_EV_FAILURE,1)==CP_HO_STALE);
  assert((int)h.phase==stage);
  assert(cp_ho_signal(&h,1,CP_HO_EV_FAILURE,1)==CP_HO_OK);
  assert(h.phase==CP_HO_TEARDOWN);
  assert(cp_radio_revoke(&r,1,0)==CP_RADIO_OK);
 }else{
  assert(!strcmp(argv[2],"wired"));
  assert(cp_ho_wired_takeover(&h,1)==CP_HO_OK);
  assert(h.phase==CP_HO_TEARDOWN);
  assert(cp_radio_revoke(&r,1,1)==CP_RADIO_OK);
  assert(cp_ho_signal(&h,1,CP_HO_EV_MEDIA_CONFIRMED,1)==CP_HO_BLOCKED);
  assert(cp_ho_wired_release(&h,1)==CP_HO_OK);
 }
 assert(!cp_ho_media_ready(&h));
 assert(cp_ho_begin(&h,2)==CP_HO_OUT_OF_ORDER);
 assert(cp_radio_new_epoch_ready(&r,1,0)==CP_RADIO_NO_OWNER);
 assert(cp_ho_signal(&h,1,CP_HO_EV_TEARDOWN_CONFIRMED,1)==CP_HO_OK);
 assert(cp_radio_new_epoch_ready(&r,1,1)==CP_RADIO_OK);
 assert(cp_ho_begin(&h,2)==CP_HO_OK);
 assert(cp_radio_begin(&r,2,1,0,1,1)==CP_RADIO_OK);
 assert(cp_ho_signal(&h,1,CP_HO_EV_BT_CONNECTED,1)==CP_HO_STALE);
 enum cp_radio_band band;
 assert(cp_radio_select(&r,2,1,&band)==CP_RADIO_OK&&band==CP_RADIO_24);
 printf("R485_POLICY_BOUNDARY_PASS stage=%d mode=%s TEST_ONLY\n",stage,argv[2]);
 return 0;
}
