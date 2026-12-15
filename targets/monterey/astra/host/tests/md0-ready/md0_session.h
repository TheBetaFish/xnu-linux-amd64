/* SPDX-License-Identifier: GPL-2.0-only */
/* Test-only reconstruction (Claude, Astra 1): the D/md0_session.h of the
 * service was not among the staged files. Only the members and functions
 * md0_session.c and md0_deferred.c use. Not shipped, not linked into md0.so. */
#ifndef XNULINUX_MD0_SESSION_H
#define XNULINUX_MD0_SESSION_H
#include <sys/types.h>
struct md0_session { pid_t pid; int pidfd; };
int md0_begin(struct md0_session *, const char *rootd, const char *mode,
              const char *medium, const char *pin, int ready_ms);
int md0_alive(const struct md0_session *);
int md0_finish(struct md0_session *, int grace_ms, int *status);
#endif
