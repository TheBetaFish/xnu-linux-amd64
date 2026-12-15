/* SPDX-License-Identifier: MIT
 * Isolated test PID 1. No init services, host transport or login policy.
 * Reuse DP361's original Mach message client before starting the terminal.
 */
#include "darwin.h"
extern int ipc_test(void);
static int route(int src, int dest) {
    char b[128];
    long n = D3(read,src,b,sizeof b);
    if (n == -EINTR_D) return 0;
    if (n < 0) return report("read",n);
    if (!n) return 1;
    return emit(dest,b,n);
}

static int relay(int master, int pid) {
    int status = 0;
    for (;;) {
        struct { long sec; int usec; int pad; } tick = {0,250000,0};
        unsigned ready = 1u | (1u << master);
        long n = D5(select,master+1,&ready,0,0,&tick);
        if (n == -EINTR_D) continue;
        if (n < 0) return report("select",n);
        if (n && (ready & (1u << master)) && route(master,1)) break;
        if (n && (ready & 1u) && route(0,master)) return 1;
        if (!n) {
            n = reap(pid,&status,1);
            if (n == pid) return status;
            if (n < 0) return report("wait4",n);
        }
    }
    long n = reap(pid,&status,0);
    if (n != pid) return report("reap",n);
    return status;
}

static int session(void) {
    struct winsize ws;
    struct termios term;
    char replica[128];
    long n;
    if (D0(getpid) != 1 || D0(getuid) != 0) return report("PID1 identity",-1);
    if ((n=ipc_test())) return report("mach_msg",n);
    say(1, "\nDP361 PID1 Mach IPC roundtrip complete\n");
    if ((n=CTL(0,TIOCGWINSZ,&ws)) < 0 || !ws.ws_col || !ws.ws_row) return report("console size",n);
    int master = D2(open,"/dev/ptmx",RDWR_NOCTTY);
    if (master < 3 || master >= 32) return report("ptmx",master);
    if ((n=CTL(master,TIOCPTYGRANT,0)) < 0) return report("grantpt",n);
    if ((n=CTL(master,TIOCPTYUNLK,0)) < 0) return report("unlockpt",n);
    if ((n=CTL(master,TIOCPTYGNAME,replica)) < 0) return report("ptsname",n);
    replica[sizeof replica - 1] = 0;
    int slave = D2(open,replica,RDWR_NOCTTY);
    if (slave < 0) return report("open replica",slave);
    if ((n=CTL(slave,TIOCSWINSZ,&ws)) < 0) return report("set size",n);
    if ((n=CTL(slave,TIOCGETA,&term)) < 0 || !(term.c_lflag & ICANON)) return report("PTY canonical",n);
    say(1,"PTY "); say(1,replica); say(1,"\n");
    long child = spawn_copy();
    if (child < 0) return report("fork",child);
    if (child == 0) {
        CLOSE(master);
        if ((n=D0(setsid)) < 0) return report("setsid",n);
        if ((n=CTL(slave,TIOCSCTTY,0)) < 0) return report("ctty",n);
        for (int i=0; i<3; i++)
            if ((n=D2(sys_dup2,slave,i)) < 0) return report("dup2",n);
        CLOSE(slave);
        char *av[] = {"dsh",0};
        return report("/bin/dsh",run("/bin/dsh",av));
    }
    CLOSE(slave);
    return relay(master,child);
}

int main(void) {
    int con = D2(open,"/dev/console",RDWR_NOCTTY);
    long n;
    if (con < 0) { report("console",con); goto idle; }
    for (int i=0; i<3; ++i)
        if (i != con && (n=D2(sys_dup2,con,i)) < 0) { report("console dup2",n); goto idle; }
    if (con > 2) CLOSE(con);
    struct termios normal, raw;
    if ((n=CTL(0,TIOCGETA,&normal)) < 0) { report("console get",n); goto idle; }
    raw = normal;
    raw.c_lflag &= ~(ICANON | ECHO | ECHONL | IEXTEN | ISIG);
    raw.c_iflag &= ~(IXON | ICRNL);
    raw.c_oflag &= ~OPOST;
    raw.c_cc[VMIN]=1;
    raw.c_cc[VTIME]=0;
    if ((n=CTL(0,TIOCSETA,&raw)) < 0) { report("console set",n); goto idle; }
    int result = session();
    if ((n=CTL(0,TIOCSETA,&normal)) < 0) report("console restore",n);
    say(1,"DP361 session ended status ");
    decimal(1,result); say(1,"\n");
idle:
    /* PID 1 must not exit. Wait for the supervising test to quit QEMU. */
    for (;;) D5(select,0,0,0,0,0);
}
