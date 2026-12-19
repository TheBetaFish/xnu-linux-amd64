// SPDX-License-Identifier: GPL-2.0-only
/* Private built-in Linux resource for one direct-execution interval. */
#include <linux/cma.h>
#include <linux/completion.h>
#include <linux/dma-map-ops.h>
#include <linux/err.h>
#include <linux/log2.h>
#include <linux/highmem.h>
#include <linux/mm.h>
#include <linux/mmu_notifier.h>
#include <linux/mutex.h>
#include <linux/overflow.h>
#include <linux/sched/mm.h>
#include <linux/security.h>
#include <linux/sched/task.h>
#include <linux/sizes.h>
#include <linux/slab.h>
#include <asm/processor.h>
#include <asm/fki_interval.h>
#include <asm/xnufusion_mm.h>
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
#include <asm/fki_switch.h>
#endif

struct xnufusion_mm_loan {
	struct page *first;
	unsigned long nr_pages;
	struct cma *area;
	bool bound;
};

static struct page *loan_page(const struct xnufusion_mm_loan *l, unsigned long n)
{
	return pfn_to_page(page_to_pfn(l->first) + n);
}

static void scrub_loan(struct xnufusion_mm_loan *l)
{
	unsigned long i;

	for (i = 0; i < l->nr_pages; i++) {
		clear_highpage(loan_page(l, i));
		cond_resched();
	}
}

int xnufusion_mm_alloc_loan(unsigned long n, struct xnufusion_mm_loan **out)
{
	struct xnufusion_mm_loan *l;

	if (!out || *out || !n || (n & ((SZ_2M >> PAGE_SHIFT) - 1)))
		return -EINVAL;
	if (n > (ULONG_MAX >> PAGE_SHIFT))
		return -EOVERFLOW;
	l = kzalloc(sizeof(*l), GFP_KERNEL);
	if (!l)
		return -ENOMEM;
	l->area = dev_get_cma_area(NULL);
	if (l->area)
		l->first = cma_alloc(l->area, n, get_order(SZ_2M), true);
	if (!l->first) {
		n = roundup_pow_of_two(n);
		if (n > (ULONG_MAX >> PAGE_SHIFT)) {
			kfree(l);
			return -EOVERFLOW;
		}
		l->area = NULL;
		l->first = alloc_contig_pages_noprof(n, GFP_KERNEL | GFP_DMA32 | __GFP_NOWARN,
						    numa_node_id(), NULL);
	}
	if (!l->first) {
		kfree(l);
		return -ENOMEM;
	}
	l->nr_pages = n;
	scrub_loan(l);
	*out = l;
	return 0;
}

int xnufusion_mm_loan_bounds(const struct xnufusion_mm_loan *l,
			    unsigned long *pfn, unsigned long *nr_pages)
{
	if (!l || !pfn || !nr_pages)
		return -EINVAL;
	*pfn = page_to_pfn(l->first);
	*nr_pages = l->nr_pages;
	return 0;
}

static int retire_loan(struct xnufusion_mm_loan *l)
{
	unsigned long i;

	/* Allocator owns the only original reference. Check all pages before
	 * either scrubbing or returning any; a borrower must drop its pins.
	 * The closed binding is unreachable by any new mapping or legal pin.
	 */
	for (i = 0; i < l->nr_pages; i++) {
		struct page *page = loan_page(l, i);

		/* Refcount ownership does not exclude a known machine error.
		 * Check before the first write, retaining the complete loan.
		 */
		if (is_page_hwpoison(page))
			return -EHWPOISON;
		if (page_count(page) != 1)
			return -EBUSY;
	}
	scrub_loan(l);
	if (l->area) {
		if (!cma_release(l->area, l->first, l->nr_pages))
			return -EIO;
	} else {
		free_contig_range(page_to_pfn(l->first), l->nr_pages);
	}
	kfree(l);
	return 0;
}

int xnufusion_mm_free_loan(struct xnufusion_mm_loan **loan)
{
	int err;

	if (!loan || !*loan)
		return -EINVAL;
	if ((*loan)->bound)
		return -EBUSY;
	err = retire_loan(*loan);
	if (!err)
		*loan = NULL;
	return err;
}

struct xnufusion_mm_binding {
	struct mutex lock;
	struct mmu_interval_notifier watch;
	bool destroying;
	struct mm_struct *mm;
	struct task_struct *creator;
	struct task_struct *holder;
	struct xnufusion_mm_lease *active;
	struct fki_interval *cpu_interval;
	u64 cpu_epoch;
	u64 generation;
	bool revoked;
	struct xnufusion_mm_first_tables first_tables;
	const unsigned char *first_table_data;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	/* Immutable import belongs to the binding. Only the live slot borrows
	 * its paired CPU block. Lease release retires the view before CPU release. */
	struct fki_view *view;
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
	unsigned int notifier_acks;
#endif
	bool first_prepared;
	/* The loader identity view remains the immutable per-PFN rights
	 * ceiling after Idle drops the low identity alias. Never republish it. */
	struct fki_view *ceiling;
	/* CPL3 member of the published task pair; NULL while Idle. */
	struct fki_view *uview;
	unsigned long idle_root, idle_end;
	struct fki_view_seal seal;
	u64 view_sequence;
	struct completion withdrawn;
#endif
	size_t nr_loans;
	struct xnufusion_mm_loan *loans[];
};

