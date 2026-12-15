// SPDX-License-Identifier: GPL-2.0-only
/* Linux headless reader with the deferred interval loader.
 * OpenAI Codex GPT-6, XNULINUX, 2026-12-12. */
#include "md0_deferred.h"
#include <errno.h>
#include <poll.h>
#include <string.h>

int md0_deferred_begin(struct md0_session *s, const char *rootd,
                       const char *mode, const char *medium, const char *pin,
                       int autostart, const char *bootargs, int ready_ms)
{
    /* Use explicit headless recipes. Never infer write permission from
     * the boot line or interpret a second root selector as an override.
     * The combined display process owns a different reader. */
    if (autostart || !mode || !bootargs) return -EINVAL;
    if (!strcmp(mode, "raw") || !strcmp(mode, "recovery")) {
        if (strcmp(bootargs, "rd=md0") && strcmp(bootargs, "rd=md0 serial=3"))
            return -EINVAL;
    } else if (!strcmp(mode, "raw-cow") || !strcmp(mode, "recovery-cow")) {
        if (strcmp(bootargs, "rd=md0 xnucow=1") &&
            strcmp(bootargs, "rd=md0 xnucow=1 serial=3")) return -EINVAL;
    } else return -EINVAL;
    return md0_begin(s, rootd, mode, medium, pin, ready_ms);
}

/* XNULINUX 2026-12-12. Only the read-only wm1 desktop has this profile.
 * The combined reader hashes the open medium before its X11 connection,
 * channel claim and notification. Reuse the one-reader lifetime intact. */
int md0_dp361_display_begin(struct md0_session *s, const char *display,
                            const char *medium, int autostart,
                            const char *bootargs, int ready_ms)
{
    static const char wm1[] =
        "0de76801b53ab815a9d381e6c9e2c7cfd8f1bb4f9a5b397808951237ac34a7c2";
    if (autostart || !medium || medium[0] != '/' || !bootargs ||
        strcmp(bootargs, MD0_DP361_DESKTOP_ARGS)) return -EINVAL;
    return md0_begin(s, display, "raw", medium, wm1, ready_ms);
}

int md0_watch(const struct md0_session *s, int submit_pidfd, int timeout_ms)
{
    if (!s || s->pid <= 0 || s->pidfd < 0 || submit_pidfd < 0 ||
        s->pidfd == submit_pidfd || timeout_ms < 0) return -EINVAL;
    struct pollfd p[] = {
        { .fd = s->pidfd, .events = POLLIN },
        { .fd = submit_pidfd, .events = POLLIN },
    };
    int rc = poll(p, 2, timeout_ms);
    if (rc < 0) return -errno;
    if (!rc) return 0;
    /* HUP on a reaped pidfd means the single-owner contract broke. */
    if ((p[0].revents | p[1].revents) & (POLLERR | POLLHUP | POLLNVAL))
        return -EBADF;
    return ((p[0].revents & POLLIN) ? MD0_READER_EXIT : 0) |
           ((p[1].revents & POLLIN) ? MD0_SUBMIT_EXIT : 0);
}
