/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _ASM_X86_FKI_INTERVAL_H
#define _ASM_X86_FKI_INTERVAL_H

#include <linux/types.h>

/*
 * Private to the in-tree provider. Keep the object alive until all Linux
 * callers have dropped their references, including any pending revoke.
 * Initialize once before publishing it. The handle is only a lookup hint. The
 * architecture owns all authorization state in its private per-CPU table.
 */
struct fki_interval {
	unsigned int slot_cpu;
};

struct mm_struct;
struct fki_task_mm;
struct xnufusion_mm_lease;

void fki_interval_init(struct fki_interval *i);
int fki_interval_reserve(struct fki_interval *i, unsigned int cpu, u64 *generation);
/* Only the MM owner calls these with its binding mutex held. */
int fki_interval_claim_mm(struct fki_interval *i, u64 epoch,
			  const struct xnufusion_mm_lease *lease, struct mm_struct *mm);
int fki_interval_check_mm(struct fki_interval *i, u64 epoch,
			  const struct xnufusion_mm_lease *lease, struct mm_struct *mm);
int fki_interval_retire_mm(struct fki_interval *i, u64 epoch,
			   const struct xnufusion_mm_lease *lease, struct mm_struct *mm);
int fki_interval_prepare_entry(struct fki_interval *i, u64 generation, u64 *sequence);
int fki_interval_check_service(struct fki_task_mm *task, u64 epoch,
			       u64 map_generation, u64 sequence);
int fki_interval_begin_hostcall(struct fki_interval *i, u64 generation, u64 sequence);
int fki_interval_complete_hostcall(struct fki_interval *i, u64 generation, u64 sequence);
int fki_interval_revoke(struct fki_interval *i, u64 generation);
int fki_interval_drain_host(struct fki_interval *i, u64 generation);
int fki_interval_release(struct fki_interval *i, u64 generation);
int fki_interval_cpu_busy(unsigned int cpu);
#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY)
/* The single committed BSP only uses slot zero of the existing ABI 9
 * service area. No user address or guest-supplied host pointer. */
#define FKI_ABI9_SLOT_SIZE (16UL * 1024)
int fki_interval_stage_io(struct fki_task_mm *task, u64 epoch, u64 generation, u64 sequence,
			  unsigned long pa, void *stage, void *bounce, bool output,
			  size_t offset, size_t length, size_t result_offset);
void fki_interval_rpc_stop(struct fki_interval *handle, u64 epoch);
bool fki_bsp_copy_begin(void);
void fki_bsp_copy_end(void);
#endif

#endif
