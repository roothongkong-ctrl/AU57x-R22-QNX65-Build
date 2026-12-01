/* SPDX-License-Identifier: GPL-3.0-only */
#define _POSIX_C_SOURCE 200809L
#include "congo_boot_entry.h"
#include "bt_preload_probe.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#ifdef CP_FIRST_CONNECT_LOG
#include <stdio.h>
#define BOOT_DIAG(ev,rc,reason,detail) ((void)fprintf(stderr,"WCP_BOOT event=%s rc=%d reason=%d detail=%d\n",ev,(int)(rc),(int)(reason),(int)(detail)))
#else
#define BOOT_DIAG(ev,rc,reason,detail) ((void)0)
#endif
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static MuCongoAutoStart startup;
static MuCongoAutoConfig config;
static int phase,stop_requested;
static int stop(void*unused){
 (void)unused;
 pthread_mutex_lock(&lock);int requested=stop_requested;pthread_mutex_unlock(&lock);
 return requested;
}
static void *worker(void*unused){
 (void)unused;
 BOOT_DIAG("worker_started",0,0,0);
 int r=mu_congo_auto_start_run(&startup,&config,stop,NULL);
 BOOT_DIAG("worker_exit",r,startup.first.daemon.reason,startup.first.daemon.detail);
 pthread_mutex_lock(&lock);phase=r==2?3:-1;pthread_mutex_unlock(&lock);
 return NULL;
}
static void boot_arm(void){
 pthread_mutex_lock(&lock);
 if(!phase&&!stop_requested&&au57x_r92_stock_image_verified()==1){phase=1;BOOT_DIAG("await_original_binding",0,0,0);}
 pthread_mutex_unlock(&lock);
}
#if defined(__QNXNTO__) && defined(__arm__) && UINTPTR_MAX==UINT32_MAX
__attribute__((constructor)) static void mu_congo_boot_ctor(void){
 const char*opt=getenv("AU57X_MU1005_AUTO_START");
 /* The dependency's existing preloader constructor verifies the OEM
  * executable and process before this dependent library is initialized. */
 if(opt&&!strcmp(opt,"1"))boot_arm();
}
#elif defined(MU_CONGO_BOOT_HOST_TEST)
void mu_congo_boot_test_arm(void){boot_arm();}
#else
/* Non-QNX builds cannot arm the production entry. */
#endif
int mu_congo_boot_bind(const MuCongoAutoConfig*c){
 if(!c||!c->daemon||!c->notify||!c->queue||!c->digest||!c->authorized||
 !c->retired||!c->released)return -1;
 pthread_mutex_lock(&lock);
 if(stop_requested||phase!=1){int r=!stop_requested&&!phase?1:-1;pthread_mutex_unlock(&lock);return r;}
 pthread_attr_t a;
 if(pthread_attr_init(&a)!=0){phase=-1;pthread_mutex_unlock(&lock);return -1;}
 if(pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED)!=0){
  pthread_attr_destroy(&a);phase=-1;pthread_mutex_unlock(&lock);return -1;
 }
 config=*c;phase=2;
 pthread_t t;int rc=pthread_create(&t,&a,worker,NULL);
 pthread_attr_destroy(&a);
 if(rc){phase=-1;BOOT_DIAG("worker_create_failed",rc,0,0);}
 pthread_mutex_unlock(&lock);
 return rc?-1:0;
}
void mu_congo_boot_request_stop(void){
 pthread_mutex_lock(&lock);
 stop_requested=1;
 /* A stop before owner publication cancels the pending startup; never
  * start a worker later using stale bindings. Running worker retires itself. */
 if(phase==0||phase==1)phase=3;
 pthread_mutex_unlock(&lock);
}
int mu_congo_boot_status(void){
 pthread_mutex_lock(&lock);int r=phase;pthread_mutex_unlock(&lock);return r;
}
