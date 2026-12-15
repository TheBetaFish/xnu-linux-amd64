/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _ASM_X86_FKI_TASK_MM_H
#define _ASM_X86_FKI_TASK_MM_H
#include <asm/fki_interval.h>
#include <asm/xnufusion_mm.h>

/* Zeroed storage private to one dedicated worker. Only publish interval and
 * epoch after open succeeds. Join remote revoke callers before recycling.
 */
struct fki_task_mm {
	struct fki_interval interval;
	struct xnufusion_mm_lease lease;
	struct mm_struct *root;
	u64 epoch;
};
int fki_task_mm_open(struct fki_task_mm *task, unsigned int cpu,
		     struct xnufusion_mm_binding *binding, u64 map_generation);
int fki_task_mm_close(struct fki_task_mm *task);
#endif