/* Binding lifetime is pinned by the interval notifier until remove() joins
 * all callbacks. Revocation is sticky. No mapping is installed from a
 * speculative VA lookup, so readers need no read_begin/read_retry loop.
 */
static bool invalidate_host_span(struct mmu_interval_notifier *watch,
				 const struct mmu_notifier_range *range,
				 unsigned long cur_seq)
{
	struct xnufusion_mm_binding *b = container_of(watch, struct xnufusion_mm_binding, watch);

	/* Taking the binding mutex and joining a landing can sleep. Linux
	 * retries a nonblockable range instead of proceeding with its zap.
	 */
	if (!mmu_notifier_range_blockable(range))
		return false;
	mutex_lock(&b->lock);
	/* As in explicit revoke, serialize the veto against a last ABI 9
	 * copy under interval_lock while the binding remains pinned. */
	if (b->cpu_interval)
		WARN_ON_ONCE(fki_interval_revoke(b->cpu_interval, b->cpu_epoch));
	b->revoked = true;
	mmu_interval_set_seq(watch, cur_seq);
	mutex_unlock(&b->lock);
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	/* No timeout and no binding, interval or hotplug lock across the
	 * wait. Landing needs none of the invalidating task's MM locks.
	 */
	wait_for_completion(&b->withdrawn);
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
	mutex_lock(&b->lock);
	b->notifier_acks++;
	mutex_unlock(&b->lock);
#endif
#endif
	return true;
}

#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
bool xnufusion_test_notifier_receipt(struct xnufusion_mm_binding *b, bool *in_entry)
{
	bool received;

	mutex_lock(&b->lock);
	*in_entry = b->view && fki_view_test_recalled_in_entry(b->view);
	received = b->notifier_acks && b->revoked &&
		   completion_done(&b->withdrawn) && b->view &&
		   !fki_view_published(b->view) && fki_view_drained(b->view);
	mutex_unlock(&b->lock);
	return received;
}
#endif

static const struct mmu_interval_notifier_ops host_span_ops = {
	.invalidate = invalidate_host_span,
};

/* check_geometry has established strict ordering and address bounds. One
 * interval covers all mapped VMAs in this private mm, conservatively
 * including any unused gap. Caller owns the new mm's mmap write lock.
 */
static int watch_host_spans(struct xnufusion_mm_binding *b,
			    struct xnufusion_mm_loan **loans,
			    const struct xnufusion_mm_span *spans, size_t count)
{
	const struct xnufusion_mm_span *last = &spans[count - 1];
	unsigned long first_pfn = page_to_pfn(loans[spans->loan]->first) + spans->offset_pages;
	unsigned long end_pfn = page_to_pfn(loans[last->loan]->first) + last->offset_pages + last->nr_pages;

	return mmu_interval_notifier_insert_locked(&b->watch, b->mm,
						   first_pfn << PAGE_SHIFT,
						   (end_pfn - first_pfn) << PAGE_SHIFT,
						   &host_span_ops);
}

/* Last mm_users tears down VMAs/PTEs. A lazy CPU or other Linux subsystem
 * can retain mm_count after that. Keep the creator valid through exit_mmap
 * and withdraw its pointer before dropping its task reference.
 */
static void put_binding_mm(struct xnufusion_mm_binding *b)
{
	struct mm_struct *mm = b->mm;

	/* Removal may wait for invalidate_host_span(). Neither the binding
	 * mutex nor the mmap write lock may be held here. */
	if (b->watch.mm)
		mmu_interval_notifier_remove(&b->watch);
	mmgrab(mm);
	mmput(mm);
#ifdef CONFIG_MEMCG
	RCU_INIT_POINTER(mm->owner, NULL);
	synchronize_rcu();
#endif
	mmdrop(mm);
	b->mm = NULL;
	put_task_struct(b->creator);
	b->creator = NULL;
}

static vm_fault_t loan_fault(const struct vm_special_mapping *mapping,
			     struct vm_area_struct *vma, struct vm_fault *vmf)
{
	/* Mapping holes are never resolved through an implicit grant. */
	return VM_FAULT_SIGBUS;
}

static const struct vm_special_mapping loan_mapping = {
	.name = "[xnufusion-loan]",
	.fault = loan_fault,
};

static int check_geometry(struct xnufusion_mm_loan **loans, size_t nr_loans,
			  const struct xnufusion_mm_span *spans, size_t nr_spans)
{
	unsigned long start, end, previous = 0;
	size_t i;

	for (i = 0; i < nr_loans; i++) {
		if (!loans[i] || loans[i]->bound || !loans[i]->nr_pages)
			return -EINVAL;
		start = page_to_pfn(loans[i]->first);
		if (start < previous || check_add_overflow(start, loans[i]->nr_pages, &end))
			return -EINVAL;
		previous = end;
	}

	previous = 0;
	for (i = 0; i < nr_spans; i++) {
		const struct xnufusion_mm_span *s = &spans[i];
		const struct xnufusion_mm_loan *l;

		if (s->loan >= nr_loans || !s->nr_pages)
			return -EINVAL;
		l = loans[s->loan];
		if (s->offset_pages >= l->nr_pages ||
		    s->nr_pages > l->nr_pages - s->offset_pages)
			return -ERANGE;
		start = page_to_pfn(l->first) + s->offset_pages;
		end = start + s->nr_pages;
		if (!start || start < previous || end > (TASK_SIZE_MAX >> PAGE_SHIFT) ||
		    (start << PAGE_SHIFT) < READ_ONCE(mmap_min_addr))
			return -ERANGE;
		previous = end;
	}
	return 0;
}

