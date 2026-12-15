// SPDX-License-Identifier: GPL-2.0-only
/* Linux side of rootd --ready-fd. OpenAI Codex, XNULINUX, 2026-12-12. */
#define _GNU_SOURCE
#include "md0_session.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/pidfd.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int64_t now_ms(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts)) return -errno;
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* Repeated signals cannot extend a deadline. A zero grace is a poll. */
static int events(int fd, int64_t deadline)
{
    struct pollfd p = { .fd = fd, .events = POLLIN };
    int once = 0;
    for (;;) {
        int64_t now = now_ms();
        if (now < 0) return (int)now;
        if (once && now >= deadline) return deadline ? 0 : -EINTR;
        once = 1;
        int rc = poll(&p, 1, deadline > now ? (int)(deadline - now) : 0);
        if (rc > 0) return p.revents & POLLNVAL ? -EBADF : p.revents;
        if (!rc) return 0;
        if (errno != EINTR) return -errno;
    }
}

int md0_alive(const struct md0_session *s)
{
    if (!s || s->pid <= 0 || s->pidfd < 0) return -EINVAL;
    int rc = events(s->pidfd, 0);
    return rc > 0 ? -EPIPE : rc;
}

int md0_finish(struct md0_session *s, int grace_ms, int *status)
{
    if (!s || s->pid <= 0 || grace_ms < 0 || !status) return -EINVAL;
    int64_t start = now_ms();
    if (start < 0) return (int)start;
    int rc = s->pidfd < 0 ? 0 : events(s->pidfd, start + grace_ms);
    if (rc < 0) return rc;
    if (!rc) {
        /* After rejection there may never be a first read to revoke.
         * Only this unreaped child is ours. Never signal a process group. */
        int sent = s->pidfd < 0 ? kill(s->pid, SIGKILL) :
                                  pidfd_send_signal(s->pidfd, SIGKILL, NULL, 0);
        if (sent && errno != ESRCH) return -errno;
        int64_t t = now_ms();
        if (t < 0) return (int)t;
        if (s->pidfd >= 0) {
            rc = events(s->pidfd, t + 2000);
            if (rc <= 0) return rc ? rc : -ETIMEDOUT;
        }
    }
    int64_t limit = now_ms();
    if (limit < 0) return (int)limit;
    for (;;) {
        pid_t got = waitpid(s->pid, status, WNOHANG);
        if (got == s->pid) break;
        if (got < 0 && errno != EINTR) return -errno;
        int64_t now = now_ms();
        if (now < 0) return (int)now;
        if (now - limit >= 2000) return -ETIMEDOUT;
        struct timespec pause = { .tv_nsec = 10000000 };
        nanosleep(&pause, NULL);
    }
    if (s->pidfd >= 0) close(s->pidfd);
    *s = (struct md0_session){0};
    return 0;
}

static int ready(int fd, int64_t deadline)
{
    /* One one-byte packet and a closed peer. MSG_TRUNC exposes long
     * datagrams including ones whose first byte is indistinguishable. */
    for (int seen = 0; seen < 2;) {
        int e = events(fd, deadline);
        if (e <= 0) return e ? e : -ETIMEDOUT;
        int64_t now = now_ms();
        if (now < 0) return (int)now;
        if (now >= deadline) return -ETIMEDOUT;
        char marker = 0;
        struct iovec iov = { .iov_base = &marker, .iov_len = 1 };
        struct msghdr msg = { .msg_iov = &iov, .msg_iovlen = 1 };
        ssize_t n = recvmsg(fd, &msg, MSG_DONTWAIT | MSG_TRUNC);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return -errno;
        if (!seen && (n != 1 || marker != 'R')) return -EPROTO;
        /* SO_PASSCRED with no ancillary buffer sets MSG_CTRUNC even
         * on a zero-byte packet. Only EOF has no control data. */
        if (seen && (n || !(e & POLLHUP) ||
                     (msg.msg_flags & (MSG_TRUNC | MSG_CTRUNC)))) return -EPROTO;
        seen++;
    }
    return 0;
}

int md0_begin(struct md0_session *s, const char *rootd, const char *mode,
              const char *medium, const char *pin, int ready_ms)
{
    if (!s || !rootd || rootd[0] != '/' || !mode || !medium || !pin ||
        ready_ms <= 0 || (strcmp(mode, "raw") && strcmp(mode, "raw-cow") &&
        strcmp(mode, "recovery") && strcmp(mode, "recovery-cow"))) return -EINVAL;
    if (s->pid) return -EBUSY;
    struct sigaction act;
    if (sigaction(SIGCHLD, NULL, &act)) return -errno;
    if (act.sa_handler != SIG_DFL || (act.sa_flags & SA_NOCLDWAIT)) return -EINVAL;
    for (int i = 0; i < 3; ++i)
        if (fcntl(i, F_GETFD) < 0) return -errno;
    int64_t t = now_ms();
    if (t < 0) return (int)t;
    int pair[2];
    if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, pair)) return -errno;
    int enable = 1;
    if (setsockopt(pair[0], SOL_SOCKET, SO_PASSCRED, &enable, sizeof(enable))) {
        int saved = errno;
        close(pair[0]);
        close(pair[1]);
        return -saved;
    }
    pid_t owner = getpid(), pid = fork();
    if (!pid) {
        sigset_t empty;
        struct sigaction dfl = { .sa_handler = SIG_DFL };
        sigemptyset(&empty);
        sigemptyset(&dfl.sa_mask);
        /* Ordinary rootd executable without set-id or file capabilities.
         * Match the Linux parent even if it exited before prctl. */
        if (prctl(PR_SET_PDEATHSIG, SIGKILL, 0L, 0L, 0L) || getppid() != owner ||
            dup3(pair[1], 3, 0) < 0 || close_range(4, ~0U, 0) ||
            sigaction(SIGTERM, &dfl, NULL) || sigprocmask(SIG_SETMASK, &empty, NULL))
            _exit(126);
        execl(rootd, rootd, "--ready-fd", "3", mode, medium, pin, (char *)NULL);
        _exit(127);
    }
    int rc = pid < 0 ? -errno : 0;
    close(pair[1]);
    if (!rc) {
        s->pid = pid;
        s->pidfd = pidfd_open(pid, 0);
        rc = s->pidfd < 0 ? -errno : ready(pair[0], t + ready_ms);
        if (!rc) rc = md0_alive(s);
    }
    close(pair[0]);
    if (rc && s->pid) {
        int status, joined = md0_finish(s, 0, &status);
        if (joined) return joined;
    }
    return rc;
}
