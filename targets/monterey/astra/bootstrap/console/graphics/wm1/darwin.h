/* SPDX-License-Identifier: MIT
 * Codex (OpenAI), build host. Freestanding x86_64 Darwin test clients.
 * syscall returns -errno here. The real trap ABI uses CF and a positive errno.
 */
#include <sys/termios.h>
#include "calls.h"
_Static_assert(sizeof(struct termios) == 72, "x86_64 tty ABI");
_Static_assert(sizeof(struct winsize) == 8, "x86_64 console geometry");
extern long bsd(long nr, long a, long b, long c, long d, long e);
extern long spawn_copy(void);
#define D5(n,a,b,c,d,e) bsd(S_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e))
#define D4(n,a,b,c,d) D5(n,a,b,c,d,0)
#define D3(n,a,b,c) D4(n,a,b,c,0)
#define D2(n,a,b) D3(n,a,b,0)
#define D1(n,a) D2(n,a,0)
#define D0(n) D1(n,0)
#define CTL(fd,cmd,p) D3(ioctl,fd,cmd,p)
#define CLOSE(fd) D1(sys_close,fd)
#define RDWR_NOCTTY (0x2 | 0x20000)
#define EINTR_D 4

static inline int same(const char *a, const char *b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}
static inline int emit(int fd, const char *s, long n) {
    while (n > 0) {
        long r = D3(write,fd,s,n);
        if (r == -EINTR_D) continue;
        if (r <= 0 || r > n) return -1;
        n -= r;
        s += r;
    }
    return 0;
}
static inline int say(int fd, const char *s) {
    const char *p = s;
    while (*p) ++p;
    return emit(fd, s, p - s);
}
static inline int decimal(int fd, long n) {
    char buf[24], *end = buf + sizeof(buf), *p = end;
    unsigned long v = n < 0 ? -(unsigned long)n : (unsigned long)n;
    do { *--p = '0' + v % 10; v /= 10; } while (v);
    if (n < 0) *--p = '-';
    return emit(fd, p, end - p);
}
static inline int report(const char *name, long n) {
    say(2, name);
    say(2, " error ");
    decimal(2, n);
    say(2, "\n");
    return 1;
}
static inline long reap(int pid, int *status, int flags) {
    long n;
    do { n = D4(wait4,pid,status,flags,0); } while (n == -EINTR_D);
    return n;
}
static inline long run(const char *path, char *const argv[]) {
    char *env[] = { "PATH=/bin", "TERM=vt100", "HOME=/", 0 };
    return D3(execve,path,argv,env);
}
