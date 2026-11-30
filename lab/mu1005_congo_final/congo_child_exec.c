/* Child-only working directory transition. No shell, no parent chdir.
 * Trusted deployment supervisor pins this helper and both donor binaries. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <unistd.h>
extern char **environ;
int main(int argc,char**argv){
 char pair[240],daemon[240];
 if(argc!=3||argv[1][0]!='/'||strlen(argv[1])>200||
    strstr(argv[1],"/../")||strstr(argv[1],"/./"))return 126;
 int a=snprintf(pair,sizeof pair,"%s/wcppaird",argv[1]);
 int b=snprintf(daemon,sizeof daemon,"%s/wcpd",argv[1]);
 if(a<0||b<0||(size_t)a>=sizeof pair||(size_t)b>=sizeof daemon||
    (strcmp(argv[2],pair)&&strcmp(argv[2],daemon)))return 126;
 if(chdir(argv[1]))return 126;
 char *av[]={argv[2],NULL};
 execve(argv[2],av,environ);
 return 127;
}
