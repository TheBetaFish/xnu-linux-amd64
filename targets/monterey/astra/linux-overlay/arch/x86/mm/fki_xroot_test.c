// SPDX-License-Identifier: GPL-2.0-only
/*
 * Development qualification of the Linux-owned execution root through the
 * production MM and interval APIs (CONFIG_X86_FKI_XROOT_SELFTEST, never in
 * a product configuration). A first-start table image in the format the
 * Monterey loader serializes maps a code page, a stack and the table block
 * of one loan at their identity and high aliases. The code runs from the
 * loan, through the Linux-owned copy of those tables, with the production
 * transition: hostcalls, interrupts, a remote MM revoke, an acknowledged
 * landing, retirement with acknowledged TLB flush, and loan release.
 * Every result line starts with "fki-xroot:".
 */
#include <linux/completion.h>
#include <linux/cpu.h>
#include <linux/cpuhplock.h>
#include <linux/mmu_context.h>
#include <linux/mmu_notifier.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <asm/fki_switch.h>
#include <asm/fki_task_mm.h>
#include <asm/trap_pf.h>
#include <asm/trapnr.h>
#include <asm/xnufusion_mm.h>

#define LOAN_PAGES	512	/* one 2 MiB grant */
#define TABLE_PAGE	16	/* table block offset in the grant, in pages */
#define TABLE_PAGES	8	/* PML4, low PDPT, high PDPT, 4 PDs, 1 PT */
#define CODE_OFF	0x0000
#define XR_STACK_TOP	0x3000
#define HIGH_ALIAS	0xffffff8000000000UL
#define NR_CALLS	32

/* Position-independent CPL0 code (see the matching .S in the handoff). */
static const u8 payload[] = {
	/* loop: hostcall op 0x830 with rdi=n, expect 3n+1, store n at -8(%rsp) */
	0x49, 0x89, 0xfc, 0x45, 0x31, 0xed, 0x45, 0x31, 0xf6, 0x4c, 0x89, 0xef,
	0xbe, 0x30, 0x08, 0x00, 0x00, 0xcd, 0x80, 0x4b, 0x8d, 0x4c, 0x6d, 0x01,
	0x48, 0x39, 0xc8, 0x75, 0x14, 0x49, 0xff, 0xc5, 0x4c, 0x89, 0x6c, 0x24,
	0xf8, 0x4d, 0x39, 0xe5, 0x72, 0xdf, 0x49, 0xff, 0xc6, 0xf3, 0x90, 0xeb,
	0xf9, 0x0f, 0x0b,
	/* +0x33: write to its own read-only code page, then ud2 */
	0x48, 0x8d, 0x05, 0x00, 0x00, 0x00, 0x00, 0x49, 0xc7, 0xc7, 0x34, 0x12,
	0x00, 0x00, 0x4c, 0x89, 0x38, 0x0f, 0x0b,
	/* +0x46: reload CR3 with a different value (PWT, or PCID 8), then ud2 */
	0x0f, 0x20, 0xd8, 0x48, 0x83, 0xc8, 0x08, 0x0f, 0x22, 0xd8, 0x0f, 0x0b,
	/* +0x52: IF-clear marker and bounded spin (TSC delta or iteration
	 * limit). UD2 is a failure exit, never a successful NMI receipt.
	 */
	0xfa, 0x0f, 0x31, 0x41, 0x89, 0xc4, 0xb9, 0x00, 0x00, 0x00, 0x04, 0x48,
	0xc7, 0x44, 0x24, 0xf8, 0x20, 0x00, 0x00, 0x00, 0xf3, 0x90, 0x0f, 0x31,
	0x44, 0x29, 0xe0, 0x3d, 0x00, 0x00, 0x00, 0x80, 0x73, 0x04, 0xff, 0xc9,
	0x75, 0xee, 0x0f, 0x0b,
};
#define FAULT_ENTRY	0x33
#define CR3_ENTRY	0x46
#define MASKED_ENTRY	0x52
#define MASKED_SPIN	(MASKED_ENTRY + 20)
#define MASKED_EXPIRED	(MASKED_ENTRY + 38)

/* Explicit development boot option. Only the guest CPU is offlined. */
static bool xr_hotplug;
static int __init xr_hotplug_setup(char *arg)
{
	xr_hotplug = true;
	return 1;
}
__setup("fki_xroot_hotplug", xr_hotplug_setup);

