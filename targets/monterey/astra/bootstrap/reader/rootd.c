// SPDX-License-Identifier: GPL-2.0-only
/* Single-reader foreground service, one pinned medium per invocation. */
#define _GNU_SOURCE
#include "root_hostcall.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "reader.h"
#include <unistd.h>

int main(int argc, char **argv)
{
    struct root_medium *m;
    struct stat st;
    int ready = -1;
    const char *prog = argv[0];
    if (argc == 6 && !strcmp(argv[1], "--ready-fd")) {
        ready = ready_socket(argv[2]);
        if (ready < 0) {
            fprintf(stderr, "expected an inherited local sequenced-packet socket (fd >= 3)\n");
            return 2;
        }
        argc -= 2;
        argv += 2;
    }
    if (argc == 4 && !strcmp(argv[1], "raw")) m = root_open(argv[2], argv[3]);
    else if (argc == 4 && !strcmp(argv[1], "recovery")) m = root_open_recovery(argv[2], argv[3]);
    else if (argc == 4 && !strcmp(argv[1], "raw-cow")) m = root_open_cow(argv[2], argv[3]);
    else if (argc == 4 && !strcmp(argv[1], "recovery-cow")) m = root_open_recovery_cow(argv[2], argv[3]);
    else {
        fprintf(stderr, "usage: %s [--ready-fd FD] raw[-cow] HFS SHA256 | recovery[-cow] BaseSystem.dmg 21G83.map\n", prog);
        return 2;
    }
    if (!m) { perror("pinned md0"); return 1; }
    int fd = open("/dev/xnu-hostcall", O_RDWR | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0 || fstat(fd, &st) || !S_ISCHR(st.st_mode)) {
        fprintf(stderr, "cannot open /dev/xnu-hostcall as a character device\n");
        if (fd >= 0) close(fd);
        root_close(m);
        return 1;
    }
    if (claim_reader(fd)) {
        perror("cannot claim sole /dev/xnu-hostcall reader");
        close(fd);
        if (m) root_close(m);
        return 1;
    }
    if (ready >= 0) {
        if (notify_reader(ready)) {
            close(fd);
            root_close(m);
            return 1;
        }
    } else {
        fprintf(stderr, "%s md0 ready on /dev/xnu-hostcall\n", argv[1]);
    }
    int rc = root_serve(fd, m, NULL, NULL);
    if (rc) perror("hostcall");
    close(fd);
    root_close(m);
    return rc != 0;
}
