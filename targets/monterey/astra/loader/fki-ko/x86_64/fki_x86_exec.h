/* SPDX-License-Identifier: GPL-2.0-only */
/* fki.ko, x86_64: the execution backend's lifecycle (fki_x86_exec.c). */
#pragma once
int fki_x86_exec_init(void);
void fki_x86_exec_stop(void);
void fki_x86_exec_exit(void);
