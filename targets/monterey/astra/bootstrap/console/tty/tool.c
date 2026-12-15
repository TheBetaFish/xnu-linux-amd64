/* SPDX-License-Identifier: MIT
 * Tiny Darwin test executables. Each binary contains one command.
 */
#include "darwin.h"
#if defined(TOOL_echo)
int main(int argc, char **argv) {
    for (int i=1;i<argc;++i)
        if ((i>1 && say(1," ")) || say(1,argv[i])) return 1;
    return say(1,"\n") != 0;
}
#elif defined(TOOL_id)
int main(void) {
    int fg, ct= D2(open,"/dev/tty",RDWR_NOCTTY);
    struct winsize ws;
    struct termios tc;
    long r;
    if (ct<0) return report("/dev/tty",ct);
    if ((r=CTL(ct,TIOCGPGRP,&fg))<0) return report("fg",r);
    for (int i=0; i<3; ++i) {
        int p;
        if ((r=CTL(i,TIOCGPGRP,&p))<0 || p!=fg) return report("stdio fg",r);
        if ((r=CTL(i,TIOCGETA,&tc))<0 || !(tc.c_lflag & ICANON)) return report("ICANON",r);
    }
    if ((r=CTL(0,TIOCGWINSZ,&ws))<0) return report("size",r);
    say(1,"uid="); decimal(1,D0(getuid)); say(1," pid="); decimal(1,D0(getpid));
    say(1," ppid="); decimal(1,D0(getppid)); say(1," fg="); decimal(1,fg);
    say(1," tty="); decimal(1,ws.ws_col); say(1,"x"); decimal(1,ws.ws_row);
    return say(1," canonical stdin stdout stderr\n")!=0;
}
#elif defined(TOOL_cat)
int main(int argc,char **av) {
    char b[256];
    int failed=0;
    for (int i=1; i<argc || (i==1 && argc==1); ++i) {
        int fd=argc==1 || same(av[i],"-") ? 0 : D2(open,av[i],0);
        if (fd<0) { failed=report(av[i],fd); continue; }
        for (;;) {
            long n=D3(read,fd,b,sizeof b);
            if (n==-EINTR_D) continue;
            if (n<0) { failed=report("cat",n); break; }
            if (!n) break;
            if (emit(1,b,n)) return 1;
        }
        if (fd) CLOSE(fd);
    }
    return failed;
}
#elif defined(TOOL_pwd)
int main(void) {
    char path[1024];
    int fd=D2(open,".",0);
    if (fd<0) return report(".",fd);
    long r=D3(sys_fcntl,fd,50,path); /* F_GETPATH */
    if (r<0) return report("pwd",r);
    path[sizeof path - 1]=0;
    return say(1,path) || say(1,"\n");
}
#elif defined(TOOL_ls)
#include <sys/dirent.h>
_Static_assert(__builtin_offsetof(struct dirent,d_name)==21,"dirent64");
int main(int argc,char **av) {
    char buf[4096] __attribute__((aligned(8)));
    const char *path=argc>1 ? av[1]:".";
    int fd=D2(open,path,0x100000); /* O_DIRECTORY */
    if (fd<0) return report(path,fd);
    long off=0;
    for (;;) {
        long n=D4(getdirentries64,fd,buf,sizeof buf,&off);
        if (n<0) return report("readdir",n);
        if (!n) return 0;
        for (long i=0;i<n;) {
            if ((i%8) || n-i<22) return report("bad dirent",i);
            const struct dirent *d=(const struct dirent *)(buf+i);
            if (d->d_reclen>n-i || d->d_reclen<22+d->d_namlen ||
                d->d_namlen>=sizeof d->d_name || d->d_name[d->d_namlen]) return report("bad record",i);
            if (d->d_ino && (emit(1,d->d_name,d->d_namlen) || say(1,"\n"))) return 1;
            i+=d->d_reclen;
        }
    }
}
#else
#error pick one command
#endif
