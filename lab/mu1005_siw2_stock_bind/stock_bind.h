/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_STOCK_BIND_H
#define MU1005_SIW2_STOCK_BIND_H
#include "objects.h"
#define MU_SI_IMAGE_SHA "2c61e7a17d5c77df2f97023284b948b66dc4052010acad74be9bfa63b339de0b"
/* This is an ET_EXEC image, not a relocatable donor. All addresses are
 * confirmed call targets in the exact target SI, not donor constants. */
#define MU_SI_CTOR_VA 0x115180u
#define MU_SI_DTOR_VA 0x1147ccu
#define MU_SI_ASSIGN_VA 0x114b50u
#define MU_SI_SETSTRING_VA 0x114694u
#define MU_SI_ADD_VA 0x16ff4cu
#define MU_SI_UPDATE_VA 0x16f898u
typedef struct {
 void *ctx;
 /* Verify exact executing SI file hash, fixed executable mappings and
  * owner lifetime lease independently. Hash of a copied file is insufficient. */
 int (*image_verified)(void*,const char*);
 int (*exec_verified)(void*,uint32_t);
} MuSiStockProof;
typedef struct {
 void (*construct)(void*);
 void (*destroy)(void*);
 void (*assign)(void*,const void*);
 void (*set_string)(void*,const char*,int,unsigned,int);
 int32_t (*add)(void*,void*,void*);
 void (*update)(void*,uint32_t,void*);
} MuSiStockFns;
/* Non-ARM builds never expose actual fixed addresses as callable functions. */
int mu_si_stock_bind(const MuSiStockProof*,MuSiStockFns*);
/* Check only the verified six code locations. No native calls are made. */
int mu_si_stock_check(const MuSiStockProof*);
/* Copy scalar fields and assign all native strings from a current, verified
 * original wireless metadata object. Caller owns both sets of C++ objects.
 * Source must NOT be a wired record or an untrusted serialized payload. */
int mu_si_stock_copy_prepared(const MuSiStockFns*,void*,void*,size_t,
                            const void*,const void*,size_t);
#endif
