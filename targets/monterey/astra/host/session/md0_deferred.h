/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef XNULINUX_MD0_DEFERRED_H
#define XNULINUX_MD0_DEFERRED_H
#include "md0_session.h"
/* First headless integration. The exclusive controller must verify the
 * actual loader identity, idle ownership and immutable parameters first.
 * These functions neither submit to the provider nor grant permission. */
int md0_deferred_begin(struct md0_session *, const char *rootd,
                       const char *mode, const char *medium, const char *pin,
                       int autostart, const char *bootargs, int ready_ms);
/* Private R94 display profile. As for rootd, the controller authenticates
 * the selected executable, loader and exclusive ownership beforehand.
 * Use this reader instead of a headless reader for the entire session. */
#define MD0_DP361_DESKTOP_ARGS "rd=md0 serial=3 xnudisplay=1"
int md0_dp361_display_begin(struct md0_session *, const char *display,
                            const char *medium, int autostart,
                            const char *bootargs, int ready_ms);

enum md0_event { MD0_READER_EXIT = 1, MD0_SUBMIT_EXIT = 2 };
/* Supply the distinct pidfd of the single synchronous submitter. Return
 * an event mask, zero on timeout, or negative errno. EINTR returns to the
 * event loop. Ownership of both children stays with the caller. */
int md0_watch(const struct md0_session *, int submit_pidfd, int timeout_ms);
#endif
