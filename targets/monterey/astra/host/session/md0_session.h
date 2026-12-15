/* SPDX-License-Identifier: GPL-2.0-only */
/* Linux userspace, headless md0. One foreground owner, no competing waiters.
 * Initialize to zero. The caller owns the submission and provider drain.
 * No activation, asynchronous signal handlers or module operations here. */
#ifndef XNULINUX_MD0_SESSION_H
#define XNULINUX_MD0_SESSION_H
#include <sys/types.h>
struct md0_session {
    pid_t pid;
    int pidfd;
};
/* Return 0 or negative errno. On any error a nonzero pid retains ownership
 * until md0_finish succeeds. Never start a new session over a retained one. */
int md0_begin(struct md0_session *, const char *rootd, const char *mode,
              const char *medium, const char *pin, int ready_ms);
/* Recheck immediately before submitting. Monitor session.pidfd (POLLIN)
 * alongside submit completion. Early death requires provider cancellation.
 * No other process may reap the child or close its pidfd. */
int md0_alive(const struct md0_session *);
/* Call after a rejected start, or after independent service quiescence.
 * Allow exit for grace_ms, then cancel the reader and join. Reports raw
 * waitpid status separately. Even exit 0 does not establish grant retirement. */
int md0_finish(struct md0_session *, int grace_ms, int *status);
#endif
