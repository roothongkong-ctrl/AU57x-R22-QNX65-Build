/* Actual POSIX direct children, not OEM or donor binaries. */
#define _POSIX_C_SOURCE 200809L
#include "congo_daemon_start.h"
#include <assert.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <errno.h>
static int permit;
static int released(void*x){(void)x;return permit;}
static pid_t child(void){
 int p[2];assert(pipe(p)==0);pid_t n=fork();assert(n>=0);
 if(!n){close(p[0]);signal(SIGTERM,SIG_DFL);assert(write(p[1],"x",1)==1);close(p[1]);for(;;)pause();}
 close(p[1]);char c;assert(read(p[0],&c,1)==1);close(p[0]);return n;
}
static void delay(void){struct timespec t={0,10000000};nanosleep(&t,0);}
int main(void){
 MuCongoDaemonStart s={0};s.phase=-1;s.daemon=child();s.pair=child();
 pid_t other=child();
 assert(mu_congo_daemon_stop_tick(&s,100,released,0)==1&&s.stop_sent==0);
 permit=1;
 assert(mu_congo_daemon_stop_tick(&s,101,released,0)==1&&s.stop_sent==1);
 assert(kill(s.pair,0)==0&&kill(other,0)==0);
 int done=1;for(unsigned i=0;i<200&&done==1;i++){delay();done=mu_congo_daemon_stop_tick(&s,102+i,released,0);}
 assert(done==0&&s.stop_sent==3&&s.daemon==0&&s.pair==0);
 assert(kill(other,0)==0);
 assert(kill(other,SIGTERM)==0&&waitpid(other,0,0)==other);
 MuCongoDaemonStart blocked={0};blocked.phase=-1;blocked.pair=child();permit=0;
 assert(mu_congo_daemon_stop_tick(&blocked,100,released,0)==1);
 assert(mu_congo_daemon_stop_tick(&blocked,10100,released,0)==-1);
 permit=1;assert(mu_congo_daemon_stop_tick(&blocked,10101,released,0)==-1);
 assert(blocked.stop_sent==0&&kill(blocked.pair,0)==0);
 assert(kill(blocked.pair,SIGTERM)==0&&waitpid(blocked.pair,0,0)==blocked.pair);
 return 0;
}
