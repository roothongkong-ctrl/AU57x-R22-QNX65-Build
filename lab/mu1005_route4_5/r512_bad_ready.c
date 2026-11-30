#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <unistd.h>
int main(void){
 /* Fail the READY protocol and deliberately ignore EOF and TERM.
  * Only this test subprocess may be terminated by the supervisor. */
 signal(SIGTERM,SIG_IGN);
 if(write(3,"INVALID\n",8)!=8)return 2;
 for(;;)pause();
}
