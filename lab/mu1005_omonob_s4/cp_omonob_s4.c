/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#include "cp_omonob_s4.h"
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
int cp_omonob_bind_s4(struct cp_step04_session *s,struct cp_omonob_session *out,
 const struct cp_session *live,int fd,
 int (*proof)(void *,uint32_t,uint32_t,struct cp_oem_assertions *),void *ctx){
 struct stat before,after;
 char key[67];size_t n=0;
 if(!s||!out||!live||!proof||fd<0||!s->epoch||s->wireless_bound||
    s->link.phase!=CP_LK_IDLE||live==&out->value||
    fstat(fd,&before)||!S_ISREG(before.st_mode)||
    before.st_size<64||before.st_size>66)return CP_LK_BAD;
 if(s->identity&&(!s->identity->wireless_ssid||!live->wifi.ssid||
    strcmp(s->identity->wireless_ssid,live->wifi.ssid)))return CP_LK_BAD;
 while(n<sizeof key){
  ssize_t k=pread(fd,key+n,sizeof key-n,(off_t)n);
  if(k<0&&errno==EINTR)continue;
  if(k<0)return CP_LK_BAD;
  if(!k)break;
  n+=(size_t)k;
 }
 if(fstat(fd,&after)||before.st_dev!=after.st_dev||before.st_ino!=after.st_ino||
    before.st_size!=after.st_size||before.st_mtime!=after.st_mtime||
    n!=(size_t)before.st_size)return CP_LK_BAD;
 if(cp_omonob_session_init(out,live,key,n)!=CP_OK)return CP_LK_BAD;
 return cp_s4_bind_wireless(s,&out->value,proof,ctx);
}
