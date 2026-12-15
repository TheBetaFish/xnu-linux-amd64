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
#include <linux/wait.h>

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
	bool cancelled;
};

/* Serialize first submissions. A stop must reach the worker during a run. */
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
/* A grant ID never repeats. The owner clears this only after the worker
 * has returned to Linux and settled the synchronous submission. */
static u64 running_first_id;
static DECLARE_WAIT_QUEUE_HEAD(first_join);
static unsigned int first_stoppers;
/* Odd while stop is open. A submission queued behind a running BSP must
 * observe a stop even if its own grant has not acquired a worker yet. */
static u64 first_stop_sequence;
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

/* Revoke before binding vetoes the first lease. After commit this uses
 * the interval's asynchronous recall. The binding remains pinned here. */
static void cancel_first_locked(struct fki_staged_loan *g)
{
	lockdep_assert_held(&staged_lock);
	if (g->cpu.binding)
		WARN_ON_ONCE(xnufusion_mm_revoke(g->cpu.binding, g->generation));
	/* staged_lock excludes a bind until the veto is sticky. */
	g->cancelled = true;
}

/* Match the active nonce while pinning the worker and its binding. The
 * submitter cannot join itself. A fatal signal still requires its normal
 * flush, worker-side MM drain and final acknowledgement below.
 */
static void cancel_running_locked(u64 generation)
{
	struct fki_staged_loan *g;

	lockdep_assert_held(&staged_lock);
	if (!generation || generation != running_first_id)
		return;
	list_for_each_entry(g, &staged_loans, node) {
		if (g->generation == generation) {
			cancel_first_locked(g);
			return;
		}
	}
	WARN_ON_ONCE(1);
}

void fki_x86_cancel_first(u64 generation)
{
	mutex_lock(&staged_lock);
	cancel_running_locked(generation);
	mutex_unlock(&staged_lock);
}