static int map_span(struct mm_struct *mm, const struct xnufusion_mm_loan *l,
		    const struct xnufusion_mm_span *s)
{
	unsigned long start = page_to_pfn(l->first) + s->offset_pages;
	unsigned long addr = start << PAGE_SHIFT;
	struct vm_area_struct *vma;
	struct page *pages[32];
	unsigned long off = 0;

	vma = _install_special_mapping(mm, addr, s->nr_pages << PAGE_SHIFT,
			VM_READ | VM_MAYREAD | VM_MIXEDMAP | VM_DONTCOPY | VM_DONTDUMP,
			&loan_mapping);
	if (IS_ERR(vma))
		return PTR_ERR(vma);
	if ((vma->vm_flags & (VM_READ | VM_WRITE | VM_EXEC | VM_MAYWRITE | VM_MAYEXEC)) != VM_READ ||
	    !(pgprot_val(vma->vm_page_prot) & _PAGE_NX) ||
	    (pgprot_val(vma->vm_page_prot) & _PAGE_RW))
		return -EACCES;
	while (off < s->nr_pages) {
		unsigned long count = min_t(unsigned long, ARRAY_SIZE(pages), s->nr_pages - off);
		unsigned long i, left = count;
		int err;

		for (i = 0; i < count; i++) {
			struct page *page = pfn_to_page(start + off + i);

			if (PageCompound(page) || PageReserved(page) || is_zone_device_page(page))
				return -EINVAL;
			pages[i] = page;
		}
		err = vm_insert_pages(vma, addr + (off << PAGE_SHIFT), pages, &left);
		if (err || left)
			return err ? err : -EIO;
		off += count;
		cond_resched();
	}
	return 0;
}

int xnufusion_mm_create(u64 generation, struct xnufusion_mm_loan **loans,
		       size_t nr_loans, const struct xnufusion_mm_span *spans,
		       size_t nr_spans, struct xnufusion_mm_first_image *image,
		       struct xnufusion_mm_binding **out)
{
	struct xnufusion_mm_first_tables first_tables = {};
	struct xnufusion_mm_binding *b;
	size_t i;
	int err;

	if (!out || *out || !generation || !loans || !nr_loans || !spans || !nr_spans)
		return -EINVAL;
	if (!(current->flags & PF_KTHREAD) || current->mm)
		return -EPERM;
	/* Bounds from XNLP v1. */
	if (nr_loans > 64 || nr_spans > 256)
		return -E2BIG;
	err = check_geometry(loans, nr_loans, spans, nr_spans);
	if (err)
		return err;
	if (image) {
		/* The allocation registry holds its lock until the loan is consumed.
		 * Keep a value copy independent of the loader and worker arguments. */
		first_tables = image->tables;
		if (first_tables.nr_pages < 7 || first_tables.root_page >= loans[0]->nr_pages ||
		    first_tables.nr_pages > loans[0]->nr_pages - first_tables.root_page ||
		    first_tables.nr_pages > 7 + (loans[0]->nr_pages >> 9) ||
		    first_tables.nr_pages > 7 + 4 * 512)
			return -ERANGE;
		if (!image->data || image->bytes != first_tables.nr_pages * PAGE_SIZE)
			return -EINVAL;
	}
	b = kzalloc(struct_size(b, loans, nr_loans), GFP_KERNEL);
	if (!b)
		return -ENOMEM;
	b->mm = mm_alloc();
	if (!b->mm) {
		kfree(b);
		return -ENOMEM;
	}
	/* mm_init_owner() records current. Preserve the creator and normal
	 * Linux charging during the detached mm's lifetime.
	 */
	b->creator = current;
	get_task_struct(b->creator);
	mutex_init(&b->lock);
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	init_completion(&b->withdrawn);
	complete_all(&b->withdrawn);	/* no published view */
#endif
	mmap_write_lock(b->mm);
	err = watch_host_spans(b, loans, spans, nr_spans);
	if (!err) {
		for (i = 0; i < nr_spans; i++) {
			err = map_span(b->mm, loans[spans[i].loan], &spans[i]);
			if (err)
				break;
		}
	}
	mmap_write_unlock(b->mm);
	mutex_lock(&b->lock);
	if (!err && b->revoked)
		err = -ESTALE;
	if (!err) {
		b->generation = generation;
		b->first_tables = first_tables;
		if (image) {
			b->first_table_data = image->data;
			*image = (struct xnufusion_mm_first_image){};
		}
		b->nr_loans = nr_loans;
		for (i = 0; i < nr_loans; i++) {
			loans[i]->bound = true;
			b->loans[i] = loans[i];
		}
		memset(loans, 0, nr_loans * sizeof(*loans));
		*out = b;
	}
	mutex_unlock(&b->lock);
	if (err) {
		/* Unsubscribe before tearing down any partial mapping. All loans
		 * are still held by the caller. */
		put_binding_mm(b);
		kfree(b);
	}
	return err;
}

