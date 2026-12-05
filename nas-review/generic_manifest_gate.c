/* Generic read-only manifest verifier, public synthetic fixture only.
 * Requires a private immutable staging directory. No OEM code, no installer. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include "test_public.h"
#include "bearssl.h"
typedef br_sha256_context Hash;
static int hinit(Hash *h){br_sha256_init(h);return 1;}
static int hadd(Hash *h,const void *b,size_t n){br_sha256_update(h,b,n);return 1;}
static int hdone(Hash *h,unsigned char *out){br_sha256_out(h,out);return 1;}
static int signature(const unsigned char *m,size_t n,const unsigned char *s,size_t sn){br_rsa_public_key k;Hash h;unsigned char a[32],b[32];k.n=(unsigned char*)pub_n;k.nlen=sizeof pub_n;k.e=(unsigned char*)pub_e;k.elen=sizeof pub_e;hinit(&h);hadd(&h,m,n);hdone(&h,a);return br_rsa_i31_pkcs1_vrfy(s,sn,BR_HASH_OID_SHA256,32,&k,b)&&memcmp(a,b,32)==0;}
#define MAN "fixture.manifest"
#define SIG "fixture.sig"
#define HEADER "SIGNED-FIXTURE-V1\n"
#define MAX_FILES 4096
#define MAX_PATH 1024
#define MAX_BYTES (64U*1024U*1024U)
typedef struct {char *name;unsigned char hash[32];int seen;} Entry;
static Entry entries[MAX_FILES];static size_t count;
static const char *root;
static int reject(const char *why,const char *path){fprintf(stderr,"REJECT %s: %s\n",why,path?path:"");return 0;}
static int full(char *b,const char *name){int n=snprintf(b,MAX_PATH,"%s/%s",root,name);return n>0&&n<MAX_PATH;}
static int validpath(const char *p){const char *s=p;size_t n=0;if(!*p)return 0;for(;;p++){unsigned char c=(unsigned char)*p;if(c=='/'||!c){if(!n||(n==1&&s[0]=='.')||(n==2&&s[0]=='.'&&s[1]=='.'))return 0;if(!c)return 1;s=p+1;n=0;}else{if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return 0;n++;}}}
static int foldcmp(const char *a,const char *b){for(;;a++,b++){int x=(unsigned char)*a,y=(unsigned char)*b;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y||!x)return x-y;}}
static int hex(int c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;}
static unsigned char *readfile(const char *name,size_t limit,size_t *n){char p[MAX_PATH];struct stat st;FILE *f;unsigned char *b;*n=0;if(!full(p,name)||lstat(p,&st)||!S_ISREG(st.st_mode)||st.st_size<0||(unsigned long)st.st_size>limit)return NULL;f=fopen(p,"rb");if(!f)return NULL;b=malloc((size_t)st.st_size+1);if(!b){fclose(f);return NULL;}*n=fread(b,1,(size_t)st.st_size,f);if(*n!=(size_t)st.st_size||fgetc(f)!=EOF||ferror(f)){free(b);b=NULL;}fclose(f);if(b)b[*n]=0;return b;}
static int parse(unsigned char *m,size_t n){char *p=(char*)m,*end=p+n,*nl,*name;size_t i,j;if(n<sizeof HEADER-1||memcmp(p,HEADER,sizeof HEADER-1)||memchr(p,0,n))return reject("manifest header",MAN);p+=sizeof HEADER-1;while(p<end){nl=memchr(p,'\n',(size_t)(end-p));if(!nl||nl-p<66||p[64]!=' '||count==MAX_FILES)return reject("manifest line",MAN);*nl=0;name=p+65;if(strlen(name)>=MAX_PATH||!validpath(name)||!foldcmp(name,MAN)||!foldcmp(name,SIG))return reject("manifest path",name);if(count&&strcmp(entries[count-1].name,name)>=0)return reject("manifest order",name);for(j=0;j<count;j++)if(!foldcmp(entries[j].name,name))return reject("case collision",name);for(i=0;i<32;i++){int a=hex(p[2*i]),b=hex(p[2*i+1]);if(a<0||b<0)return reject("manifest digest",name);entries[count].hash[i]=(unsigned char)(a*16+b);}entries[count++].name=name;p=nl+1;}return count>0;}
static int hashfile(const char *p,const struct stat *st,unsigned char out[32]){FILE *f;Hash h;unsigned char b[16384];size_t n,total=0;if(st->st_size<0||(unsigned long)st->st_size>MAX_BYTES)return 0;f=fopen(p,"rb");if(!f)return 0;if(!hinit(&h)){fclose(f);return 0;}while((n=fread(b,1,sizeof b,f))>0){total+=n;if(total>MAX_BYTES||!hadd(&h,b,n)){fclose(f);return 0;}}if(ferror(f)||total!=(size_t)st->st_size){fclose(f);return 0;}fclose(f);return hdone(&h,out);}
static int scan(const char *rel,unsigned depth){char dir[MAX_PATH],name[MAX_PATH],path[MAX_PATH];struct dirent *de;struct stat st;DIR *d;size_t i;int ok=1,n,child;unsigned char hash[32];if(depth>32||!full(dir,rel))return reject("directory depth/path",rel);d=opendir(dir);if(!d)return reject("directory open",rel);while(1){errno=0;de=readdir(d);if(!de){if(errno)ok=reject("directory read",rel);break;}if(!strcmp(de->d_name,".")||!strcmp(de->d_name,".."))continue;n=snprintf(name,sizeof name,"%s%s%s",rel,*rel?"/":"",de->d_name);if(n<0||n>=(int)sizeof name||!validpath(name)||!full(path,name)||lstat(path,&st)){ok=reject("invalid entry",de->d_name);break;}if(S_ISDIR(st.st_mode)){child=0;for(i=0;i<count;i++)if(!strncmp(entries[i].name,name,strlen(name))&&entries[i].name[strlen(name)]=='/'){child=1;break;}if(!child||!scan(name,depth+1)){ok=reject("unexpected/invalid directory",name);break;}continue;}if(!S_ISREG(st.st_mode)){ok=reject("not regular",name);break;}if(!strcmp(name,MAN)||!strcmp(name,SIG))continue;for(i=0;i<count;i++)if(!strcmp(entries[i].name,name))break;if(i==count||entries[i].seen||!hashfile(path,&st,hash)||memcmp(hash,entries[i].hash,32)){ok=reject("unexpected or changed file",name);break;}entries[i].seen=1;}closedir(d);return ok;}
int gate_main(int argc,char **argv){struct stat st;unsigned char *m,*s;size_t mn,sn,i;int ok=0;count=0;memset(entries,0,sizeof entries);if(argc!=2){fprintf(stderr,"Usage: gate PRIVATE_STAGED_ROOT\n");return 2;}root=argv[1];if(lstat(root,&st)||!S_ISDIR(st.st_mode))return !reject("root",root);m=readfile(MAN,1024*1024,&mn);s=readfile(SIG,384,&sn);if(!m||!s||sn!=384||!signature(m,mn,s,sn)){reject("signature",MAN);goto done;}if(!parse(m,mn)||!scan("",0))goto done;for(i=0;i<count;i++)if(!entries[i].seen){reject("missing file",entries[i].name);goto done;}printf("VERIFIED %lu signed fixture files\n",(unsigned long)count);ok=1;done:free(m);free(s);return ok?0:1;}
