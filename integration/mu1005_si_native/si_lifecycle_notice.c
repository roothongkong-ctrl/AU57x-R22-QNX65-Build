/* SPDX-License-Identifier: GPL-3.0-only
 * R559: three service-management wrappers adapted from LuKa
 * 20c94f51c0f0ae88b154c12e4f604643ba23022c, wireless/si/si_adapter.c.
 * R554 confirmed the three original MU1005 imports.
 * Preserve the upstream call-original-first order. This is a notification
 * source only; a lifecycle report is NOT a live SI controller/session.
 * No worker, native calls, loader installation, or invented authorization.
 */
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include "si_lifecycle_notice.h"
#define SI_EXPORT __attribute__((visibility("default")))
static pthread_mutex_t lifecycle_lock = PTHREAD_MUTEX_INITIALIZER;
static unsigned seen;
static uint64_t sequence;
static void *dlsym_next(const char *symbol) {
    return dlsym(RTLD_NEXT, symbol);
}
static void mu_si_lifecycle_record(unsigned mask) {
    pthread_mutex_lock(&lifecycle_lock);
    seen |= mask;
    if (sequence != UINT64_MAX) ++sequence;
    pthread_mutex_unlock(&lifecycle_lock);
}
int mu_si_lifecycle_notice(unsigned *mask, uint64_t *seq) {
    if (!mask || !seq) return -1;
    pthread_mutex_lock(&lifecycle_lock);
    *mask=seen;
    *seq=sequence;
    pthread_mutex_unlock(&lifecycle_lock);
    return 0;
}
/* Start only from imported service-management lifecycle methods, not generic
 * open/getenv hooks which can be reached under the runtime loader lock. */
SI_EXPORT void si_report_app(void *self, unsigned mode)
    __asm__("_ZN8servmngt11Application16reportAppRunModeEj");
SI_EXPORT void si_report_system(void *self, int mode, _Bool force)
    __asm__("_ZN8servmngt11Application19reportSystemRunModeENS_13SystemRunModeEb");
SI_EXPORT void si_watchdog_period(void *self, unsigned period)
    __asm__("_ZN8servmngt11Application17setWatchdogPeriodEj");

SI_EXPORT void si_report_app(void *self, unsigned mode) {
    typedef void (*fn)(void *, unsigned);
    fn next = (fn)dlsym_next("_ZN8servmngt11Application16reportAppRunModeEj");
    if (!next) return;
    next(self, mode);
    mu_si_lifecycle_record(1u);
}
SI_EXPORT void si_report_system(void *self, int mode, _Bool force) {
    typedef void (*fn)(void *, int, _Bool);
    fn next = (fn)dlsym_next("_ZN8servmngt11Application19reportSystemRunModeENS_13SystemRunModeEb");
    if (!next) return;
    next(self, mode, force);
    mu_si_lifecycle_record(2u);
}
SI_EXPORT void si_watchdog_period(void *self, unsigned period) {
    typedef void (*fn)(void *, unsigned);
    fn next = (fn)dlsym_next("_ZN8servmngt11Application17setWatchdogPeriodEj");
    if (!next) return;
    next(self, period);
    mu_si_lifecycle_record(4u);
}