int xnufusion_mm_acquire(struct xnufusion_mm_binding *b, u64 generation,
			struct xnufusion_mm_lease *lease)
{
	int err = 0;

	if (!b || !lease || lease->binding)
		return -EINVAL;
	if (!(current->flags & PF_KTHREAD) || current->mm)
		return -EPERM;
	mutex_lock(&b->lock);
	if (generation != b->generation)
		err = -ESTALE;
	else if (b->revoked)
		err = -ESHUTDOWN;
	else if (b->active)
		err = -EBUSY;
	else {
		lease->binding = b;
		lease->generation = generation;
		b->holder = current;
		get_task_struct(b->holder);
		b->active = lease;
	}
	mutex_unlock(&b->lock);
	return err;
}

/* Pair the grant generation and CPU epoch under the binding mutex.
 * A memory revoke wins before publication or vetoes that exact CPU epoch.
 * The interval lock nests inside the binding mutex, never in reverse.
 */
int xnufusion_mm_bind_interval(struct xnufusion_mm_lease *lease,
			       struct fki_interval *interval, u64 epoch)
{
	struct xnufusion_mm_binding *b;
	int rc = 0;

	if (!lease || !lease->binding || !interval || !epoch)
		return -EINVAL;
	b = lease->binding;
	mutex_lock(&b->lock);
	if (b->active != lease || b->generation != lease->generation)
		rc = -ESTALE;
	else if (b->holder != current)
		rc = -EPERM;
	else if (b->revoked)
		rc = -ESHUTDOWN;
	else if (b->cpu_interval)
		rc = -EBUSY;
	else {
		rc = fki_interval_claim_mm(interval, epoch, lease, b->mm);
		if (!rc) {
			b->cpu_interval = interval;
			b->cpu_epoch = epoch;
		}
	}
	mutex_unlock(&b->lock);
	return rc;
}

/* The caller still owns a writable staging alias. This is a point-in-time
 * comparison before prepare; it neither freezes those pages nor grants entry.
 * Recheck only the pinned table block, through the MM-owned first allocation. */
static int check_first_table_bytes(const struct xnufusion_mm_binding *b)
{
	const struct xnufusion_mm_first_tables *t = &b->first_tables;
	unsigned long i;

	for (i = 0; i < t->nr_pages; i++) {
		struct page *page = loan_page(b->loans[0], t->root_page + i);
		void *addr;
		int diff;

		if (is_page_hwpoison(page))
			return -EHWPOISON;
		addr = kmap_local_page(page);
		diff = memcmp(addr, b->first_table_data + i * PAGE_SIZE, PAGE_SIZE);
		kunmap_local(addr);
		if (diff)
			return -ESTALE;
		cond_resched();
	}
	return 0;
}

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
static bool b_view_pending(const struct xnufusion_mm_binding *b)
{
	return b->view || b->uview || b->ceiling;
}

static int free_binding_views(struct xnufusion_mm_binding *b)
{
	int rc = fki_view_free(b->uview);

	if (rc)
		return rc;
	b->uview = NULL;
	rc = fki_view_free(b->view);
	if (rc)
		return rc;
	b->view = NULL;
	rc = fki_view_free(b->ceiling);
	if (!rc)
		b->ceiling = NULL;
	return rc;
}

/* The caller owns the active lease and the unpublished view. That lease
 * pins the binding, snapshot and loan across the unlocked allocation.
 * Reclaim can invalidate this mm, so all GFP_KERNEL allocations (including
 * the transition mapping) run outside the notifier's binding mutex.
 */
static int build_first_view(struct xnufusion_mm_binding *b, unsigned long grant_pfn,
			    struct fki_cpu *cpu)
{
	const struct xnufusion_mm_first_tables *t = &b->first_tables;
	struct fki_view_import in = {
		.image = b->first_table_data,
		.nr_pages = t->nr_pages,
		.table_pa = PFN_PHYS(grant_pfn + t->root_page),
		.leaf_pa = PFN_PHYS(grant_pfn),
		.leaf_bytes = PFN_PHYS(b->loans[0]->nr_pages),
	};
	struct fki_view *v = b->view;
	int rc = 0;

	lockdep_assert_held(&b->lock);
	if (b->ceiling || (v && fki_view_published(v)))
		return -EBUSY;
	if (v && !cpu)
		return 0;
	if (!fki_cpu_host_supported())
		return -EOPNOTSUPP;
	b->view = NULL;
	mutex_unlock(&b->lock);
	if (!v) {
		v = fki_view_alloc();
		rc = v ? fki_view_import(v, &in) : -ENOMEM;
	}
	if (!rc && cpu)
		rc = fki_cpu_map_into(cpu, v);
	mutex_lock(&b->lock);
	if (!rc && b->revoked)
		rc = -ECANCELED;
	if (rc) {
		WARN_ON_ONCE(fki_view_free(v));
		return rc;
	}
	b->view = v;
	b->first_prepared = true;
	return 0;
}
#else
static bool b_view_pending(const struct xnufusion_mm_binding *b)
{
	return false;
}

