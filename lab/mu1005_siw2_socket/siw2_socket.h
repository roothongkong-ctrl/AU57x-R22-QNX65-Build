/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SIW2_SOCKET_H
#define MU1005_SIW2_SOCKET_H
#include <sys/types.h>
#include <stddef.h>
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
 /* Owned private endpoint: pathname remains reserved until native retirement. */
 int owns_path;
 uid_t peer_uid;
 gid_t peer_gid;
 dev_t path_dev,dir_dev;
 ino_t path_ino,dir_ino;
 char path[108],dir[108];
} MuSiw2Socket;
void mu_siw2_socket_init(MuSiw2Socket*);
int mu_siw2_socket_adopt(MuSiw2Socket*,int,const MuSiw2SocketProof*);
/* Actual private SI endpoint for MHI2Q_CP_SI_SOCKET. Existing 0700 directory
 * must be owned by this process and protected for its lifetime. Peer IDs
 * supplement, never replace, the independent daemon/child proof. */
int mu_siw2_socket_open(MuSiw2Socket*,const char*,uid_t,gid_t,const MuSiw2SocketProof*);
/* Close stops command processing; release only after independent OEM restore.
 * An unknown/replaced inode is not removed. 0 = released, -1 = retained/error. */
int mu_siw2_socket_release(MuSiw2Socket*,int(*)(void*));
int mu_siw2_socket_tick(MuSiw2Socket*,uint64_t);
int mu_siw2_socket_close(MuSiw2Socket*);
#endif
