/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_SOCKET_H
#define MU1005_SIW2_SOCKET_H
#include "siw2_bridge.h"
/* Adopt an existing protected AF_UNIX listener from the real SI owner.
 * Single serialized owner, one command per connection, no blocking IO.
 * Listener's creator retains responsibility for pathname/restore barrier. */
typedef struct {
 void *ctx;
 int (*owner)(void*);
 int (*peer)(void*,int);
} MuSiw2SocketProof;
typedef struct {
 MuSiw2SocketProof proof;
 int listener,client,phase;
 uint64_t deadline,last;
 size_t received,sent;
 unsigned char in[SI_WIRE_SIZE],out[SI_WIRE_SIZE];
} MuSiw2Socket;
void mu_siw2_socket_init(MuSiw2Socket*);
int mu_siw2_socket_adopt(MuSiw2Socket*,int,const MuSiw2SocketProof*);
int mu_siw2_socket_tick(MuSiw2Socket*,uint64_t);
int mu_siw2_socket_close(MuSiw2Socket*);
#endif
