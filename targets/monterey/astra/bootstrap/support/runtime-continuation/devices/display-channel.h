/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef XNULINUX_DISPLAY_CHANNEL
#define XNULINUX_DISPLAY_CHANNEL
#include "display.h"
#include "root_hostcall.h"
int display_exchange(int fd, const struct root_medium *m, struct display *d);
int display_run(int fd, const struct root_medium *m, struct display *d);
#endif
