/* SPDX-License-Identifier: GPL-2.0-only
 * Foreground viewer + existing read-only root_medium. One reader for ABI 9.
 * Adapts ../userspace/rootd.c by Codex (OpenAI), 2026-12-12.
 */
#define _GNU_SOURCE
#include "root_hostcall.h"
#include "display.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    struct root_medium *m=NULL;
    struct stat st;
    if (argc==4 && !strcmp(argv[1],"raw")) m=root_open(argv[2],argv[3]);
    else if (argc==4 && !strcmp(argv[1],"recovery")) m=root_open_recovery(argv[2],argv[3]);
    else if (argc!=2 || strcmp(argv[1],"display-only")) {
        fprintf(stderr,"usage: %s raw HFS SHA256 | recovery BaseSystem.dmg 21G83.map | display-only\n",argv[0]);
        return 2;
    }
    if (argc==4 && !m) { perror("read-only md0"); return 1; }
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
    fprintf(stderr,"ABI 9 display%s ready, waiting for a Darwin client\n",m?" + read-only md0":"");
    int rc=root_serve(fd,m,display_serve,d);
    if (rc) perror("hostcall");
    close(fd);
    display_close(d);
    if (m) root_close(m);
    return rc!=0;
}