void fki_x86_stop_first(void)
{
	u64 id;

	mutex_lock(&staged_lock);
	if (!first_stoppers++)
		WRITE_ONCE(first_stop_sequence, first_stop_sequence + 1);
	id = running_first_id;
	cancel_running_locked(id);
	mutex_unlock(&staged_lock);
	if (id)
		wait_event(first_join, READ_ONCE(running_first_id) != id);
	mutex_lock(&staged_lock);
	if (!--first_stoppers)
		WRITE_ONCE(first_stop_sequence, first_stop_sequence + 1);
	mutex_unlock(&staged_lock);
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
		/* The worker released the CPU and MM lease. The binding still
		 * owns the pages until destroy completes, including any retry. */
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

/* The caller owns the exact live slot under staged_lock and has joined
 * any worker using it. This consumes g even on a retained return. Drop
 * the slot's service reference once outside staged_lock in either case.
 */
static int detach_staged_locked(struct fki_staged_loan *g)
{
	lockdep_assert_held(&staged_lock);
	list_del(&g->node);
	*g->region = (struct fki_region){};
	g->region = NULL;
	/* Successful MM bind transferred the loan and left a staging pin. */
	if (!g->loan)
		put_page(g->first);
	return finish_staged(g);
}

/* At most one allocator retry per allocation or explicit owner drain
 * after consumers release pins. Permanent allocator failures retain
 * their allocation and errno for inspection without further scheduling.
 */
static int retry_staged_locked(void)
{
	struct fki_staged_loan *g;
	int err = 0;

	lockdep_assert_held(&staged_lock);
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
	return err;
}

int fki_x86_contig_retry(void)
{
	int err;

	mutex_lock(&staged_lock);
	err = retry_staged_locked();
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
	if (!in_task() || !preemptible())
		return -EPERM;
	/* The loan pins service storage from admission through the loader's
	 * final release. The lifecycle owner never takes staged_lock under
	 * the service gate. A pending return blocks a new one-loan machine.
	 */
	err = fki_exec_services_get();
	if (err)
		return err;
	g = kzalloc(sizeof(*g), GFP_KERNEL);
	if (!g) {
		fki_exec_services_put();
		return -ENOMEM;
	}
	mutex_lock(&staged_lock);
	err = retry_staged_locked();
	if (err)
		goto fail;
	if (!list_empty(&staged_loans)) {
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
	fki_exec_services_put();
	return err;
}
FKI_LOADER_EXPORT(fki_contig_alloc);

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
	if (g->cancelled) {
		err = -ECANCELED;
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

/* After a successful detach, serialize the synchronous return with
 * quiesce before announcing the join. The copy gate is the provider's
 * existing shutdown mutex. No teardown or wait while holding that gate.
 * Quiesce and service put drop it before acquiring staged_lock.
 */
static int first_return_status_locked(void)
{
#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY)
	int err;

	lockdep_assert_held(&staged_lock);
	if (!fki_bsp_copy_begin())
		return -ESHUTDOWN;
	err = fki_fatal_signal_pending() ? -EINTR : 0;
	fki_bsp_copy_end();
	return err;
#else
	return -EOPNOTSUPP;
#endif
}

/* The allocator owns the worker, generation and lifetime. The public
 * operation accepts only the original allocation slot and typed offsets.
 * No architecture/MM object is exported to the loader. */
int fki_exec_first_start_v2(int cpu, struct fki_region *r, const struct fki_first_start *start,
			    unsigned long long entry_kind)
{
	struct fki_staged_loan *g;
	struct kthread_worker *worker;
	u64 stop_sequence = READ_ONCE(first_stop_sequence);
	bool drained, detach = false;
	int err;

	if (entry_kind != FKI_FIRST_STAGE_ONLY && entry_kind != FKI_FIRST_DIRECT_V1)
		return -EINVAL;
	if (!start || !r || cpu < 0 || cpu >= nr_cpu_ids || !cpu_online(cpu))
		return -EINVAL;
	/* This private tree pairs the normal built-in provider and v2.
	 * Staging, external modules and test profiles confer no entry right.
	 * The worker rechecks live platform, image, clocks and ownership. */
	if (entry_kind == FKI_FIRST_DIRECT_V1) {
		if (!IS_ENABLED(XNULINUX_FUSION_LOADER_V2) ||
		    !IS_ENABLED(CONFIG_X86_FKI_INTERVAL_ENTRY) ||
		    IS_ENABLED(CONFIG_X86_FKI_ENTRY_SELFTEST) ||
		    IS_ENABLED(CONFIG_X86_FKI_XROOT_SELFTEST) ||
		    !IS_ENABLED(CONFIG_STRICT_KERNEL_RWX) || !IS_ENABLED(CONFIG_STRICT_MODULE_RWX) ||
		    !IS_ENABLED(CONFIG_MITIGATION_PAGE_TABLE_ISOLATION) ||
		    !IS_ENABLED(CONFIG_HIGH_RES_TIMERS))
			return -EOPNOTSUPP;
		if (cpumask_test_cpu(cpu, current->cpus_ptr) ||
		    cpumask_test_cpu(cpu, &current->cpus_mask))
			return -EXDEV;
	}
	if (!in_task() || !preemptible())
		return -EPERM;
	err = fki_exec_services_get();
	if (err)
		return err;
	err = mutex_lock_killable(&first_start_lock);
	if (err) {
		fki_exec_services_put();
		return err;
	}
	mutex_lock(&staged_lock);
	if (fki_fatal_signal_pending()) {
		err = -EINTR;
		goto unlock;
	}
	g = find_staged(r);
	if (!g || grant_handle(g) != r->handle) {
		err = -ENOENT;
		goto unlock;
	}
	if (g->cancelled || (stop_sequence & 1) || stop_sequence != first_stop_sequence) {
		err = -ECANCELED;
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
	if (entry_kind == FKI_FIRST_DIRECT_V1) {
		size_t extent;

		err = fki_first_table_extent(&g->start, r->pa, r->size, &extent);
		if (err)
			goto unlock;
		if (g->cpu.halt_generation || g->cpu.halt_epoch || g->cpu.halt_sequence) {
			err = -ESTALE;
			goto unlock;
		}
	}
	cpus_read_lock();
	worker = cpu_online(cpu) ? kthread_run_worker_on_cpu(cpu, 0, "fki-first/%u") : ERR_PTR(-ENODEV);
	cpus_read_unlock();
	if (IS_ERR(worker)) {
		err = PTR_ERR(worker);
		goto unlock;
	}
	g->worker = worker;
	WRITE_ONCE(running_first_id, g->generation);
	mutex_unlock(&staged_lock);
	/* A release may now revoke, but retains the descriptor and staging
	 * pin until this submission acknowledges the worker's return. */
	err = bh_cpu_run_bound(worker, cpu, &g->cpu, r, &g->start, g->generation, entry_kind);
	mutex_lock(&staged_lock);
	/* Only a completed worker can surrender the grant. Servicing a
	 * hostcall keeps this submission active, including its staging pin.
	 * The active ID excludes a racing free until we publish the join. */
	drained = !g->cpu.task.epoch && !g->cpu.task.root && !g->cpu.task.lease.binding &&
		  !g->cpu.entry_cpu && !g->cpu.clock_bound;
	if (!err) {
		if (g->cancelled || stop_sequence != first_stop_sequence)
			err = -ECANCELED;
		else if (entry_kind != FKI_FIRST_DIRECT_V1 || !g->cpu.halt_epoch ||
			 !g->cpu.halt_sequence || g->cpu.halt_generation != g->generation)
			err = -EPROTO;
		else if (!drained || g->cpu.task.lease.generation ||
			 g->cpu.task.interval.slot_cpu != nr_cpu_ids)
			err = -EBUSY;
		else if (running_first_id != g->generation || g->start.grant_id != g->generation ||
			 g->cpu.generation != g->generation || g->worker != worker ||
			 g->cpu.worker != worker || !g->cpu.binding || g->loan ||
			 g->region != r || grant_handle(g) != r->handle)
			err = -ESTALE;
		else
			detach = true;
	}
	/* A failed drain still owns the CPU block or the clock, even if the
	 * Linux task MM has already been released. Retry on this worker. */
	if (drained) {
		g->worker = NULL;
		g->cpu.worker = NULL;
		kthread_destroy_worker(worker);
	}
	if (detach) {
		err = detach_staged_locked(g);
		if (!err)
			err = first_return_status_locked();
	}
	/* g may be gone. Publish the join only after final disposition.
	 * Waiters relookup the original slot and generation under the lock. */
	WRITE_ONCE(running_first_id, 0);
	wake_up_all(&first_join);
unlock:
	mutex_unlock(&staged_lock);
	mutex_unlock(&first_start_lock);
	if (detach)
		fki_exec_services_put(); /* detached slot, including a retained failure */
	fki_exec_services_put(); /* v2 submission */
	if (err)
		return err < 0 ? err : -EPROTO;
	return detach ? 0 : -EPROTO;
}
FKI_LOADER_EXPORT(fki_exec_first_start_v2);

int fki_exec_first_start(int cpu, struct fki_region *r, const struct fki_first_start *start)
{
	return fki_exec_first_start_v2(cpu, r, start, FKI_FIRST_STAGE_ONLY);
}
FKI_EXPORT(fki_exec_first_start);

void fki_contig_free(struct fki_region *r)
{
	struct fki_staged_loan *g;
	u64 id;

	if (!r)
		return;
	mutex_lock(&staged_lock);
	g = find_staged(r);
	if (!g || grant_handle(g) != r->handle)
		goto out;
	id = g->generation;
	if (running_first_id == id) {
		cancel_first_locked(g);
		mutex_unlock(&staged_lock);
		wait_event(first_join, READ_ONCE(running_first_id) != id);
		mutex_lock(&staged_lock);
		/* A concurrent free may have detached or reused this slot. */
		g = find_staged(r);
		if (!g || g->generation != id || grant_handle(g) != r->handle)
			goto out;
	}
	detach_staged_locked(g);
	mutex_unlock(&staged_lock);
	/* Exactly one put per detached slot, including retained returns. */
	fki_exec_services_put();
	return;
out:
	mutex_unlock(&staged_lock);
}
FKI_LOADER_EXPORT(fki_contig_free);
#else

#if defined(XNULINUX_HOSTED_V2) && (!defined(MODULE) || defined(CONFIG_X86_FKI_INTERVAL))
#error Hosted v2 is a module component on a non-interval target
#endif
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

static int hosted_alloc(unsigned long size, struct fki_region *r)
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

static void hosted_free(struct fki_region *r)
{
	unsigned long h = (unsigned long)r->handle;

	if (!r->va)
		return;
	clear(r->va, r->size);
	if (h & FKI_CONTIG_CMA) {
		bool freed = cma_release(dev_get_cma_area(NULL),
					 (struct page *)(h & ~FKI_CONTIG_CMA), r->size >> PAGE_SHIFT);

#ifdef XNULINUX_HOSTED_V2
		if (WARN_ON_ONCE(!freed))
			return;
#else
		(void)freed;
#endif
	} else {
		free_contig_range(page_to_pfn((struct page *)h), r->size >> PAGE_SHIFT);
	}
	*r = (struct fki_region){ 0 };
}
#ifdef XNULINUX_HOSTED_V2
#include <linux/mutex.h>
#include <linux/slab.h>
#include "fki_first_layout.h"

/* Single first grant on the Hosted v2 path. Keep the real allocator
 * handle private and serialize validation and release on the same slot.
 * No private Linux MM/entry services are available to this module. */
static DEFINE_MUTEX(hosted_lock);
static struct fki_region hosted_backing;
static struct fki_region *hosted_slot;
static u64 hosted_generation;
static bool hosted_retained;

int fki_contig_alloc(unsigned long size, struct fki_region *r)
{
	int rc;

	if (!r || !in_task() || !preemptible())
		return -EINVAL;
	mutex_lock(&hosted_lock);
	if (hosted_slot || hosted_retained)
		rc = -EBUSY;
	else if (hosted_generation == U64_MAX)
		rc = -EOVERFLOW;
	else if (r->handle || r->va || r->size || r->pa)
		rc = -ESTALE;
	else {
		rc = hosted_alloc(size, &hosted_backing);
		if (!rc) {
			hosted_slot = r;
			*r = hosted_backing;
			r->handle = (void *)(unsigned long)++hosted_generation;
		}
	}
	mutex_unlock(&hosted_lock);
	return rc;
}

void fki_contig_free(struct fki_region *r)
{
	if (!r)
		return;
	mutex_lock(&hosted_lock);
	if (r == hosted_slot && (unsigned long)r->handle == hosted_generation &&
	    r->va == hosted_backing.va && r->pa == hosted_backing.pa &&
	    r->size == hosted_backing.size) {
		hosted_free(&hosted_backing);
		/* A failed CMA release permanently retires this instance.
		 * Keep its backing private. Never retain a caller pointer. */
		hosted_retained = !!hosted_backing.va;
		*r = (struct fki_region){};
		hosted_slot = NULL;
	}
	mutex_unlock(&hosted_lock);
}

/* Component only. No new module export. The existing table withholds
 * v2. Validate the exact same immutable request and serialized tables
 * as the built-in implementation. Staging is never a successful boot. */
int fki_exec_first_start_v2(int cpu, struct fki_region *r,
			    const struct fki_first_start *request, unsigned long long kind)
{
	struct fki_first_start s;
	void *image;
	size_t bytes;
	int rc;

	if (!request || !r || cpu < 0 || cpu >= nr_cpu_ids || !cpu_online(cpu) ||
	    (kind != FKI_FIRST_STAGE_ONLY && kind != FKI_FIRST_DIRECT_V1))
		return -EINVAL;
	if (!in_task() || !preemptible())
		return -EPERM;
	mutex_lock(&hosted_lock);
	s = *request;
	rc = -ESTALE;
	if (r != hosted_slot || s.grant_id != hosted_generation ||
	    (unsigned long)r->handle != hosted_generation ||
	    r->va != hosted_backing.va || r->pa != hosted_backing.pa ||
	    r->size != hosted_backing.size)
		goto out;
	rc = fki_first_table_extent(&s, hosted_backing.pa, hosted_backing.size, &bytes);
	if (rc)
		goto out;
	image = kvmalloc(bytes, GFP_KERNEL);
	if (!image) {
		rc = -ENOMEM;
		goto out;
	}
	memcpy(image, (u8 *)hosted_backing.va + s.tables_begin, bytes);
	rc = fki_first_layout_check(&s, hosted_backing.pa, hosted_backing.size, image, bytes);
	kvfree(image);
	if (!rc)
		rc = -EOPNOTSUPP; /* DIRECT HOLD. No fallback to legacy execution. */
out:
	mutex_unlock(&hosted_lock);
	return rc;
}
#else
int fki_contig_alloc(unsigned long size, struct fki_region *r)
{
	return hosted_alloc(size, r);
}

void fki_contig_free(struct fki_region *r)
{
	hosted_free(r);
}
#endif
FKI_EXPORT(fki_contig_alloc);
FKI_EXPORT(fki_contig_free);
#endif
