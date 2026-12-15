/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note */
/* Shared FKI v5 declarations plus the reviewed x86 service extension. */
#pragma once
#include "../fki.h"
/*
 * The calling task has a fatal signal pending (SIGKILL, or a fatal signal without a handler): it is being killed, as at
 * shutdown, and its file I/O fails with -EINTR from now on. Callable with interrupts off.
 */
int fki_fatal_signal_pending(void);
