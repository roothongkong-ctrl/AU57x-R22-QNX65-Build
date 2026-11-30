/* Actual interworking probe: ARM main calls tiny ARM/Thumb functions.
 * Isolated diagnostic, no vendor code changes or hardware simulation. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <signal.h>
#include <setjmp.h>
#include <unistd.h>
static sigjmp_buf trap;
static volatile sig_atomic_t active;
static void illegal(int sig){if(active){active=0;siglongjmp(trap,sig);} _exit(128+sig);}
__attribute__((noinline,target("thumb"))) static void thumb_integer(uint64_t *v){__asm__ volatile("movs r1,#0\n\tstr r1,[%0]\n\tstr r1,[%0,#4]"::"r"(v):"r1","cc","memory");}
__attribute__((noinline,target("thumb"))) static void thumb_neon(uint64_t *v){__asm__ volatile("vmov.i32 d16,#0\n\tvstr d16,[%0]"::"r"(v):"d16","memory");}
__attribute__((noinline,target("arm"))) static void arm_neon(uint64_t *v){__asm__ volatile("vmov.i32 d16,#0\n\tvstr d16,[%0]"::"r"(v):"d16","memory");}
static int test(const char *name,void(*fn)(uint64_t*)){
 volatile uint64_t v=UINT64_MAX;
 printf("INTERWORK_BEGIN %s\n",name);
 int sig=sigsetjmp(trap,1);
 if(sig){printf("INTERWORK_SIGNAL %s %d\n",name,sig);return 0;}
 active=1;fn((uint64_t*)&v);active=0;
 printf("INTERWORK_RESULT %s %s\n",name,v==0?"PASS":"WRONG_VALUE");
 return v==0;
}
int main(void){
 struct sigaction sa={0};sa.sa_handler=illegal;sigemptyset(&sa.sa_mask);
 if(sigaction(SIGILL,&sa,NULL))return 2;
 setvbuf(stdout,NULL,_IONBF,0);
 int a=test("ARM_NEON",arm_neon);
 int b=test("THUMB_INTEGER",thumb_integer);
 int c=test("THUMB_NEON",thumb_neon);
 printf("INTERWORK_MASK %d\n",a+2*b+4*c);
 return a&&b&&c?0:1;
}
