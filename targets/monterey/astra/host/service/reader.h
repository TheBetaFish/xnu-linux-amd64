/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef XNULINUX_HOSTCALL_READER
#define XNULINUX_HOSTCALL_READER
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <unistd.h>
/* R95 allows multiple opens, but only one reader may consume this protocol.
 * Both launchers cooperate on the same device inode. Never wait on a peer
 * or consume a single request from an unclaimed descriptor. */
static inline int claim_reader(int fd)
{
    return flock(fd, LOCK_EX | LOCK_NB);
}

/* Optional one-shot Linux parent notification. Validate the inherited
 * descriptor before open() can recycle a missing one. Nothing is sent
 * over the guest transport. Use a fresh socket pair per invocation. */
static inline int ready_socket(const char *arg)
{
    char *end;
    int type, domain;
    socklen_t n = sizeof(type);
    if (!*arg || arg[strspn(arg, "0123456789")]) return -1;
    errno = 0;
    long fd = strtol(arg, &end, 10);
    if (errno || *end || fd < 3 || fd > INT_MAX) return -1;
    if (getsockopt((int)fd, SOL_SOCKET, SO_TYPE, &type, &n) ||
        n != sizeof(type) || type != SOCK_SEQPACKET) return -1;
    n = sizeof(domain);
    if (getsockopt((int)fd, SOL_SOCKET, SO_DOMAIN, &domain, &n) ||
        n != sizeof(domain) || domain != AF_UNIX) return -1;
    return (int)fd;
}

/* Notify only after pinning the disk, opening any required display
 * and claiming the reader. No blocking send while holding the lock.
 * A failed notification cancels this instance before its first read. */
static inline int notify_reader(int ready)
{
    ssize_t n;
    do {
        n = send(ready, "R", 1, MSG_NOSIGNAL | MSG_DONTWAIT);
    } while (n < 0 && errno == EINTR);
    close(ready);
    return n == 1 ? 0 : -1;
}
#endif
