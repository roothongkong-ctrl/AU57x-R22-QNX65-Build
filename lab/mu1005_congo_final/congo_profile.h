/* SPDX-License-Identifier: GPL-3.0-only
 * Congo-style exact build selection, not a new Bluetooth implementation.
 * Hashes identify the original target; they do not establish live ownership.
 */
#ifndef MU1005_CONGO_PROFILE_H
#define MU1005_CONGO_PROFILE_H
#include <stddef.h>
#include <string.h>
typedef struct {
 const char *name;
 const char *sha256;
} MuCongoImagePin;
typedef struct {
 const char *firmware;
 const MuCongoImagePin *images;
 size_t image_count;
 const char *auth_device;
 const char *wifi_interface;
} MuCongoFirmwareProfile;
static const MuCongoImagePin mu1005_congo_images[]={
 {"btstack","51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566"},
 {"bluetooth","7d5ae31396f016f811e18a7255bf1311e0bfa471b2a3252a6f2eb4bd3ad04272"},
 {"dio_manager","e40b5bf9df3f96221ac01bc0484e06493e6c58e60cca32d2547939ff1d56f63c"},
 {"libairplay.so","193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5"},
 {"libiap2client.so.1","065cdb1300a30e1068e04c30213b61e233197a95109181a37fbfef843fe369b5"}
};
static const MuCongoFirmwareProfile mu1005_congo_profile={
 "MHI2_CN_AU57x_K1006_2 / MU1005",mu1005_congo_images,
 sizeof mu1005_congo_images/sizeof mu1005_congo_images[0],"/dev/i2c8","uap0"
};
/* Provider hashes exact original images from a protected OEM source;
 * no donor fingerprint overrides, no version-string-only acceptance.
 * Return the first mismatch index, never a callable address. */
typedef int (*MuCongoImageDigest)(void*,const char*,char[65]);
static inline const MuCongoFirmwareProfile*mu_congo_select_profile(
 MuCongoImageDigest digest,void*ctx,size_t*failed){
 const MuCongoFirmwareProfile*p=&mu1005_congo_profile;
 if(failed)*failed=0;
 if(!digest)return NULL;
 for(size_t i=0;i<p->image_count;i++){
  char got[65]={0};
  if(strlen(p->images[i].sha256)!=64||
     digest(ctx,p->images[i].name,got)!=1||got[64]!=0||
     memcmp(got,p->images[i].sha256,64)){
   if(failed)*failed=i+1;
   return NULL;
  }
 }
 return p;
}
#endif
