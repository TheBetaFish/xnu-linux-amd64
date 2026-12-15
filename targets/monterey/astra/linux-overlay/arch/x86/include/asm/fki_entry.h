/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _ASM_X86_FKI_ENTRY_H
#define _ASM_X86_FKI_ENTRY_H

#include <linux/types.h>

struct mm_struct;

/*
 * Examine the fixed Linux entry mappings of a Linux-allocated mm held by
 * the caller. The CPU owner separately serializes hotplug and the lifetime
 * of the mm. This predicate neither changes mappings nor certifies a return
 * from foreign execution. Never pass an XNU page-table root to this API.
 */
int x86_fki_check_entry_area(struct mm_struct *mm, unsigned int cpu);

/* Read-only sample of the local Linux MM context, under IRQ exclusion.
 * Its lifetime and the separate foreign execution view are caller-owned. */
bool x86_fki_linux_mm_current(struct mm_struct *mm);
/* Private to the x86 admission check, called with IRQs disabled. */
bool x86_fki_loaded_root_matches(struct mm_struct *mm, u16 asid);

#endif