static int build_first_view(struct xnufusion_mm_binding *b, unsigned long grant_pfn,
			    struct fki_cpu *cpu)
{
	return -EOPNOTSUPP;	/* no Linux-owned entry/landing in this kernel */
}
#endif

int xnufusion_mm_prepare_first(struct xnufusion_mm_lease *lease,
			       struct fki_interval *interval, u64 epoch, u64 map_generation,
			       unsigned long first_pfn, unsigned long first_nr_pages,
			       const struct xnufusion_mm_first_tables *tables, u64 *sequence)
{
	struct xnufusion_mm_binding *b;
	unsigned long pfn, nr_pages;
	int rc;

	if (!lease || !lease->binding || !interval || !epoch || !map_generation ||
	    !first_nr_pages || !tables || !sequence)
		return -EINVAL;
	if (!in_task() || !preemptible())
		return -EPERM;
	b = lease->binding;
	mutex_lock(&b->lock);
	if (b->holder != current || current->mm != b->mm) {
		rc = -EPERM;
	} else if (b->active != lease || lease->generation != map_generation ||
		   b->generation != map_generation || b->cpu_interval != interval ||
		   b->cpu_epoch != epoch) {
		rc = -ESTALE;
	} else if (b->revoked) {
		rc = -ECANCELED;
	} else {
		rc = xnufusion_mm_loan_bounds(b->loans[0], &pfn, &nr_pages);
		if (!rc && (pfn != first_pfn || nr_pages != first_nr_pages))
			rc = -ERANGE;
		if (!rc && (!b->first_tables.nr_pages ||
			    tables->root_page != b->first_tables.root_page ||
			    tables->nr_pages != b->first_tables.nr_pages))
			rc = -ESTALE;
		if (!rc)
			rc = fki_interval_check_mm(interval, epoch, lease, b->mm);
		if (!rc)
			rc = check_first_table_bytes(b);
		/*
		 * The hardware root is built from the MM-owned validated image,
		 * not from the loan: later writes to the loaned tables or the
		 * staging alias cannot change what a CPU walks. No sequence is
		 * assigned here; publication and commit happen later.
		 */
		if (!rc)
			rc = build_first_view(b, pfn, NULL);
	}
	mutex_unlock(&b->lock);
	return rc;
}

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
/*
 * Map this CPU block's transition pages into the root and publish the root
 * for the bound interval. Same owner checks as prepare_first(). After this,
 * fki_interval_run() may load the root on c->cpu; retire_mm() (via
 * release()) verifies withdrawal before the view can be freed.
 */
int xnufusion_mm_publish_first(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			       u64 epoch, struct fki_cpu *c)
{
	struct xnufusion_mm_binding *b;
	int rc;

	if (!lease || !lease->binding || !interval || !epoch || !c)
		return -EINVAL;
	if (!in_task() || !preemptible())
		return -EPERM;
	b = lease->binding;
	mutex_lock(&b->lock);
	if (b->holder != current || current->mm != b->mm) {
		rc = -EPERM;
	} else if (b->active != lease || b->generation != lease->generation ||
		   b->cpu_interval != interval || b->cpu_epoch != epoch) {
		rc = -ESTALE;
	} else if (b->revoked) {
		rc = -ECANCELED;
	} else if (!b->first_prepared || b->ceiling) {
		rc = -ENOENT;
	} else if (b->view && fki_view_published(b->view)) {
		rc = -EBUSY;
	} else {
		rc = fki_interval_check_mm(interval, epoch, lease, b->mm);
		/* check_mm verified the actual reserved CPU. The bound lease
		 * keeps slot_cpu stable until release under this same mutex.
		 */
		if (!rc && c->cpu != interval->slot_cpu)
			rc = -EXDEV;
		if (!rc)
			rc = build_first_view(b, page_to_pfn(b->loans[0]->first), c);
		if (!rc) {
			rc = fki_interval_publish_view(interval, epoch, lease, b->mm,
						       b->view, c, &b->withdrawn);
			/* Only the final commit writes c. Drop every partially
			 * installed PTE. A retry imports the immutable snapshot.
			 */
			if (rc && !WARN_ON_ONCE(fki_view_free(b->view)))
				b->view = NULL;
		}
	}
	mutex_unlock(&b->lock);
	return rc;
}

/*
 * The lease pins the CPU, loan, previous view and rights ceiling while the
 * binding mutex is dropped for the sleeping copy. The single BSP has landed
 * and discharged its TLB obligation before service. A notifier may still
 * veto this commit. It never needs to wait for the copy with our lock held.
 */
