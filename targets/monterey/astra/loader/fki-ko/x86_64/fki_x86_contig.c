// SPDX-License-Identifier: GPL-2.0-only
/*
 * fki.ko, x86_64: fki_contig_alloc()/fki_contig_free() (fki.h), the foreign kernel's RAM: physically contiguous memory
 * with real physical addresses, which XNU's own page tables map and the MMU walks. Hosted and XNU Fusion alike.
 *
 * Source: AFK-surf/xnulinux 583b9a1e fki-ko/fki_arm64.c fki_contig_alloc (GPL-2.0-only), in AFK's order without the
 * carve-out (owner decision 2026-12-09: CMA, no carve=):
 *   1. the default CMA area, reserved on Linux's command line with cma=SIZE@START-END (dev_get_cma_area(NULL),
 *      cma_alloc, cma_release; all exported, GPL, on Linux 7.3);
 *   2. otherwise alloc_contig_pages() from ZONE_DMA32 (exported on 7.3; can fail on a fragmented Linux).
 * No kprobe, no kallsyms, no Linux page-table change: the memory is ordinary Linux pages that Linux's allocator lends and
 * takes back; Linux's own view of them stays its write-back direct map (va below).
 *
 * x86 XNU needs its kernel's range below its bootstrap reach (~1000 MiB) and below 4 GiB (boot_args carries 32-bit
 * physical addresses): cma= must place the area there (END <= 1000 MiB), or the loader's layout check refuses the range
 * (xnu_boot_layout). The area hands out its lowest free range first, so the kernel's range, asked for first, is XNU's
 * lowest RAM, as the loader requires.
 *
 * The memory is zeroed before XNU gets it and before Linux gets it back: nothing of XNU's (its random seed in the boot
 * block, its data) stays in Linux's pages. Process context only (cma_alloc and alloc_contig_pages may sleep).
 */
#include <linux/cma.h>
#include <linux/dma-map-ops.h>
#include <linux/errno.h>
#include <linux/gfp.h>
#include <linux/kernel.h>
#include <linux/limits.h>
#include <linux/log2.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/sizes.h>
#include <linux/string.h>
#include "fki.h"
#include "fki_internal.h"

#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include "fki_x86_contig_bound.h"
#include "exec/internal.h"
#include "fki_first_layout.h"
#include <linux/kthread.h>

struct fki_staged_loan {
	struct list_head node;
	struct fki_region *region;
	struct xnufusion_mm_loan *loan;
	struct page *first;
	struct kthread_worker *worker;
	struct bh_cpu_loan cpu;
	struct fki_first_start start;
	u64 generation;
	int retire_error;
};

/* Serializes first submission against withdrawal of the originating
 * descriptor. The worker itself only takes staged_lock. */
static DEFINE_MUTEX(first_start_lock);
/* The built-in provider uses fki_region.handle as a non-dereferenceable,
 * non-repeating allocation identity. Reusing the original slot and PFNs
 * cannot authenticate a first-start record from the old allocation. */
static u64 last_grant_id;

static void *grant_handle(const struct fki_staged_loan *g)
{
	return (void *)(unsigned long)g->generation;
}
static DEFINE_MUTEX(staged_lock);
static LIST_HEAD(staged_loans);
static LIST_HEAD(busy_loans);
static LIST_HEAD(failed_loans);

/* Match the allocator's exact original slot. Copied descriptors and raw
 * PA/VA claims carry no authority to transfer or release a grant.
 */
static struct fki_staged_loan *find_staged(const struct fki_region *r)
{
	struct fki_staged_loan *g;

	list_for_each_entry(g, &staged_loans, node)
		if (g->region == r)
			return g;
	return NULL;
}

/* Called under staged_lock. After a void release all persistent records
 * contain only allocator ownership. Never retain a caller's fki_region.
 */
static int finish_staged(struct fki_staged_loan *g)
{
	int err;

	if (g->worker) {
		/* The ordinary worker no longer owns a staging pin. Its final
		 * drain/destruction cannot call back into staged_lock. */
		err = bh_cpu_close_bound(g->worker, &g->cpu, g->generation);
		if (!err)
			kthread_destroy_worker(g->worker);
	} else if (g->cpu.binding) {
		/* Normal failed admission already returned the CPU and MM lease.
		 * Only the loader's final staging reference remained. */
		err = xnufusion_mm_revoke(g->cpu.binding, g->generation);
		if (!err)
			err = xnufusion_mm_destroy(&g->cpu.binding);
	} else {
		err = xnufusion_mm_free_loan(&g->loan);
	}

	if (!err) {
		kfree(g);
		return 0;
	}
	g->retire_error = err;
	g->region = NULL;
	if (err == -EBUSY || err == -EAGAIN) {
		list_add_tail(&g->node, &busy_loans);
	} else {
		list_add_tail(&g->node, &failed_loans);
		pr_err_ratelimited("fki: RAM grant allocator return failed (%d)\n", err);
	}
	return err;
}