struct xr_test {
	unsigned int cpu;
	struct fki_task_mm task;
	struct xnufusion_mm_binding *binding;
	struct fki_cpu *c;
	unsigned long grant;		/* physical address */
	atomic_t spinning;
	atomic_t stopped;
	struct completion revoked;
	int failures;
	int nonblock_rc, unmap_rc, veto_rc, offline_rc, destroy_rc, online_rc;
	bool quiesced, recalled_in_entry, destroyed_offline;
	bool hotplug;
};

#define CHECK(t, cond, fmt, ...) do {						\
	if (cond) {								\
		pr_info("fki-xroot: ok   " fmt "\n", ##__VA_ARGS__);		\
	} else {								\
		pr_err("fki-xroot: FAIL " fmt "\n", ##__VA_ARGS__);		\
		(t)->failures++;						\
	}									\
} while (0)

/* Loader-format image: PML4[0] identity, PML4[511] high alias, shared PD. */
static void build_image(u64 *img, unsigned long grant)
{
	unsigned long tables = grant + TABLE_PAGE * PAGE_SIZE;
	unsigned int gib = grant >> 30, pdi = (grant >> 21) & 511;
	u64 *pml4 = img, *low = img + 512, *high = img + 1024;
	u64 *pd = img + (3 + gib) * 512, *pt = img + 7 * 512;
	int i;

	memset(img, 0, TABLE_PAGES * PAGE_SIZE);
	pml4[0] = (tables + 1 * PAGE_SIZE) | 3;
	pml4[511] = (tables + 2 * PAGE_SIZE) | 3;
	low[gib] = high[gib] = (tables + (3 + gib) * PAGE_SIZE) | 3;
	pd[pdi] = (tables + 7 * PAGE_SIZE) | 3;
	pt[0] = grant | _PAGE_PRESENT;				/* code: RX */
	for (i = 1; i < 3; i++)					/* stack: RW, NX */
		pt[i] = (grant + i * PAGE_SIZE) | 3 | _PAGE_NX;
	for (i = 0; i < TABLE_PAGES; i++)			/* tables: RO, NX */
		pt[TABLE_PAGE + i] = (tables + i * PAGE_SIZE) | 1 | _PAGE_NX;
}

static int xr_revoker(void *data)
{
	struct xr_test *t = data;

	struct mmu_notifier_range range = {};
	struct mm_struct *mm = t->task.root;

	while (!atomic_read_acquire(&t->spinning) ||
	       READ_ONCE(*(u64 *)(__va(t->grant) + XR_STACK_TOP - 8)) != NR_CALLS) {
		if (atomic_read_acquire(&t->stopped))
			goto done;
		msleep(1);
	}
	mmu_notifier_range_init(&range, MMU_NOTIFY_UNMAP, 0, mm, t->grant,
				t->grant + LOAN_PAGES * PAGE_SIZE);
	mmap_read_lock(mm);
	t->nonblock_rc = mmu_notifier_invalidate_range_start_nonblock(&range);
	if (!t->nonblock_rc)
		mmu_notifier_invalidate_range_end(&range);
	mmap_read_unlock(mm);

	/* Real VMA removal delivers the blockable retry through the Linux
	 * MMU interval tree. The worker keeps its mm reference until join.
	 */
	kthread_use_mm(mm);
	t->unmap_rc = vm_munmap(t->grant, LOAN_PAGES * PAGE_SIZE);
	kthread_unuse_mm(mm);
	t->quiesced = xnufusion_test_notifier_receipt(t->binding, &t->recalled_in_entry);
	if (t->hotplug) {
		t->veto_rc = remove_cpu(t->cpu);
		if (!t->veto_rc)
			add_cpu(t->cpu);
	}
done:
	complete(&t->revoked);
	return 0;
}

static int xr_destroy_offline(void *data)
{
	struct xr_test *t = data;

	t->offline_rc = remove_cpu(t->cpu);
	t->destroyed_offline = !t->offline_rc && !cpu_online(t->cpu);
	t->destroy_rc = xnufusion_mm_destroy(&t->binding);
	if (!t->offline_rc)
		t->online_rc = add_cpu(t->cpu);
	complete(&t->revoked);
	return 0;
}

static void regs_at(struct xr_test *t, unsigned long off, u64 rdi)
{
	struct fki_regs *r = &t->c->regs;

	memset(r, 0, sizeof(*r));
	r->rip = t->grant + off;		/* identity alias, through the copy */
	r->cs = FKI_FOREIGN_CS;
	r->rflags = X86_EFLAGS_IF | X86_EFLAGS_FIXED;
	r->rsp = t->grant + XR_STACK_TOP;
	r->ss = 0x10;
	r->rdi = rdi;
}

/* One complete lifetime: loan, binding, interval, root, run, retire, free. */
enum xr_mode { XR_RUN, XR_FAULT, XR_CR3, XR_CREATE_FAIL, XR_MASKED, XR_MASKED_EXPIRES };

static void xr_cycle(struct xr_test *t, enum xr_mode mode)
{
	struct fki_foreign_layout layout = {
		.gdt = { 0, 0x00af9b000000ffffULL, 0x00cf93000000ffffULL }, .nr_gdt = 3,
	};
	struct xnufusion_mm_loan *loans[1] = {};
	struct xnufusion_mm_span span = { .loan = 0, .offset_pages = 0, .nr_pages = LOAN_PAGES };
	struct xnufusion_mm_first_image image = {
		.tables = { .root_page = TABLE_PAGE, .nr_pages = TABLE_PAGES },
	};
	const struct xnufusion_mm_first_tables tables = image.tables;
	struct fki_task_mm *task = &t->task;
	unsigned int before = fki_view_test_acks();
	unsigned int other = cpumask_any_but(cpu_online_mask, t->cpu);
	unsigned long pfn, nr;
	bool fault = mode != XR_RUN && mode != XR_MASKED;
	u64 seq = 0, calls = 0, async = 0;
	int rc, end = 0;
	void *va;

	memset(task, 0, sizeof(*task));
	rc = xnufusion_mm_alloc_loan(LOAN_PAGES, &loans[0]);
	if (rc) {
		CHECK(t, 0, "loan rc=%d", rc);
		return;
	}
	xnufusion_mm_loan_bounds(loans[0], &pfn, &nr);
	t->grant = PFN_PHYS(pfn);
	image.data = kvzalloc(TABLE_PAGES * PAGE_SIZE, GFP_KERNEL);
	image.bytes = TABLE_PAGES * PAGE_SIZE;
	if (!image.data || t->grant >= SZ_4G) {
		CHECK(t, 0, "image buffer / low grant (%lx)", t->grant);
		goto free_loan;
	}
	build_image(image.data, t->grant);
	/* What the loader would have written into the loan. */
	va = page_address(pfn_to_page(pfn));
	memcpy(va + CODE_OFF, payload, sizeof(payload));
	memcpy(va + TABLE_PAGE * PAGE_SIZE, image.data, image.bytes);

	if (mode == XR_CREATE_FAIL)
		image.bytes--;
	rc = xnufusion_mm_create(1, loans, 1, &span, 1, &image, &t->binding);
	if (mode == XR_CREATE_FAIL) {
		CHECK(t, rc == -EINVAL && image.data && loans[0] && !t->binding,
		      "failed create retains the caller's image and loan (rc=%d)", rc);
		if (rc)
			goto free_loan;
		goto destroy;
	}
	if (rc) {
		CHECK(t, 0, "create rc=%d", rc);
		goto free_loan;
	}
	rc = fki_task_mm_open(task, t->cpu, t->binding, 1);
	CHECK(t, !rc, "task MM open on cpu %u (rc=%d)", t->cpu, rc);
	if (rc)
		goto destroy;

	t->c = fki_cpu_alloc(t->cpu, &layout);
	if (!t->c || fki_cpu_xstate_init(t->c)) {
		CHECK(t, 0, "cpu block");
		goto close;
	}
	t->c->foreign_sel[0] = t->c->foreign_sel[1] = t->c->foreign_sel[4] = 0x10;
	regs_at(t, mode == XR_FAULT ? FAULT_ENTRY : mode == XR_CR3 ? CR3_ENTRY :
		(mode == XR_MASKED || mode == XR_MASKED_EXPIRES) ? MASKED_ENTRY : CODE_OFF, NR_CALLS);

	rc = fki_interval_run(&task->interval, task->epoch, t->c, &seq);
	CHECK(t, rc == -EOPNOTSUPP, "entry refused before a root is published (rc=%d)", rc);
	rc = xnufusion_mm_publish_first(&task->lease, &task->interval, task->epoch, t->c);
	CHECK(t, rc == -ENOENT, "publish refused before prepare (rc=%d)", rc);
	rc = xnufusion_mm_prepare_first(&task->lease, &task->interval, task->epoch, 1, pfn, nr,
					&tables, &seq);
	CHECK(t, !rc, "prepare built the Linux-owned root (rc=%d)", rc);
	if (rc)
		goto close;
	if (mode == XR_RUN) {
		struct fki_cpu *wrong = fki_cpu_alloc(other, &layout);

		if (!wrong) {
			CHECK(t, false, "wrong-CPU test allocation");
			goto close;
		}
		rc = xnufusion_mm_publish_first(&task->lease, &task->interval, task->epoch, wrong);
		CHECK(t, rc == -EXDEV && !wrong->foreign_cr3,
		      "wrong CPU refused before mapping (rc=%d)", rc);
		fki_cpu_free(wrong);
		fki_test_fail_map_once(t->c);
		rc = xnufusion_mm_publish_first(&task->lease, &task->interval, task->epoch, t->c);
		CHECK(t, rc == -ENOMEM && !t->c->foreign_cr3,
		      "late mapping failure retained no CPU root (rc=%d)", rc);
	}
	rc = xnufusion_mm_publish_first(&task->lease, &task->interval, task->epoch, t->c);
	CHECK(t, !rc, "root published for cpu %u, cr3=%llx outside the loan (rc=%d)", t->cpu,
	      t->c->foreign_cr3, rc);
	if (rc)
		goto close;
	CHECK(t, t->c->foreign_cr3 < t->grant || t->c->foreign_cr3 >= t->grant + PFN_PHYS(nr),
	      "root page is Linux memory, not loaned memory");
	rc = xnufusion_mm_publish_first(&task->lease, &task->interval, task->epoch, t->c);
	CHECK(t, rc == -EBUSY, "second publication refused (rc=%d)", rc);
	if (!fault) {
		/* Writes to the loaned tables after publication cannot reach the
		 * hardware root: wipe the serialized PML4 in the loan. */
		memset(va + TABLE_PAGE * PAGE_SIZE, 0, PAGE_SIZE);
	}

	init_completion(&t->revoked);
	WRITE_ONCE(*(u64 *)(va + XR_STACK_TOP - 8), 0);
	atomic_set(&t->spinning, mode == XR_MASKED);
	atomic_set(&t->stopped, 0);
	t->quiesced = t->recalled_in_entry = false;
	t->nonblock_rc = t->unmap_rc = t->veto_rc = -EINPROGRESS;
	if (!fault &&
	    IS_ERR(kthread_run_on_cpu(xr_revoker, t, cpumask_any_but(cpu_online_mask, t->cpu),
				      "fki-xrevoke/%u"))) {
		CHECK(t, false, "remote notifier helper");
		goto close;
	}

	for (;;) {
		rc = fki_interval_run(&task->interval, task->epoch, t->c, &seq);
		if (rc == FKI_SLICE_HOSTCALL) {
			struct fki_regs *r = &t->c->regs;
			int b = fki_interval_begin_hostcall(&task->interval, task->epoch, seq);

			r->rax = (!b && r->rsi == 0x830 && r->rdi == calls) ? 3 * r->rdi + 1 : 0;
			calls += !b;
			rc = fki_interval_complete_hostcall(&task->interval, task->epoch, seq);
			if (b || rc) {
				end = b ? b : rc;
				break;
			}
			if (calls == 1 && !b && !rc && mode == XR_RUN) {
				u64 previous = seq;

				kthread_unuse_mm(task->root);
				rc = fki_interval_run(&task->interval, task->epoch, t->c, &seq);
				kthread_use_mm(task->root);
				CHECK(t, rc == -EXDEV && seq == previous,
				      "wrong task MM refused on re-entry without commit (rc=%d)", rc);
			}
			if (calls == NR_CALLS)
				atomic_set_release(&t->spinning, 1);
		} else if (rc == 0) {
			async++;
		} else {
			end = rc;
			break;
		}
		cond_resched();
	}

	if (mode == XR_CR3) {
		CHECK(t, end == -EFAULT && t->c->cr3_at_exit == (t->c->foreign_cr3 | 8),
		      "foreign CR3 reload detected at exit, flushed, interval ended (rc=%d cr3=%llx)",
		      end, t->c->cr3_at_exit);
		xnufusion_mm_revoke(t->binding, 1);
	} else if (mode == XR_MASKED_EXPIRES) {
		struct fki_regs *r = &t->c->regs;

		CHECK(t, end == -EFAULT && seq && !t->c->test_posted_seq &&
		      (r->vector & 0xff) == X86_TRAP_UD &&
		      !(r->rflags & X86_EFLAGS_IF) &&
		      r->rip == t->grant + MASKED_EXPIRED &&
		      READ_ONCE(*(u64 *)(va + XR_STACK_TOP - 8)) == NR_CALLS,
		      "IF-clear without recall expires as a fault (rc=%d seq=%llu rip=%llx)",
		      end, seq, r->rip);
		xnufusion_mm_revoke(t->binding, 1);
	} else if (fault) {
		CHECK(t, end == -EFAULT, "foreign #PF ends the slice (rc=%d)", end);
		CHECK(t, (t->c->regs.vector & 0xff) == X86_TRAP_PF &&
		      fki_cpu_fault_owner(t->c) == FKI_FAULT_FOREIGN &&
		      t->c->foreign_cr2 == t->grant + FAULT_ENTRY + 7 &&
		      (t->c->regs.error & X86_PF_WRITE) && (t->c->regs.error & X86_PF_PROT),
		      "fault owned by the foreign kernel: cr2=%llx err=%llx rip=%llx r15=%llx",
		      t->c->foreign_cr2, t->c->regs.error, t->c->regs.rip, t->c->regs.r15);
		xnufusion_mm_revoke(t->binding, 1);
	} else {
		/* Release the revoker even if the loop ended early. */
		atomic_set_release(&t->stopped, 1);
		wait_for_completion(&t->revoked);
		CHECK(t, t->nonblock_rc == -EAGAIN && !t->unmap_rc && t->quiesced,
		      "native notifier: nonblock=%d unmap=%d withdrawn=%d active at revoke=%d",
		      t->nonblock_rc, t->unmap_rc, t->quiesced, t->recalled_in_entry);
		if (t->hotplug)
			CHECK(t, t->veto_rc == -EBUSY, "hotplug veto until release (rc=%d)", t->veto_rc);
		CHECK(t, *(u64 *)(va + XR_STACK_TOP - 8) == NR_CALLS,
		      "loaned stack written through the root (%llu)", *(u64 *)(va + XR_STACK_TOP - 8));
		if (mode == XR_MASKED) {
			struct fki_regs *r = &t->c->regs;

			CHECK(t, end == -ECANCELED && seq && t->c->test_posted_seq == seq &&
			      t->recalled_in_entry && (r->vector & 0xff) == X86_TRAP_NMI &&
			      !(r->rflags & X86_EFLAGS_IF) &&
			      r->rip >= t->grant + MASKED_SPIN &&
			      r->rip < t->grant + MASKED_EXPIRED,
			      "IF-clear NMI landing (rc=%d seq=%llu posted=%llu rip=%llx flags=%llx)",
			      end, seq, t->c->test_posted_seq, r->rip, r->rflags);
		} else {
			CHECK(t, calls == NR_CALLS && t->c->regs.r13 == NR_CALLS,
			      "%llu hostcalls from loaned code through the Linux-owned root", calls);
			CHECK(t, end == -ECANCELED && t->c->regs.r14 > 0,
			      "remote MM revoke ended the slice loop (rc=%d, spins=%llu, async=%llu)",
			      end, t->c->regs.r14, async);
		}
	}
	rc = fki_interval_run(&task->interval, task->epoch, t->c, &seq);
	CHECK(t, rc == -ECANCELED, "no entry after recall (rc=%d)", rc);

close:
	rc = fki_task_mm_close(task);
	CHECK(t, !rc, "drain, unuse and release withdrew the root (rc=%d)", rc);
destroy:
	if (task->epoch || task->lease.binding) {
		CHECK(t, false, "close retained the live lease and CPU block");
		return;
	}
	xnufusion_mm_revoke(t->binding, 1);
	if (mode == XR_RUN && t->hotplug) {
		reinit_completion(&t->revoked);
		if (IS_ERR(kthread_run_on_cpu(xr_destroy_offline, t, other, "fki-xretire/%u"))) {
			CHECK(t, false, "offline retirement helper");
			rc = xnufusion_mm_destroy(&t->binding);
		} else {
			wait_for_completion(&t->revoked);
			rc = t->destroy_rc;
			CHECK(t, t->destroyed_offline && !rc && !t->online_rc,
			      "historical CPU offline during loan release (down=%d free=%d up=%d)",
			      t->offline_rc, rc, t->online_rc);
		}
	} else {
		rc = xnufusion_mm_destroy(&t->binding);
	}
	CHECK(t, !rc && fki_view_test_acks() > before,
	      "loan released after CPU-local landing flushes (delta=%u rc=%d)",
	      fki_view_test_acks() - before, rc);
	if (rc)
		return;
	fki_cpu_free(t->c);
	t->c = NULL;
	return;
free_loan:
	kvfree(image.data);
	WARN_ON(xnufusion_mm_free_loan(&loans[0]));
}

static void xr_negative(struct xr_test *t)
{
	struct fki_view *v = fki_view_alloc();
	struct fki_view_import in = {};
	u64 *img;
	int rc;

	if (!v)
		return;
	fki_view_mark_published(v, true);
	CHECK(t, fki_view_free(v) == -EBUSY, "a published root cannot be freed");
	fki_view_mark_published(v, false);

	/* Non-leaf pointer outside the table block, and a user leaf. */
	img = kvzalloc(TABLE_PAGES * PAGE_SIZE, GFP_KERNEL);
	if (img) {
		build_image(img, SZ_1G);
		in = (struct fki_view_import){ .image = img, .nr_pages = TABLE_PAGES,
			.table_pa = SZ_1G + TABLE_PAGE * PAGE_SIZE, .leaf_pa = SZ_1G,
			.leaf_bytes = SZ_2M };
		img[512 * 7 + 1] = SZ_2G | 3;				/* leaf outside grant */
		rc = fki_view_import(v, &in);
		CHECK(t, rc == -EACCES, "leaf outside the grant refused (rc=%d)", rc);
		build_image(img, SZ_1G);
		img[512 * 7 + 1] |= _PAGE_USER;
		rc = fki_view_import(v, &in);
		CHECK(t, rc == -EACCES, "user leaf refused (rc=%d)", rc);
		build_image(img, SZ_1G);
		img[0] = (SZ_1G + 64 * PAGE_SIZE) | 3;			/* table outside block */
		rc = fki_view_import(v, &in);
		CHECK(t, rc == -EINVAL, "table pointer outside the block refused (rc=%d)", rc);
		build_image(img, SZ_1G);
		img[512 * 7 + 3] = (SZ_1G + 3 * PAGE_SIZE) | 3 | _PAGE_GLOBAL;
		rc = fki_view_import(v, &in);
		CHECK(t, rc == -EACCES, "global leaf refused (rc=%d)", rc);
		build_image(img, SZ_1G);
		rc = fki_view_import(v, &in);
		CHECK(t, !rc, "well-formed image accepted (rc=%d)", rc);
		kvfree(img);
	}
	CHECK(t, !fki_view_free(v), "unpublished, never loaded root freed");
}

static int xr_thread(void *data)
{
	struct xr_test *t = data;
	unsigned int attempt;

	xr_negative(t);
	xr_cycle(t, XR_CREATE_FAIL);
	/* A timer can land immediately before revoke takes the interval lock.
	 * Such a withdrawal is valid, but cannot prove the in-flight case.
	 * Validate each lifetime; repeat only an uncovered interleaving.
	 */
	for (attempt = 0; attempt < 4 && !t->binding && !t->failures; attempt++) {
		xr_cycle(t, XR_RUN);
		if (t->recalled_in_entry)
			break;
	}
	CHECK(t, t->recalled_in_entry, "native notifier revoked a committed interval");
	if (!t->binding && !t->failures)
		xr_cycle(t, XR_MASKED);
	if (!t->binding && !t->failures)
		xr_cycle(t, XR_MASKED_EXPIRES);
	if (!t->binding)
		xr_cycle(t, XR_FAULT);
	if (!t->binding) {
		pr_info("fki-xroot: next case expects one WARNING (foreign CR3 at exit)\n");
		xr_cycle(t, XR_CR3);
	}
	pr_info("fki-xroot: %s on cpu %u, PTI %s, PCID %s (%d failures)\n",
		t->failures ? "FAILED" : "PASSED", t->cpu,
		boot_cpu_has(X86_FEATURE_PTI) ? "on" : "off",
		boot_cpu_has(X86_FEATURE_PCID) ? "on" : "off", t->failures);
	return 0;
}

static int __init fki_xroot_test_init(void)
{
	static struct xr_test t;

	if (num_online_cpus() < 2 || !fki_cpu_host_supported()) {
		pr_info("fki-xroot: skipped\n");
		return 0;
	}
	t.hotplug = xr_hotplug && boot_cpu_has(X86_FEATURE_HYPERVISOR);
	t.cpu = cpumask_last(cpu_online_mask);
	return PTR_ERR_OR_ZERO(kthread_run_on_cpu(xr_thread, &t, t.cpu, "fki-xroot/%u"));
}
late_initcall(fki_xroot_test_init);
