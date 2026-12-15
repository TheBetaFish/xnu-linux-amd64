/* SPDX-License-Identifier: GPL-2.0-only */
/* XNULINUX 2026-12-12. Linux user service for the existing ABI 9 call 830. */
#ifndef XNULINUX_ROOT_HOSTCALL_H
#define XNULINUX_ROOT_HOSTCALL_H
#include <stddef.h>
struct root_medium;

/* This service is serialized by the sole /dev/xnu-hostcall reader.
 * The caller owns the channel fd and closes the medium after the loop.
 * Only an exact, independently pinned HFS+ volume is exposed. */
struct root_medium *root_open(const char *path, const char *sha256hex);
struct root_medium *root_open_recovery(const char *dmg, const char *map);
/* Explicit development COW, only for an isolated trusted guest. Op 3
 * returns a unique session ID. Op 4 writes <=16256 bytes, RAM only. */
struct root_medium *root_open_cow(const char *path, const char *sha256hex);
struct root_medium *root_open_recovery_cow(const char *dmg, const char *map);
void root_close(struct root_medium *medium);

/* Wire payloads exclude the 8-byte FKI sequence. Zero bytes mean failure.
 * A fallback is called only for requests outside the XNUMD001 namespace. */
typedef long (*root_fallback_fn)(void *priv, const void *req, size_t len,
                                 void *reply, size_t cap);
long root_request(const struct root_medium *medium, const void *req, size_t len,
                  void *reply, size_t cap);
/* 1 on one exchange or stale sequence, 0 on shutdown or interruption,
 * -1 on error, including EAGAIN for a nonblocking descriptor. */
int root_exchange(int fd, const struct root_medium *medium,
                  root_fallback_fn fallback, void *priv);
/* The optional callback runs once per fallback, after write, before the
 * request storage expires. Only a complete positive reply is accepted. */
typedef void (*root_complete_fn)(void *priv, int accepted);
int root_exchange_complete(int fd, const struct root_medium *medium,
                           root_fallback_fn fallback, void *priv,
                           root_complete_fn complete);
/* Blocking channel. Returns 0 on shutdown or interruption, -1 on error. */
int root_serve(int fd, const struct root_medium *medium,
               root_fallback_fn fallback, void *priv);
#endif
