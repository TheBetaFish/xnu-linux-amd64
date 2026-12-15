// SPDX-License-Identifier: GPL-2.0-only
/* Process test only. Bind just rootd.c's open and fstat at compilation,
 * and eight.c's channel read and write. All image I/O and flock are real.
 * No system device is opened. The peer is a private local socket at fd 0. */
#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static int channel = -1;

int test_open(const char *path, int flags, ...)
{
    assert(!strcmp(path, "/dev/xnu-hostcall"));
    assert(flags == (O_RDWR | O_CLOEXEC | O_NOFOLLOW));
    assert(channel == -1);
    fputs("adapter: open\n", stderr);
    if (getenv("FAIL_OPEN")) { errno = ESHUTDOWN; return -1; }
    channel = open("reader.inode", flags);
    assert(channel >= 3);
    return channel;
}

int test_fstat(int fd, struct stat *st)
{
    assert(fd == channel);
    if (fstat(fd, st)) return -1;
    assert(S_ISREG(st->st_mode));
    if (!getenv("BAD_TYPE")) st->st_mode = S_IFCHR | 0600;
    return 0;
}

ssize_t test_read(int fd, void *buf, size_t n)
{
    assert(fd == channel && n == 16328);
    ssize_t got = recv(0, buf, n, 0);
    if (got) return got;
    fputs("adapter: read -ESHUTDOWN\n", stderr);
    errno = ESHUTDOWN;
    return -1;
}

ssize_t test_write(int fd, const void *buf, size_t n)
{
    assert(fd == channel);
    return send(0, buf, n, MSG_NOSIGNAL);
}