static int commit_kernel_view(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			      u64 epoch, u64 sequence, struct fki_cpu *cpu,
			      unsigned long root_pa, unsigned long end_pa, bool sync,
			      const struct fki_view_seal *request, unsigned long user_pa)
{
	struct fki_view *next, *prev, *unext = NULL, *uprev;
	struct xnufusion_mm_binding *b;
	struct fki_view_import in = {}, uin;
	u8 *klevels = NULL, *ulevels = NULL;
	struct xnufusion_mm_loan *loan;
	unsigned long off, args_pa;
	int rc;

	if (!lease || !lease->binding || !interval || !epoch || !sequence || !cpu ||
	    ((root_pa | user_pa | end_pa) & ~PAGE_MASK))
		return -EINVAL;
	if (user_pa && (!sync || request || root_pa == user_pa))
		return -EINVAL;
	if (!in_task() || !preemptible())
		return -EPERM;
	b = lease->binding;
	mutex_lock(&b->lock);
	prev = b->view;
	uprev = b->uview;
	if (b->holder != current || current->mm != b->mm) {
		rc = -EPERM;
		goto unlock;
	}
	if (b->active != lease || b->generation != lease->generation ||
	    b->cpu_epoch != epoch || b->cpu_interval != interval ||
	    sequence <= b->view_sequence) {
		rc = -ESTALE;
		goto unlock;
	}
	if (b->revoked || !prev || !fki_view_published(prev)) {
		rc = -ECANCELED;
		goto unlock;
	}
	if (!!b->ceiling != sync || !b->first_prepared || !fki_view_drained(prev) ||
	    (uprev && !fki_view_drained(uprev))) {
		rc = -EBUSY;
		goto unlock;
	}
	/* Both task roots must be new allocations beyond the sealed image,
	 * loader and Idle tables. A request cannot select a task with
	 * the Idle ABI or confuse the previous extent with a new limit. */
	if (sync && (end_pa != b->idle_end || (!user_pa && root_pa != b->idle_root))) {
		rc = -ESTALE;
		goto unlock;
	}
	if (user_pa && (!b->seal.end || root_pa < b->idle_end || user_pa < b->idle_end)) {
		if (IS_ENABLED(CONFIG_DEBUG_ENTRY))
			pr_info("fki: view rejected stage=task reason=%s\n",
				!b->seal.end ? "unsealed" : "root-below-idle");
		rc = -EACCES;
		goto unlock;
	}
	if (cpu->cpu != interval->slot_cpu) {
		rc = -EXDEV;
		goto unlock;
	}
	loan = b->loans[0];
	in.leaf_pa = page_to_phys(loan->first);
	in.leaf_bytes = PFN_PHYS(loan->nr_pages);
	/* fki_first_table_extent validated exactly six pages before the
	 * loader root (boot_args, EFI, four DT pages). Derive the original
	 * addresses from the binding, never from service registers. */
	if (b->first_tables.root_page < 6) {
		rc = -ERANGE;
		goto unlock;
	}
	args_pa = in.leaf_pa + PFN_PHYS(b->first_tables.root_page - 6);
	/* The bound worker independently fixes the section identity before
	 * entry. Never use the service registers to expand an existing seal,
	 * substitute a different range or cover EFI, DT or page tables. */
	if (request) {
		if (!sync || b->seal.end) {
			rc = -EALREADY;
			goto unlock;
		}
		if (((request->start | request->end | request->physmap_start) & ~PAGE_MASK) ||
		    request->start < in.leaf_pa || request->start >= request->end ||
		    request->end > args_pa || request->end > SZ_4G) {
			rc = -ERANGE;
			goto unlock;
		}
		in.seal = *request;
	} else {
		in.seal = b->seal;
	}
	off = b->first_tables.root_page + b->first_tables.nr_pages;
	in.table_pa = in.leaf_pa + PFN_PHYS(off);
	if (root_pa < in.table_pa || end_pa <= in.table_pa ||
	    end_pa - in.leaf_pa > in.leaf_bytes ||
	    (user_pa ? (root_pa - in.leaf_pa >= in.leaf_bytes ||
			user_pa - in.leaf_pa >= in.leaf_bytes) : end_pa <= root_pa)) {
		rc = -ERANGE;
		goto unlock;
	}
	/* pmap_next_page_hi() allocates tables downwards from the loan's
	 * high end. The loader and image prefix never become table sources. */
	in.nr_pages = sync ? loan->nr_pages - off : PHYS_PFN(end_pa - in.table_pa);
	in.root_index = PHYS_PFN(root_pa - in.table_pa);
	in.first_view = sync ? b->ceiling : prev;
	in.loan = loan;
	in.kernel_sync = sync;
	if (sync) {
		if (!cpu->owned || cpu->owned_generation != lease->generation ||
		    cpu->irq_loan_pa != in.leaf_pa || cpu->irq_loan_bytes != in.leaf_bytes ||
		    cpu->dynamic_start != b->idle_end || b->idle_end <= in.table_pa) {
			rc = -ESTALE;
			goto unlock;
		}
		in.owned = cpu->owned + off;
		in.first_dynamic = PHYS_PFN(b->idle_end - in.table_pa);
	}
	/* Lower-half user mappings only for a task root, never for the
	 * kernel Idle root or the loader image (fki_view_import). */
	if (user_pa) {
		in.user_half = true;
		in.user_index = PHYS_PFN(user_pa - in.table_pa);
		in.idle_index = PHYS_PFN(b->idle_root - in.table_pa);
	}
	mutex_unlock(&b->lock);

	/* XNULINUX 2026-12-12. A task is a pair: the kernel member from
	 * the task's kernel PML4 and a separate CPL3 member from its user
	 * PML4, imported from the same quiescent loan with independent role
	 * arrays that are then cross-checked. Neither member is published
	 * unless both are built, mapped and checked. */
	if (sync) {
		klevels = kvcalloc(in.nr_pages, 1, GFP_KERNEL);
		if (in.user_half)
			ulevels = kvcalloc(in.nr_pages, 1, GFP_KERNEL);
		in.levels = klevels;
	}
	next = fki_view_alloc();
	rc = next ? 0 : -ENOMEM;
	if (!rc && sync && (!klevels || (in.user_half && !ulevels)))
		rc = -ENOMEM;
	if (!rc)
		rc = fki_view_import(next, &in);
	if (!rc)
		rc = fki_view_check_resume(prev, next, cpu, args_pa);
	if (!rc)
		rc = fki_cpu_map_into(cpu, next);
	if (!rc && in.seal.end)
		rc = fki_view_check_seal(in.first_view, prev, next, !!request);
	if (!rc && in.user_half) {
		uin = in;
		uin.user_root = true;
		uin.root_index = in.user_index;
		uin.levels = ulevels;
		unext = fki_view_alloc();
		rc = unext ? fki_view_import(unext, &uin) : -ENOMEM;
		if (!rc)
			rc = fki_view_pair_levels(klevels, ulevels, in.nr_pages);
		/* Linux transition pages, supervisor-only, without the anchor:
		 * a CPL3 gate leaves this member before touching it. */
		if (!rc)
			rc = fki_cpu_map_user_into(cpu, unext);
		/* No seal walk: the user member has no kernel half. Its leaves
		 * are confined to dynamic pages above Idle (check_task_leaf),
		 * which excludes the sealed image, and seal_conflict() applies. */
	}
	if (!rc && sync) {
		fki_view_set_roles(next, klevels, in.table_pa, in.nr_pages);
		klevels = NULL;
		if (unext) {
			fki_view_set_roles(unext, ulevels, in.table_pa, in.nr_pages);
			ulevels = NULL;
		}
	}
	kvfree(klevels);
	kvfree(ulevels);

	mutex_lock(&b->lock);
	if (!rc && b->revoked)
		rc = -ECANCELED;
	if (!rc && (b->active != lease || b->view != prev || b->uview != uprev ||
		    b->holder != current ||
		    b->generation != lease->generation || b->cpu_interval != interval ||
		    b->cpu_epoch != epoch || sequence <= b->view_sequence))
		rc = -ESTALE;
	/* This checks the exact servicing slot, CPU, MM, old CR3, epoch,
	 * sequence and flush receipt under the interval lock before commit. */
	if (!rc)
		rc = fki_interval_replace_view(interval, epoch, sequence, lease, b->mm,
					       prev, next, uprev, unext, cpu);
	if (!rc) {
		if (!sync) {
			b->ceiling = prev;
			b->idle_root = root_pa;
			b->idle_end = end_pa;
			cpu->dynamic_start = end_pa;
			prev = NULL;
		}
		b->view = next;
		b->uview = unext;
		/* The slot is still SERVICING. No new entry can observe the
		 * new view before the binding owns this floor, even on revoke. */
		b->seal = in.seal;
		b->view_sequence = sequence;
	}
	mutex_unlock(&b->lock);
	/* On failure the new pair was never published. A committed
	 * predecessor pair is unpublished, drained and unreachable. */
	WARN_ON_ONCE(fki_view_free(rc ? next : prev));
	WARN_ON_ONCE(fki_view_free(rc ? unext : uprev));
	return rc;
unlock:
	mutex_unlock(&b->lock);
	return rc;
}

