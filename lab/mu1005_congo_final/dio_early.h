/* R105.392: opt-in early original receiver preparation, not session start.
 * Requires genuine original authentication, live AP, original exclusive
 * SI launch authority and wired idle. No changes to default R303 path. */
#ifndef MU1005_DIO_EARLY_H
#define MU1005_DIO_EARLY_H
#include "../mu1005_si_dio_owner/si_dio_cloud.h"
typedef struct {
 MuSiDioCloud *dio;
 uint32_t epoch;
 enum cp_radio_band band;
 int (*original_early_admit)(void*,uint32_t,enum cp_radio_band);
 void *ctx;
} MuDioEarly;
int mu_dio_early_prepare(MuDioEarly*,struct cp_cloud_pipeline*);
#endif
