/* Test-only synthetic fields; never deploy or use a real vehicle identity. */
#include "cp_csm.h"
#include <stdio.h>
#include <stdlib.h>
static void write_frame(const char *dir,const char *name,const unsigned char *p,size_t n){
 char path[1024];int m=snprintf(path,sizeof path,"%s/%s",dir,name);
 if(m<0||(size_t)m>=sizeof path)exit(2);
 FILE *f=fopen(path,"wb");if(!f)exit(3);
 if(fwrite(p,1,n,f)!=n||fclose(f))exit(4);
}
int main(int argc,char **argv){
 if(argc!=2)return 1;
 const char *ips[]={"192.0.2.1"};
 struct cp_session s={{"LAB-ONLY","not-a-real-password",2,11,NULL},ips,1,15000,"LAB-DEVICE","LAB-PUBLIC-IDENTITY","320.17"};
 unsigned char b[4096];size_t n=0;
 if(cp_encode_wifi_5703(&s.wifi,b,sizeof b,&n)!=CP_OK)return 5;
 write_frame(argv[1],"wifi.bin",b,n);
 if(cp_encode_start_4301(&s,b,sizeof b,&n)!=CP_OK)return 6;
 write_frame(argv[1],"start.bin",b,n);
 return 0;
}