/* At most one allocator retry per ordinary alloc/free, or explicit owner
 * drain after consumers release pins. Permanent allocator failures retain
 * their allocation and errno for inspection without further scheduling.
 */
int fki_x86_contig_retry(void)
{
	struct fki_staged_loan *g;
	int err = 0;

	mutex_lock(&staged_lock);
	if (!list_empty(&busy_loans)) {
		g = list_first_entry(&busy_loans, struct fki_staged_loan, node);
		list_del(&g->node);
		err = finish_staged(g);
	}
	if (!list_empty(&failed_loans)) {
		g = list_first_entry(&failed_loans, struct fki_staged_loan, node);
		err = g->retire_error;
	} else if (!err && !list_empty(&busy_loans)) {
		err = -EAGAIN;
	}
	mutex_unlock(&staged_lock);
	return err;
}

int fki_contig_alloc(unsigned long size, struct fki_region *r)
{
	struct fki_staged_loan *g;
	unsigned long pfn, pages;
	int err;

	if (!r || !size)
		return -EINVAL;
	if (size > ULONG_MAX - (SZ_2M - 1))
		return -EOVERFLOW;
	fki_x86_contig_retry();
	g = kzalloc(sizeof(*g), GFP_KERNEL);
	if (!g)
		return -ENOMEM;
	mutex_lock(&staged_lock);
	if (find_staged(r)) {
		err = -EBUSY;
		goto fail;
	}
	if (last_grant_id == U64_MAX) {
		err = -EOVERFLOW;
		goto fail;
	}
	err = xnufusion_mm_alloc_loan(ALIGN(size, SZ_2M) >> PAGE_SHIFT, &g->loan);
	if (err)
		goto fail;
	err = xnufusion_mm_loan_bounds(g->loan, &pfn, &pages);
	if (err)
		goto fail;
	g->first = pfn_to_page(pfn);
	g->region = r;
	g->generation = ++last_grant_id;
	*r = (struct fki_region){ .va = page_address(g->first), .pa = PFN_PHYS(pfn),
				 .size = pages << PAGE_SHIFT, .handle = grant_handle(g) };
	list_add(&g->node, &staged_loans);
	mutex_unlock(&staged_lock);
	return 0;
fail:
	if (g->loan)
		finish_staged(g);
	else
		kfree(g);
	mutex_unlock(&staged_lock);
	return err;
}
FKI_EXPORT(fki_contig_alloc);

/* Convert the checked loader's byte range to page offsets in loan zero. */
static struct xnufusion_mm_first_tables first_tables(const struct fki_first_start *s)
{
	return (struct xnufusion_mm_first_tables) {
		.root_page = s->tables_begin >> PAGE_SHIFT,
		.nr_pages = (s->tables_end - s->tables_begin) >> PAGE_SHIFT,
	};
}

int fki_x86_bind_first_loan(struct fki_region *r, u64 generation,
			    const struct xnufusion_mm_span *spans, size_t nr_spans,
			    struct xnufusion_mm_binding **out)
{
	struct fki_staged_loan *g;
	struct xnufusion_mm_first_image image = {};
	unsigned long pfn, pages, i;
	int err;