int xnufusion_mm_replace_idle(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			      u64 epoch, u64 sequence, struct fki_cpu *cpu,
			      unsigned long root_pa, unsigned long end_pa)
{
	return commit_kernel_view(lease, interval, epoch, sequence, cpu, root_pa, end_pa, false, NULL, 0);
}

int xnufusion_mm_sync_kernel(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			     u64 epoch, u64 sequence, struct fki_cpu *cpu,
			     unsigned long root_pa, unsigned long end_pa)
{
	return commit_kernel_view(lease, interval, epoch, sequence, cpu, root_pa, end_pa, true, NULL, 0);
}

int xnufusion_mm_seal_kernel(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			     u64 epoch, u64 sequence, struct fki_cpu *cpu,
			     unsigned long root_pa, unsigned long end_pa,
			     unsigned long seal_start, unsigned long seal_end,
			     unsigned long physmap_start)
{
	const struct fki_view_seal seal = {
		.start = seal_start,
		.end = seal_end,
		.physmap_start = physmap_start,
	};

	return commit_kernel_view(lease, interval, epoch, sequence, cpu, root_pa, end_pa, true, &seal, 0);
}

/* Re-select Idle or check the submitted task pair in the same
 * lease, generation, epoch and service sequence as XNUPMAP1. */
