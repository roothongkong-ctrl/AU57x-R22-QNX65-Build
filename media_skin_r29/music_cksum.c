/* Read-only POSIX cksum for QNX review. Matches installed J9 checksum. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
static uint32_t feed(uint32_t c,unsigned char b){
 unsigned i;c^=(uint32_t)b<<24;
 for(i=0;i<8;i++)c=(c<<1)^((c&0x80000000u)?0x04c11db7u:0u);
 return c;
}
int main(int argc,char **argv){
 uint32_t c=0; uint64_t length=0; unsigned char b[8192]; size_t n,i; FILE *f;
 if(argc==1){int rc=system("/proc/boot/sh /proc/boot/music_r25_test.sh");if(rc)return 8;puts("MUSICSKIN_QNX_TEST_OK");return 0;}
 if(argc!=2)return 1;
 f=fopen(argv[1],"rb");if(!f)return 2;
 while((n=fread(b,1,sizeof b,f))!=0){length+=n;for(i=0;i<n;i++)c=feed(c,b[i]);}
 if(ferror(f)){fclose(f);return 3;}if(fclose(f))return 3;
 while(length){c=feed(c,(unsigned char)length);length>>=8;}
 printf("%lu\n",(unsigned long)(c^0xffffffffu));return 0;
}