	if (!r || !out || *out)
		return -EINVAL;
	mutex_lock(&staged_lock);
	g = find_staged(r);
	if (!g || r->handle != grant_handle(g)) {
		err = -ENOENT;
		goto done;
	}
	if (!g->loan) {
		err = -EBUSY;
		goto done;
	}
	err = xnufusion_mm_loan_bounds(g->loan, &pfn, &pages);
	if (err)
		goto done;
	if (r->va != page_address(g->first) || r->pa != PFN_PHYS(pfn) ||
	    r->size != pages << PAGE_SHIFT) {
		err = -ESTALE;
		goto done;
	}
	if (!g->worker || current != READ_ONCE(g->worker->task) || generation != g->generation) {
		err = -ESTALE;
		goto done;
	}
	if (nr_spans != 1 || !spans || spans->loan ||
	    spans->offset_pages != (g->start.args_offset >> PAGE_SHIFT) || spans->nr_pages != 2) {
		err = -EINVAL;
		goto done;
	}
	err = fki_first_table_extent(&g->start, r->pa, r->size, &image.bytes);
	if (err)
		goto done;
	image.tables = first_tables(&g->start);
	/* Avoid reading a table page already marked bad by Linux. A new
	 * hardware error after the preflight remains possible. */
	for (i = 0; i < image.tables.nr_pages; i++) {
		if (is_page_hwpoison(pfn_to_page(pfn + image.tables.root_page + i))) {
			err = -EHWPOISON;
			goto done;
		}
	}
	image.data = kvmemdup((const unsigned char *)r->va + g->start.tables_begin,
			       image.bytes, GFP_KERNEL);
	if (!image.data) {
		err = -ENOMEM;
		goto done;
	}
	err = fki_first_layout_check(&g->start, r->pa, r->size, image.data, image.bytes);
	if (err)
		goto done;
	/* The MM allocator checks *every* base page before scrubbing any page
	 * or returning the allocation. Pinning the first one protects the
	 * loader's complete direct-map grant until its last service has closed.
	 */
	get_page(g->first);
	err = xnufusion_mm_create(generation, &g->loan, 1, spans, nr_spans, &image, out);
	if (err)
		put_page(g->first);
done:
	/* MM consumes and clears image only after successful creation. */
	kvfree(image.data);
	mutex_unlock(&staged_lock);
	return err;
}

/* The allocator owns the worker, generation and lifetime. The public
 * operation accepts only the original allocation slot and typed offsets.
 * No architecture/MM object is exported to the loader. */
int fki_exec_first_start_v2(int cpu, struct fki_region *r, const struct fki_first_start *start,
			    unsigned long long entry_kind)
{
	struct fki_staged_loan *g;
	struct xnufusion_mm_span span;
	struct xnufusion_mm_first_tables tables;
	struct kthread_worker *worker;
	int err;

	if (entry_kind != FKI_FIRST_STAGE_ONLY && entry_kind != FKI_FIRST_DIRECT_V1)
		return -EINVAL;
	if (!start || !r || cpu < 0 || cpu >= nr_cpu_ids || !cpu_online(cpu))
		return -EINVAL;
	if (!in_task() || !preemptible())
		return -EPERM;
	err = fki_exec_services_get();
	if (err)
		return err;
	mutex_lock(&first_start_lock);
	mutex_lock(&staged_lock);
	g = find_staged(r);
	if (!g || grant_handle(g) != r->handle) {
		err = -ENOENT;
		goto unlock;
	}
	if (!g->loan || g->worker) {
		err = -EBUSY;
		goto unlock;
	}
	/* Snapshot the synchronous request once. Validate and dispatch the
	 * same copy even when worker creation sleeps. */
	g->start = *start;
	if (g->start.grant_id != g->generation) {
		err = -ESTALE;
		goto unlock;
	}
	if (g->start.tables_begin >= g->start.tables_end || g->start.tables_end > g->start.grant_bytes ||
	    ((g->start.tables_begin | g->start.tables_end) & (FKI_FIRST_PAGE - 1))) {
		err = -EINVAL;
		goto unlock;
	}
	cpus_read_lock();
	worker = cpu_online(cpu) ? kthread_run_worker_on_cpu(cpu, 0, "fki-first/%u") : ERR_PTR(-ENODEV);
	cpus_read_unlock();
	if (IS_ERR(worker)) {
		err = PTR_ERR(worker);
		goto unlock;
	}
	g->worker = worker;
	/* The host MM borrows just boot_args and the EFI description, RO/NX. */
	span = (struct xnufusion_mm_span){ .offset_pages = g->start.args_offset >> PAGE_SHIFT, .nr_pages = 2 };
	tables = first_tables(&g->start);
	mutex_unlock(&staged_lock);
	err = bh_cpu_run_bound(worker, cpu, &g->cpu, r, &span, 1, &tables, g->generation, entry_kind);
	mutex_lock(&staged_lock);
	if (!g->cpu.task.epoch && !g->cpu.task.root && !g->cpu.task.lease.binding) {
		g->worker = NULL;
		g->cpu.worker = NULL;
		kthread_destroy_worker(worker);
	}
unlock:
	mutex_unlock(&staged_lock);
	mutex_unlock(&first_start_lock);
	fki_exec_services_put();
	return err;
}
FKI_EXPORT(fki_exec_first_start_v2);