int xnufusion_mm_switch_task(struct xnufusion_mm_lease *lease, struct fki_interval *interval,
			     u64 epoch, u64 sequence, struct fki_cpu *cpu,
			     unsigned long root_pa, unsigned long user_pa, unsigned long end_pa)
{
	return commit_kernel_view(lease, interval, epoch, sequence, cpu, root_pa, end_pa,
				  true, NULL, user_pa);
}

#endif

struct mm_struct *xnufusion_mm_task_root(const struct xnufusion_mm_lease *lease)
{
	struct xnufusion_mm_binding *b;
	struct mm_struct *mm = NULL;

	if (!lease || !lease->binding)
		return NULL;
	b = lease->binding;
	mutex_lock(&b->lock);
	if (b->active == lease && b->holder == current && b->generation == lease->generation)
		mm = b->mm;
	mutex_unlock(&b->lock);
	return mm;
}

int xnufusion_mm_release(struct xnufusion_mm_lease *lease)
{
	struct xnufusion_mm_binding *b;
	int err = 0;

	if (!lease || !lease->binding)
		return -EINVAL;
	b = lease->binding;
	mutex_lock(&b->lock);
	if (b->active != lease || b->generation != lease->generation)
		err = -ESTALE;
	else if (b->holder != current)
		err = -EPERM;
	else if (current->mm == b->mm)
		err = -EBUSY;
	else if (b->cpu_interval)
		err = fki_interval_retire_mm(b->cpu_interval, b->cpu_epoch, lease, b->mm);
	/* The lease is the only link for an MM revoke to reach this CPU.
	 * Keep it until the owner has drained the exact interval. This also
	 * vetoes a first entry when prepare fails after binding.
	 */
	if (!err) {
		b->cpu_interval = NULL;
		b->cpu_epoch = 0;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
		/* The slot is still reserved and its hotplug veto is live.
		 * A failed retirement leaves the lease attached for retry.
		 */
		err = free_binding_views(b);
		if (err)
			goto unlock;
		b->first_prepared = false;
		b->idle_root = 0;
		b->idle_end = 0;
		/* Do not let a released sealed generation reenter the initial
		 * writable image through another lease. */
		if (b->seal.end) {
			b->revoked = true;
			b->seal = (struct fki_view_seal){};
		}
		b->view_sequence = 0;
#endif
		b->active = NULL;
		put_task_struct(b->holder);
		b->holder = NULL;
		lease->binding = NULL;
		lease->generation = 0;
	}
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
unlock:
#endif
	mutex_unlock(&b->lock);
	return err;
}

int xnufusion_mm_revoke(struct xnufusion_mm_binding *b, u64 generation)
{
	int err = 0;

	if (!b)
		return -EINVAL;
	mutex_lock(&b->lock);
	if (b->generation != generation) {
		err = -ESTALE;
	} else if (!b->revoked) {
		/*
		 * Revocation is idempotent. The first revoke may be followed by
		 * fki_task_mm_close(), which releases the interval slot. Final
		 * allocator cleanup can then call revoke again after that slot
		 * has gone away; do not turn an already completed revoke into
		 * -ESTALE and strand the binding before destroy().
		 */
		if (b->cpu_interval)
			err = fki_interval_revoke(b->cpu_interval, b->cpu_epoch);
		if (!err)
			b->revoked = true;
	}
	mutex_unlock(&b->lock);
	return err;
}

int xnufusion_mm_destroy(struct xnufusion_mm_binding **binding)
{
	struct xnufusion_mm_binding *b;
	size_t i;
	int err = 0;

	if (!binding || !*binding)
		return -EINVAL;
	b = *binding;
	mutex_lock(&b->lock);
	if (b->destroying || !b->revoked || b->active ||
	    (b->mm && atomic_read(&b->mm->mm_users) != 1)) {
		mutex_unlock(&b->lock);
		return -EBUSY;
	}
	/* Revoked with no active borrower. Claim teardown, then drop the
	 * callback mutex before joining notifiers and running exit_mmap.
	 * The provider serializes final destruction against new API callers. */
	b->destroying = true;
	mutex_unlock(&b->lock);
	if (b->mm) {
		/* Synchronous last mm_users release runs exit_mmap and Linux TLB teardown. */
		put_binding_mm(b);
	}
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	/*
	 * Every CPU that loaded the execution root acknowledges a full flush
	 * before its tables or any loaned page can be reused. On failure all
	 * loans stay allocated for retry or quarantine.
	 */
	err = free_binding_views(b);
#endif
	for (i = 0; i < b->nr_loans; i++) {
		int ret;

		/* An unretired root may still be cached: keep every loan. */
		if (!b->loans[i] || b_view_pending(b))
			continue;
		ret = retire_loan(b->loans[i]);
		if (ret)
			err = ret;
		else
			b->loans[i] = NULL;
	}
	if (err) {
		mutex_lock(&b->lock);
		b->destroying = false;
		mutex_unlock(&b->lock);
	} else {
		*binding = NULL;
		kvfree(b->first_table_data);
		kfree(b);
	}
	return err;
}
