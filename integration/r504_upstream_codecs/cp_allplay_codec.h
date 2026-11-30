/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CP_ALLPLAY_CODEC_H
#define CP_ALLPLAY_CODEC_H
#include "cp_csm.h"
#ifdef __cplusplus
extern "C" {
#endif
int cp_allplay_wifi_5703(const struct cp_wifi *,uint8_t *,size_t,size_t *);
int cp_allplay_start_4301(const struct cp_session *,uint8_t *,size_t,size_t *);
#ifdef __cplusplus
}
#endif
#endif