int fki_exec_first_start(int cpu, struct fki_region *r, const struct fki_first_start *start)
{
	return fki_exec_first_start_v2(cpu, r, start, FKI_FIRST_STAGE_ONLY);
}
FKI_EXPORT(fki_exec_first_start);

void fki_contig_free(struct fki_region *r)
{
	struct fki_staged_loan *g;

	if (!r)
		return;
	fki_x86_contig_retry();
	mutex_lock(&first_start_lock);
	mutex_lock(&staged_lock);
	g = find_staged(r);
	if (g && grant_handle(g) == r->handle) {
		list_del(&g->node);
		*r = (struct fki_region){};
		g->region = NULL;
		if (!g->loan)
			put_page(g->first);
		finish_staged(g);
	}
	mutex_unlock(&staged_lock);
	mutex_unlock(&first_start_lock);
}
FKI_EXPORT(fki_contig_free);
#else

#ifdef CONFIG_X86_FKI_INTERVAL
#include "fki_x86_exec_api.h"
/* In-tree owner state is unavailable to an external FKI module. */
int fki_exec_first_start_v2(int cpu, struct fki_region *r, const struct fki_first_start *start,
			    unsigned long long entry_kind)
{
	return -EOPNOTSUPP;
}
FKI_EXPORT(fki_exec_first_start_v2);

int fki_exec_first_start(int cpu, struct fki_region *r, const struct fki_first_start *start)
{
	return fki_exec_first_start_v2(cpu, r, start, FKI_FIRST_STAGE_ONLY);
}
FKI_EXPORT(fki_exec_first_start);
#endif

#define FKI_CONTIG_CMA 1UL	/* handle bit 0: the pages came from the CMA area */

static void clear(void *va, unsigned long size)
{
	for (unsigned long off = 0; off < size; off += SZ_2M) {
		memset(va + off, 0, min_t(unsigned long, SZ_2M, size - off));
		cond_resched();
	}
}

int fki_contig_alloc(unsigned long size, struct fki_region *r)
{
	struct cma *area;
	unsigned long n;
	struct page *pg;

	if (!r || !size)
		return -EINVAL;
	if (size > ULONG_MAX - (SZ_2M - 1))
		return -EOVERFLOW;
	size = ALIGN(size, SZ_2M);
	area = dev_get_cma_area(NULL);
	if (area) {
		n = size >> PAGE_SHIFT;
		pg = cma_alloc(area, n, get_order(SZ_2M), true);	/* 2 MiB aligned: XNU's slide unit */
		if (pg) {
			*r = (struct fki_region){ .va = page_address(pg), .pa = page_to_phys(pg),
						  .size = n << PAGE_SHIFT,
						  .handle = (void *)((unsigned long)pg | FKI_CONTIG_CMA) };
			clear(r->va, r->size);
			return 0;
		}
	}
	/* alloc_contig_pages aligns a candidate range to its own size: a power of two */
	n = roundup_pow_of_two(size >> PAGE_SHIFT);
	if (n > (ULONG_MAX >> PAGE_SHIFT))
		return -EOVERFLOW;
	pg = alloc_contig_pages_noprof(n, GFP_KERNEL | GFP_DMA32 | __GFP_NOWARN, numa_node_id(), NULL);
	if (!pg)
		return -ENOMEM;
	*r = (struct fki_region){ .va = page_address(pg), .pa = page_to_phys(pg), .size = n << PAGE_SHIFT,
				  .handle = pg };
	clear(r->va, r->size);
	return 0;
}
FKI_EXPORT(fki_contig_alloc);

void fki_contig_free(struct fki_region *r)
{
	unsigned long h = (unsigned long)r->handle;

	if (!r->va)
		return;
	clear(r->va, r->size);
	if (h & FKI_CONTIG_CMA)
		cma_release(dev_get_cma_area(NULL), (struct page *)(h & ~FKI_CONTIG_CMA), r->size >> PAGE_SHIFT);
	else
		free_contig_range(page_to_pfn((struct page *)h), r->size >> PAGE_SHIFT);
	*r = (struct fki_region){ 0 };
}
FKI_EXPORT(fki_contig_free);
#endif
