/* SPDX-License-Identifier: GPL-2.0-only
 * Foreground viewer + opt-in volatile or immutable root_medium. One reader for ABI 9.
 * Adapts system-integration/display/main.c by Codex (OpenAI), 2026-12-12.
 */
#define _GNU_SOURCE
#include "root_hostcall.h"
#include "display-channel.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "reader.h"
#include <unistd.h>

int main(int argc, char **argv)
{
    struct root_medium *m=NULL;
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
    if (argc==4 && !strcmp(argv[1],"raw")) m=root_open(argv[2],argv[3]);
    else if (argc==4 && !strcmp(argv[1],"recovery")) m=root_open_recovery(argv[2],argv[3]);
    else if (argc==4 && !strcmp(argv[1],"raw-cow")) m=root_open_cow(argv[2],argv[3]);
    else if (argc==4 && !strcmp(argv[1],"recovery-cow")) m=root_open_recovery_cow(argv[2],argv[3]);
    else if (argc!=2 || strcmp(argv[1],"display-only")) {
        fprintf(stderr,"usage: %s [--ready-fd FD] raw[-cow] HFS SHA256 | recovery[-cow] BaseSystem.dmg 21G83.map | display-only\n",prog);
        return 2;
    }
    if (argc==4 && !m) { perror("md0 open"); return 1; }
    struct display *d=display_open();
    if (!d) {
        fprintf(stderr,"Need X11/XWayland, depth 24, native XRGB8888 and evdev key positions\n");
        if (m) root_close(m);
        return 1;
    }
    int fd=open("/dev/xnu-hostcall",O_RDWR|O_CLOEXEC|O_NOFOLLOW);
    if (fd<0 || fstat(fd,&st) || !S_ISCHR(st.st_mode)) {
        fprintf(stderr,"Cannot open /dev/xnu-hostcall as a character device\n");
        if (fd>=0) close(fd);
        display_close(d);
        if (m) root_close(m);
        return 1;
    }
    if (claim_reader(fd)) {
        perror("cannot claim sole /dev/xnu-hostcall reader");
        close(fd);
        display_close(d);
        if (m) root_close(m);
        return 1;
    }
    if (ready >= 0) {
        if (notify_reader(ready)) {
            close(fd);
            display_close(d);
            root_close(m);
            return 1;
        }
    } else fprintf(stderr,"ABI 9 display%s ready, waiting for a Darwin client\n",m?(strstr(argv[1],"-cow")?" + volatile md0":" + read-only md0"):"");
    int rc=display_run(fd,m,d);
    if (rc) perror("hostcall");
    close(fd);
    display_close(d);
    if (m) root_close(m);
    return rc!=0;
}
