/* SPDX-License-Identifier: GPL-3.0-only
 * One-shot parked-vehicle observation, not a lease or authorization.
 * No debug stop, injection, raw memory dump, or native SDK calls.
 */
#define _FILE_OFFSET_BITS 64
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/procfs.h>
#include <sys/mman.h>
#include <devctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bt_startup_snapshot.h"
#include "bt_owner_identity.h"
#include "sha256.h"

typedef struct {int fd;procfs_mapinfo map[1024];unsigned reads;} Reader;
static int stock_path(const char *p){
 return !strcmp(p,"/eso/bin/apps/btstack")||!strcmp(p,"/mnt/app/eso/bin/apps/btstack");
}
static int digest_stock_fd(int fd){
 static const char want[]="51ecbd44c3581bd69f01ed5bdc053ba28ccc6fef3bf1bd4c3a8f010898ab0566";
 static const char hex[]="0123456789abcdef";
 unsigned char buf[8192],hash[32];char got[65];sha256_ctx h;
 struct stat a,b;
 if(lseek(fd,0,SEEK_SET)!=0)return 0;
 int ok=0;ssize_t n;size_t total=0;
 if(fstat(fd,&a)||!S_ISREG(a.st_mode)||a.st_size<=0||a.st_size>16000000){puts("BT_IDENTITY_FILE_METADATA_REJECT");goto done;}
 sha256_init(&h);
 while((n=read(fd,buf,sizeof buf))>0){total+=(size_t)n;if(total>(size_t)a.st_size)goto done;sha256_update(&h,buf,(size_t)n);}
 if(n!=0||total!=(size_t)a.st_size||fstat(fd,&b)||a.st_size!=b.st_size||a.st_ino!=b.st_ino||a.st_dev!=b.st_dev||a.st_mtime!=b.st_mtime||a.st_ctime!=b.st_ctime)goto done;
 sha256_final(&h,hash);for(unsigned i=0;i<32;i++){got[2*i]=hex[hash[i]>>4];got[2*i+1]=hex[hash[i]&15];}got[64]=0;ok=!strcmp(got,want);
done: printf("BT_IDENTITY_FILE_HASH_MATCH=%d\n",ok);return ok;
}
static int relative_stock_name(const char*p){
 const char*tail=strrchr(p,'/');tail=tail?tail+1:p;
 return p[0]&&p[0]!='/'&&!strcmp(tail,"btstack");
}
static int executable_path(int fd,char *p,size_t cap){
 union {procfs_debuginfo info;unsigned char storage[sizeof(procfs_debuginfo)+1024];} d;
 memset(&d,0,sizeof d);
 int rc=devctl(fd,DCMD_PROC_MAPDEBUG_BASE,&d,sizeof d,NULL);
 if(rc!=EOK){printf("BT_IDENTITY_MAPDEBUG_ERROR=%d\n",rc);return 0;}
 size_t off=(size_t)((char*)d.info.path-(char*)&d);
 if(off>=sizeof d)return 0;
 const char *s=(char*)&d+off;
 const char *end=memchr(s,0,sizeof d-off);
 if(!end||(size_t)(end-s)>=cap){puts("BT_IDENTITY_MAP_PATH_INVALID");return 0;}
 if(!stock_path(s)&&!relative_stock_name(s)){
  const char *tail=strrchr(s,'/');tail=tail?tail+1:s;
  printf("BT_IDENTITY_MAP_PATH_REJECT basename_matches=%d absolute=%d\n",!strcmp(tail,"btstack"),s[0]=='/');
  return 0;
 }
 puts(stock_path(s)?"BT_IDENTITY_MAP_PATH_OK":"BT_IDENTITY_RELATIVE_NAME_ONLY");
 memcpy(p,s,(size_t)(end-s)+1);return 1;
}
static int mapped(Reader*r,uint32_t a,size_t n,int rx){
 int count=0;
 if(devctl(r->fd,DCMD_PROC_MAPINFO,r->map,sizeof r->map,&count)!=EOK||count<=0||count>=1024)return 0;
 for(int i=0;i<count;i++){
  const procfs_mapinfo*m=&r->map[i];uint64_t start=m->vaddr,len=m->size;
  if((m->flags&PROT_READ)&&(!rx||((m->flags&PROT_EXEC)&&!(m->flags&PROT_WRITE)))&&!(m->flags&PROT_NOCACHE)&&!(m->flags&MAP_PHYS)&&
      (uint64_t)a>=start&&(uint64_t)a-start<len&&n<=len-((uint64_t)a-start))return 1;
 }
 return 0;
}
static int readable(Reader*r,uint32_t a,size_t n){return mapped(r,a,n,0);}
static uint32_t le32(const unsigned char*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned le16(const unsigned char*p){return (unsigned)p[0]|(unsigned)p[1]<<8;}
static int at(int fd,uint64_t pos,void*p,size_t n){
 off_t offset=(off_t)pos;
 return offset>=0&&(uint64_t)offset==pos&&lseek(fd,offset,SEEK_SET)==offset&&read(fd,p,n)==(ssize_t)n;
}
/* A relative MAPDEBUG name does NOT identify an executable by itself.
 * Never open that name. Compare all file-backed RX PT_LOAD bytes of the
 * fixed, hash-pinned absolute reference against actual nonwritable mapped
 * executable pages, without dumping data or taking a process stop/lease.
 * This is only a code match observation, not full process authority. */
static int match_rx(Reader*r,int fd){
 unsigned char h[52],ph[32],file[4096],mem[4096];struct stat a,b;
 if(fstat(fd,&a)||!at(fd,0,h,sizeof h)||memcmp(h,"\177ELF\1\1",6)||le16(h+16)!=2||le16(h+18)!=40||le16(h+42)!=32)return 0;
 uint32_t table=le32(h+28);unsigned count=le16(h+44),segments=0;size_t total=0;
 if(!count||count>64||(uint64_t)table+count*32u>(uint64_t)a.st_size)return 0;
 for(unsigned i=0;i<count;i++){
  if(!at(fd,(uint64_t)table+i*32u,ph,sizeof ph))return 0;
  uint32_t type=le32(ph),off=le32(ph+4),va=le32(ph+8),len=le32(ph+16),flags=le32(ph+24);
  if(type!=1||!(flags&1u))continue;
  if((flags&2u)||!(flags&4u)||!len||(uint64_t)off+len>(uint64_t)a.st_size||(uint64_t)va+len>UINT64_C(0x100000000)||len>16000000u-total)return 0;
  ++segments;
  for(uint32_t done=0;done<len;){
   uint32_t address=va+done;size_t n=len-done,room=4096u-(address&4095u);
   if(n>room)n=room;
   if(!mapped(r,address,n,1)||!at(fd,(uint64_t)off+done,file,n)||!at(r->fd,address,mem,n)||memcmp(file,mem,n))return 0;
   done+=(uint32_t)n;total+=n;
  }
 }
 memset(mem,0,sizeof mem);memset(file,0,sizeof file);
 if(fstat(fd,&b)||a.st_size!=b.st_size||a.st_dev!=b.st_dev||a.st_ino!=b.st_ino||a.st_mtime!=b.st_mtime||a.st_ctime!=b.st_ctime)return 0;
 return segments>0&&total>0&&digest_stock_fd(fd);
}
/* Only used by the two existing pinned snapshot readers. No arbitrary
 * caller addresses, no writes, no output of memory, no repeated polling. */
static int read_observation(void*ctx,uint32_t a,void*out,size_t n){
 Reader*r=ctx;unsigned char b[256];off_t pos=(off_t)a;
 if(!out||!a||!n||n>sizeof b||++r->reads>160||(uint64_t)a+n>UINT64_C(0x100000000)||
    pos<0||(uint64_t)pos!=a||!readable(r,a,n))return 0;
 if(lseek(r->fd,pos,SEEK_SET)!=pos||read(r->fd,b,n)!=(ssize_t)n||!readable(r,a,n))return 0;
 memcpy(out,b,n);memset(b,0,sizeof b);return 1;
}
int main(int argc,char**argv){
 if(argc!=2||!argv[1][0]||strspn(argv[1],"0123456789")!=strlen(argv[1])||strlen(argv[1])>10)return 2;
 char path[64],exe[128],again[128];char*end;unsigned long pid=strtoul(argv[1],&end,10);
 if(*end||pid<2||pid>2147483647ul)return 2;
 snprintf(path,sizeof path,"/proc/%lu/as",pid);
 Reader*r=calloc(1,sizeof *r);if(!r)return 2;
 r->fd=open(path,O_RDONLY|O_NONBLOCK);if(r->fd<0){puts("BTSTACK_PROC_UNAVAILABLE");free(r);return 2;}
 int identity=0,rx=0;
 if(executable_path(r->fd,exe,sizeof exe)){
  const int absolute=stock_path(exe);
  const char*reference=absolute?exe:"/eso/bin/apps/btstack";
  int fd=open(reference,O_RDONLY|O_NONBLOCK);
  if(fd<0&&!absolute)fd=open("/mnt/app/eso/bin/apps/btstack",O_RDONLY|O_NONBLOCK);
  if(fd<0)printf("BT_IDENTITY_FILE_OPEN_ERROR=%d\n",errno);
  else {
   if(digest_stock_fd(fd)){
    if(absolute)identity=1;
    else rx=match_rx(r,fd);
   }
   close(fd);
  }
 }
 int anchors=0,started=0,libs=0,ao=0,stable=0;
 uint32_t service=0,u=0,m=0;MuBtThreadIdentity t={0};
 if(identity||rx){
  anchors=mu_bt_sdk_lifecycle_sites(read_observation,r);
  if(anchors){
   service=mu_bt_sdk_service_address(read_observation,r);started=service!=0;
   if(started){
    libs=mu_bt_library_biases(read_observation,r,&u,&m);
    if(libs)ao=mu_bt_osapi_target(m,read_observation,r,&t);
    if(ao)stable=mu_bt_osapi_identity_matches(&t,t.tid,read_observation,r)&&mu_bt_sdk_service_address(read_observation,r)==service;
   }
  }
 }
 if((identity||rx)&&(!executable_path(r->fd,again,sizeof again)||strcmp(exe,again))){puts("BT_IDENTITY_PATH_CHANGED");identity=rx=anchors=started=libs=ao=stable=0;}
 printf("BTSTACK_REFERENCE_RX_MATCH=%d\n",rx);
 printf("BTSTACK_EXACT_STOCK=%d\nBTSTACK_LIFECYCLE_ANCHORS=%d\nBTSTACK_SERVICE_STARTED=%d\nBTSTACK_LIBRARY_ANCHORS=%d\nBTSTACK_AO_IDENTIFIED=%d\nBTSTACK_SNAPSHOT_STABLE=%d\n",identity,anchors,started,libs,ao,stable);
 puts("OBSERVATION_ONLY_NO_OWNER_LEASE_NO_INSTALL");close(r->fd);free(r);return (identity||rx)?0:2;
}
