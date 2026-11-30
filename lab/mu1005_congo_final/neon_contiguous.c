/* Same-thread ARM -> Thumb NEON with no intervening libc calls or syscalls. */
#include <stdint.h>
#include <stdio.h>
__attribute__((noinline,target("thumb"))) static void thumb(uint64_t *v){
 __asm__ volatile("vmov.i32 d16,#0\n\tvstr d16,[%0]"::"r"(v):"d16","memory");
}
__attribute__((noinline,target("arm"))) static int run(void){
 uint64_t a=UINT64_MAX,b=UINT64_MAX;
 __asm__ volatile("vmov.i32 d16,#0\n\tvstr d16,[%0]"::"r"(&a):"d16","memory");
 thumb(&b);
 return a==0&&b==0;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 puts("CONTIGUOUS_BEGIN");
 int ok=run();printf("CONTIGUOUS_RESULT %s\n",ok?"PASS":"WRONG_VALUE");return ok?0:1;
}
