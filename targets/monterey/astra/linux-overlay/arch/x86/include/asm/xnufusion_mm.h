/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _X86_XNUFUSION_MM_H
#define _X86_XNUFUSION_MM_H

#include <linux/types.h>

struct fki_interval;
struct cma;
struct mm_struct;
struct page;
struct xnufusion_mm_binding;

/*
 * Only allocations created here are admitted. The supplied handles are
 * noncopyable. Successful create() consumes them and clears the array.
 * Failed create() leaves all allocations with the caller.
 */
struct xnufusion_mm_loan;
int xnufusion_mm_alloc_loan(unsigned long nr_pages, struct xnufusion_mm_loan **out);
int xnufusion_mm_loan_bounds(const struct xnufusion_mm_loan *loan,
			    unsigned long *pfn, unsigned long *nr_pages);
int xnufusion_mm_free_loan(struct xnufusion_mm_loan **loan);

/* Approved page-aligned low identity aliases only, in ascending PFN order. */
struct xnufusion_mm_span {
	unsigned int loan;
	unsigned long offset_pages;
	unsigned long nr_pages;
};

/* Page units relative to the allocator-owned first loan. The serialized
 * root occupies the first page of this contiguous table block. */
struct xnufusion_mm_first_tables {
	unsigned long root_page;
	unsigned long nr_pages;
};

/* Private, ordinary kernel memory containing the validated loader bytes.
 * create() consumes and clears the image only on success. No hardware may
 * use this allocation as a paging root. */
struct xnufusion_mm_first_image {
	struct xnufusion_mm_first_tables tables;
	void *data;
	size_t bytes;
};

/* One pinned caller-owned lease, initially zero, never copied or moved. */
struct xnufusion_mm_lease {
	struct xnufusion_mm_binding *binding;
	u64 generation;
};

/*
 * Sleeping operations. Create from the owning Linux kernel worker. The provider serializes the binding pointer's final
 * destruction against new API calls. generation is its nonzero, nonreused
 * map identity, paired with a separate CPU epoch on attachment. The implementation admits only explicitly selected
 * read-only, non-executable loan slices in the lower address space of a real
 * Linux mm. Linux owns its ordinary kernel mappings and PTI tables.
 * create() retains the optional verified first-table image and its extent.
 * A binding created without it cannot accept a first start.
 */
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
bool xnufusion_test_notifier_receipt(struct xnufusion_mm_binding *b, bool *in_entry);
#endif

int xnufusion_mm_create(u64 generation, struct xnufusion_mm_loan **loans,
		       size_t nr_loans, const struct xnufusion_mm_span *spans,
		       size_t nr_spans, struct xnufusion_mm_first_image *image,
		       struct xnufusion_mm_binding **out);
int xnufusion_mm_acquire(struct xnufusion_mm_binding *b, u64 generation,
			struct xnufusion_mm_lease *lease);
int xnufusion_mm_bind_interval(struct xnufusion_mm_lease *lease,
			       struct fki_interval *interval, u64 epoch);
/* Check the worker's first grant against the allocation and CPU slot, then
 * build the Linux-owned execution root from the validated captured image.
 * Execution additionally requires xnufusion_mm_publish_first(). */
int xnufusion_mm_prepare_first(struct xnufusion_mm_lease *lease,
			       struct fki_interval *interval, u64 epoch, u64 map_generation,
			       unsigned long first_pfn, unsigned long first_nr_pages,
			       const struct xnufusion_mm_first_tables *tables, u64 *sequence);
/* Map the CPU block's transition pages into the root built by prepare_first()
 * and publish it to the bound interval. Requires CONFIG_X86_FKI_INTERVAL_ENTRY. */
struct fki_cpu;
int xnufusion_mm_publish_first(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			       u64 epoch, struct fki_cpu *c);
/* One landed BSP transition from the immutable first view to IdlePML4.
 * root_pa and end_pa are physical addresses in the first bound loan. */
int xnufusion_mm_replace_idle(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			      u64 epoch, u64 sequence, struct fki_cpu *cpu,
			      unsigned long root_pa, unsigned long end_pa);
/* Synchronous kernel pmap commits retain the acknowledged IdlePML4
 * and the original exclusive bootstrap end. Later tables may come from
 * the upper free pages of that same loan. No guest PFN becomes a CR3. */
int xnufusion_mm_sync_kernel(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			     u64 epoch, u64 sequence, struct fki_cpu *cpu,
			     unsigned long root_pa, unsigned long end_pa);
/* XNUMAPS1. Idle supplies a zero user_pa. A task names two independent
 * logical roots and publishes a pair: the kernel member (root_pa) and a
 * CPL3 member (user_pa, lower half only). Both are imported, checked,
 * published, flushed and retired together. A later sync of the same pair
 * (live pmap update) passes the same two roots again. */
int xnufusion_mm_switch_task(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			     u64 epoch, u64 sequence, struct fki_cpu *cpu,
			     unsigned long root_pa, unsigned long user_pa, unsigned long end_pa);
/* One-shot machine_lockdown commitment. The caller has matched the
 * section to its pre-entry image. [seal_start, seal_end) is physical,
 * physmap_start is the VA of the first page in Monterey's physmap. */
int xnufusion_mm_seal_kernel(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			     u64 epoch, u64 sequence, struct fki_cpu *cpu,
			     unsigned long root_pa, unsigned long end_pa,
			     unsigned long seal_start, unsigned long seal_end,
			     unsigned long physmap_start);
/* Same Linux kthread acquires, borrows and releases the lease. Unuse the mm
 * and finish arch retirement before release. A borrower must never publish
 * the mm, its PTEs, or a page reference beyond its own lease. */
struct mm_struct *xnufusion_mm_task_root(const struct xnufusion_mm_lease *lease);
int xnufusion_mm_release(struct xnufusion_mm_lease *lease);
int xnufusion_mm_revoke(struct xnufusion_mm_binding *b, u64 generation);
int xnufusion_mm_destroy(struct xnufusion_mm_binding **binding);

#endif
