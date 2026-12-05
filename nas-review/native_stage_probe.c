/* Public synthetic native staging probe. No vehicle paths or installer.
 * Source must be a stable read-only mount; parent must be private to the caller.
 * Successful staging is handed back to the caller; caller owns cleanup. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <dirent.h>
#define SP 1024
#define LIMIT (128UL*1024UL*1024UL)
#define FILE_LIMIT (64UL*1024UL*1024UL)
extern int gate_main(int,char **);
typedef struct {unsigned long bytes;unsigned files;} Budget;
static int pathcat(char *out,const char *base,const char *name){int n=snprintf(out,SP,"%s/%s",base,name);return n>0&&n<SP;}
static int component(const char *s){const unsigned char *p=(const unsigned char*)s;if(!*p||!strcmp(s,".")||!strcmp(s,".."))return 0;for(;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p=='.'||*p=='-'||*p=='_'))return 0;return 1;}
static int same(const struct stat *a,const struct stat *b){return a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mtime==b->st_mtime;}
static int copy_one(const char *src,const char *dst,const struct stat *before,Budget *b){
    int in=-1,out=-1,ok=0,flags=O_RDONLY|O_NONBLOCK;struct stat st,after;char buf[16384];ssize_t n,w;unsigned long total=0;size_t off;
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    if(before->st_size<0||(unsigned long)before->st_size>FILE_LIMIT||b->files>=4098||b->bytes>LIMIT-(unsigned long)before->st_size)return 0;
    in=open(src,flags);if(in<0||fstat(in,&st)||!S_ISREG(st.st_mode)||!same(before,&st))goto end;
    out=open(dst,O_WRONLY|O_CREAT|O_EXCL,0600);if(out<0)goto end;
    for(;;){n=read(in,buf,sizeof buf);if(n<0&&errno==EINTR)continue;if(n<0)goto end;if(!n)break;total+=(unsigned long)n;if(total>(unsigned long)st.st_size)goto end;for(off=0;off<(size_t)n;off+=(size_t)w){w=write(out,buf+off,(size_t)n-off);if(w<0&&errno==EINTR){w=0;continue;}if(w<=0)goto end;}}
    if(total!=(unsigned long)st.st_size||fstat(in,&after)||!same(&st,&after))goto end;
    if(close(out)){out=-1;goto end;}out=-1;b->bytes+=total;b->files++;ok=1;
end:if(out>=0)close(out);if(in>=0)close(in);return ok;
}
static int tree(const char *src,const char *dst,unsigned depth,Budget *b){
    DIR *d;struct dirent *e;struct stat st;char from[SP],to[SP],marker[SP];int ok=1;
    if(depth>32||lstat(src,&st)||!S_ISDIR(st.st_mode))return 0;
    if(!depth){struct stat a,c;int ha,hc;if(!pathcat(from,src,"Swdlautorun.txt")||!pathcat(marker,src,"_Swdlautorun.txt"))return 0;ha=lstat(from,&a)==0;hc=lstat(marker,&c)==0;if(ha&&hc)return 0;if((ha&&(!S_ISREG(a.st_mode)||a.st_size))||(hc&&(!S_ISREG(c.st_mode)||c.st_size)))return 0;}
    d=opendir(src);if(!d)return 0;
    for(;;){const char *name;errno=0;e=readdir(d);if(!e){if(errno)ok=0;break;}if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
        name=e->d_name;if(!component(name)||!pathcat(from,src,name)||lstat(from,&st)){ok=0;break;}
        if(!depth&&!strcmp(name,"CCNN.txt")){if(!S_ISREG(st.st_mode)){ok=0;break;}continue;}
        if(!depth&&!strcmp(name,"bf")){if(!S_ISDIR(st.st_mode)){ok=0;break;}continue;}
        if(!depth&&!strcmp(name,"_Swdlautorun.txt"))name="Swdlautorun.txt";
        if(!pathcat(to,dst,name)){ok=0;break;}
        if(S_ISDIR(st.st_mode)){if(mkdir(to,0700)||!tree(from,to,depth+1,b)){ok=0;break;}}
        else if(!S_ISREG(st.st_mode)||!copy_one(from,to,&st,b)){ok=0;break;}
    }closedir(d);return ok;
}
/* Only called for a newly allocated private scratch directory. Never follows links. */
static int cleanup(const char *root){DIR *d;struct dirent *e;struct stat st;char p[SP];int ok=1;d=opendir(root);if(!d)return 0;while((e=readdir(d))!=NULL){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;if(!pathcat(p,root,e->d_name)||lstat(p,&st)){ok=0;break;}if(S_ISDIR(st.st_mode)){if(!cleanup(p)){ok=0;break;}}else if(unlink(p)){ok=0;break;}}closedir(d);return ok&&rmdir(root)==0;}
int stage_probe(const char *src,const char *parent,char *stage){
    struct stat st;Budget b={0,0};char *args[2];int n,ok;
    if(lstat(parent,&st)||!S_ISDIR(st.st_mode)||(st.st_mode&077)||st.st_uid!=geteuid())return 0;
    /* Atomic exclusive allocation inside an already verified private parent. */
    { unsigned i; for(i=0;i<1024;i++){
        n=snprintf(stage,SP,"%s/nas-stage-%lu-%u",parent,(unsigned long)getpid(),i);
        if(n<=0||n>=SP)return 0;
        if(mkdir(stage,0700)==0)break;
        if(errno!=EEXIST)return 0;
      }
      if(i==1024)return 0;
    }
    args[0]="gate";args[1]=stage;ok=tree(src,stage,0,&b)&&gate_main(2,args)==0;
    if(!ok){if(!cleanup(stage))fprintf(stderr,"SCRATCH_CLEANUP_FAILED\n");stage[0]=0;}
    return ok;
}
