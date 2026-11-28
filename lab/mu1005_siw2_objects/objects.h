/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_OBJECTS_H
#define MU1005_SIW2_OBJECTS_H
#include "native_records.h"
#define MU_STRING_SIZE 40u
/* Functions come from the verified current SI image (R105.331 actual PLT
 * constructor/destructor). Owner holds an image/lifetime lease through
 * release. No exception may cross these C calls. Fill uses native setters
 * and original metadata rules; it may not copy a foreign C++ object. */
typedef struct {
 void *ctx;
 int (*admitted)(void*,const char*,const char*);
 int (*image_current)(void*);
 void (*construct)(void*);
 void (*destroy)(void*);
 int (*fill)(void*,void*,void*,size_t,const char*,const char*);
} MuSiw2ObjectOps;
typedef struct {
 union {uint64_t align;unsigned char bytes[MU_STRING_SIZE];} key;
 union {uint64_t align;unsigned char bytes[MU_INFO_SIZE];} info;
 MuSiw2ObjectOps ops;
 unsigned live,busy;
} MuSiw2Objects;
int mu_siw2_objects_init(MuSiw2Objects*,const MuSiw2ObjectOps*);
int mu_siw2_objects_prepare(void*,const char*,const char*,MuSiw2Prepared*);
void mu_siw2_objects_release(void*,MuSiw2Prepared*);
#endif
