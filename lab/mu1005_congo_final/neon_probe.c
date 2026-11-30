/* Isolated CPU diagnostic, not a donor patch or authentication test. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <signal.h>
#include <setjmp.h>
#include <sys/syspage.h>
static sigjmp_buf trap;
static volatile sig_atomic_t active;
static void illegal(int sig){if(active){active=0;siglongjmp(trap,sig);}}
static int test(int k){
 uint64_t value=UINT64_MAX;
 int sig=sigsetjmp(trap,1);
 if(sig){printf("CPU_TEST %d SIGNAL=%d\n",k,sig);return 0;}
 active=1;
 switch(k){
 case 0:__asm__ volatile("vmov.f64 d0,#1.0\n\tvstr d0,[%0]"::"r"(&value):"d0","memory");break;
 case 1:__asm__ volatile("vmov.f64 d16,#1.0\n\tvstr d16,[%0]"::"r"(&value):"d16","memory");break;
 case 2:__asm__ volatile("vmov.i32 d0,#0\n\tvstr d0,[%0]"::"r"(&value):"d0","memory");break;
 case 3:__asm__ volatile("vmov.i32 d16,#0\n\tvstr d16,[%0]"::"r"(&value):"d16","memory");break;
 }
 active=0;
 int ok=value==(k<2?UINT64_C(0x3ff0000000000000):0);
 printf("CPU_TEST %d %s\n",k,ok?"PASS":"WRONG_VALUE");return ok;
}
int main(void){
 struct sigaction sa={0};sa.sa_handler=illegal;sigemptyset(&sa.sa_mask);
 if(sigaction(SIGILL,&sa,NULL))return 2;
 setvbuf(stdout,NULL,_IONBF,0);
 printf("CPUINFO_FLAGS 0x%lx\n",(unsigned long)SYSPAGE_ENTRY(cpuinfo)->flags);
#ifdef CPU_FLAG_FPU
 printf("FPU_FLAG 0x%lx\n",(unsigned long)CPU_FLAG_FPU);
#endif
#ifdef ARM_CPU_FLAG_NEON
 printf("NEON_FLAG 0x%lx\n",(unsigned long)ARM_CPU_FLAG_NEON);
#endif
 int mask=0;for(int i=0;i<4;i++)if(test(i))mask|=1<<i;
 printf("CPU_PROBE_MASK %d (expected 15)\n",mask);
 return mask==15?0:1;
}
