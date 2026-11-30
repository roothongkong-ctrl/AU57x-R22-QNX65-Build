/* ARM entry; test only the newly identified scheduling boundary. */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <pthread.h>
#ifndef WARM
#define WARM 0
#endif
#ifndef NEW_THREAD
#define NEW_THREAD 0
#endif
__attribute__((noinline,target("thumb"))) static void thumb(uint64_t*v){
 __asm__ volatile("vmov.i32 d16,#0\n\tvstr d16,[%0]"::"r"(v):"d16","memory");
}
__attribute__((noinline,target("arm"))) static void warm(uint64_t*v){
 __asm__ volatile("vmov.i32 d16,#0\n\tvstr d16,[%0]"::"r"(v):"d16","memory");
}
static void *probe(void*unused){
 (void)unused;
 uint64_t a=UINT64_MAX,b=UINT64_MAX;
 struct timespec delay={0,20000000};
 warm(&a);
 if(a!=0)return (void*)1;
 puts("BOUNDARY_BEFORE_SLEEP");
 if(nanosleep(&delay,NULL))return (void*)2;
 if(WARM)warm(&a);
 thumb(&b);
 return b==0?NULL:(void*)3;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 printf("BOUNDARY_BEGIN warm=%d thread=%d\n",WARM,NEW_THREAD);
 void *result=NULL;
 if(NEW_THREAD){
  pthread_t t;if(pthread_create(&t,NULL,probe,NULL)||pthread_join(t,&result))return 4;
 }else result=probe(NULL);
 printf("BOUNDARY_RESULT %s\n",result?"FAIL":"PASS");
 return result?1:0;
}
