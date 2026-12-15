/* SPDX-License-Identifier: GPL-2.0-only */
/* Recovery reader readiness with the unchanged md0_session.c/md0_deferred.c
 * and a fake rootd. Claude (Anthropic), Astra 1. */
#include "md0_deferred.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/pidfd.h>
#include <unistd.h>
#include <signal.h>
static long long ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000LL + t.tv_nsec / 1000000; }
int main(int argc, char **argv)
{
    if (argc != 6 && argc != 7) return 2;
    struct md0_session s = {0};
    long long t0 = ms();
    int rc = md0_deferred_begin(&s, argv[1], argv[2], argv[3], argv[4], 0, "rd=md0 serial=3", atoi(argv[5]));
    long long t1 = ms();
    if (argc == 7 && !rc) {
        /* Reader death during the run: md0_watch reports MD0_READER_EXIT
         * while the (stand-in) submitter is still alive. */
        pid_t sub = fork();
        if (!sub) { pause(); _exit(0); }
        int sfd = pidfd_open(sub, 0);
        long long w0 = ms();
        int ev = md0_watch(&s, sfd, atoi(argv[6]));
        printf("watch=%d after_ms=%lld ", ev, ms() - w0);
        kill(sub, SIGKILL);
    }
    int alive = rc ? 1 : md0_alive(&s);
    int status = -1, fin = rc ? 0 : md0_finish(&s, 0, &status);
    printf("rc=%d elapsed_ms=%lld alive=%d finish=%d\n", rc, t1 - t0, alive, fin);
    return 0;
}
