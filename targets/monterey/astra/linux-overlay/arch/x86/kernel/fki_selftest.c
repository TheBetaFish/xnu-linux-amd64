// SPDX-License-Identifier: GPL-2.0-only
/*
 * Boot-time qualification of the FKI foreign entry path (kernel execution
 * evidence only). A kthread bound to one CPU runs a foreign CPL0 payload on
 * a private root through hostcalls, timer interrupts, NMIs and a remote
 * revocation, then a faulting payload, with negative controls. Every line
 * of the result starts with "fki-selftest:".
 */
#include <linux/atomic.h>
#include <linux/completion.h>
#include <linux/cpu.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/moduleparam.h>
#include <linux/sched.h>
#include <asm/apic.h>
#include <asm/irq_vectors.h>
#include <asm/fki_interval.h>
#include <asm/fki_switch.h>
#include <asm/nmi.h>
#include <asm/trapnr.h>

/* Development only. The built-in test uses the actual service gate and
 * clock, but the existing ENTRY view and its original assembly fixture.
 * It never supplies a first-start image or creates a DIRECT request.
 */
#ifdef CONFIG_XNULINUX_FKI
#include <linux/hrtimer.h>
#include <linux/swait.h>
#include <asm/tsc.h>
#include <crypto/sha2.h>
#include "../../../drivers/fki/x86_64/fki.h"
#include "../../../drivers/fki/x86_64/fki_x86_exec_api.h"
#include "../../../drivers/fki/x86_64/fki_x86_clock.h"
#include "../../../drivers/fki/x86_64/fki_x86_contig_bound.h"
#include "../../../drivers/fki/x86_64/exec/bsp_deadline.h"

static bool provider, firmware;
module_param(provider, bool, 0444);
module_param(firmware, bool, 0444);
#endif

#define NR_HOSTCALLS	64

#ifndef CONFIG_XNULINUX_FKI
/* fki_selftest.nmis=N fki_selftest.nmi_gap_us=U on the kernel command line. */
static unsigned int nmis = 4, nmi_gap_us = 10000;
module_param(nmis, uint, 0444);
module_param(nmi_gap_us, uint, 0444);
#endif

extern const char fki_selftest_payload[], fki_selftest_fault[];

struct fki_selftest {
	unsigned int cpu;
	struct fki_interval handle;
	u64 gen;
	struct fki_cpu *c;
	struct fki_view *view;
	void *stack;
	struct completion kick, revoked;
	bool reserved, remote, abort, block;
	int remote_rc;
#ifdef CONFIG_XNULINUX_FKI
	struct fki_region loan;
	struct bh_bsp_deadline *timer;
	u64 fired_seq, old_id;
#endif
	u64 hostcalls, async, slices, by_vector[256];
	int failures;
};

#ifndef CONFIG_XNULINUX_FKI
static atomic_t expected_nmis;
static unsigned int nmi_target = UINT_MAX;
#endif

#define CHECK(st, cond, fmt, ...) do {						\
	if (cond) {								\
		pr_info("fki-selftest: ok   " fmt "\n", ##__VA_ARGS__);		\
	} else {								\
		pr_err("fki-selftest: FAIL " fmt "\n", ##__VA_ARGS__);		\
		(st)->failures++;						\
	}									\
} while (0)

#ifndef CONFIG_XNULINUX_FKI
static int fki_selftest_nmi(unsigned int type, struct pt_regs *regs)
{
	if (smp_processor_id() != READ_ONCE(nmi_target))
		return NMI_DONE;
	return atomic_add_unless(&expected_nmis, -1, 0) ? NMI_HANDLED : NMI_DONE;
}
#endif

static void reset_regs(struct fki_selftest *st, const void *rip, u64 rdi)
{
	struct fki_regs *r = &st->c->regs;

	memset(r, 0, sizeof(*r));
	r->rip = (u64)rip;
	r->cs = FKI_FOREIGN_CS;
	r->rflags = X86_EFLAGS_IF | X86_EFLAGS_FIXED;
	r->rsp = (u64)st->stack + PAGE_SIZE;
	r->ss = 0x10;
	r->rdi = rdi;
}

static int open_interval(struct fki_selftest *st, bool claim)
{
	int rc;

	if (st->reserved || st->remote)
		return -EBUSY;
	fki_interval_init(&st->handle);
	rc = fki_interval_reserve(&st->handle, st->cpu, &st->gen);
	if (!rc)
		st->reserved = true;
	if (!rc && claim)
		rc = fki_interval_claim_selftest(&st->handle, st->gen, st->c, st->view);
	return rc;
}

/* Never free a borrowed CPU block or stack on failed withdrawal. */
static void close_interval(struct fki_selftest *st)
{
	u64 seq = 0;
	int rc;

	if (!st->reserved || st->remote)
		return;
	rc = fki_interval_drain_host(&st->handle, st->gen);
	CHECK(st, !rc && fki_view_drained(st->view), "drain and local flush rc=%d", rc);
	if (rc || !fki_view_drained(st->view))
		return;
	rc = fki_interval_release(&st->handle, st->gen);
	CHECK(st, !rc, "release rc=%d", rc);
	if (rc)
		return;
	st->reserved = false;
	rc = fki_interval_run(&st->handle, st->gen, st->c, &seq);
	CHECK(st, rc == -ESTALE, "released epoch refused rc=%d", rc);
}

static int fki_selftest_revoker(void *data)
{
	struct fki_selftest *st = data;
	bool ready = wait_for_completion_timeout(&st->kick, 10 * HZ);
	int rc;

	if (ready && !READ_ONCE(st->abort) && !st->block) {
		/* Do not claim or synthesize any extra NMI for the built-in
		 * provider. Only its normal ARMED recall can post a kick. */
#ifndef CONFIG_XNULINUX_FKI
		int i;

		msleep(100);
		WRITE_ONCE(nmi_target, st->cpu);
		for (i = 0; i < nmis && !READ_ONCE(st->abort); i++) {
			atomic_inc(&expected_nmis);
			__apic_send_IPI(st->cpu, NMI_VECTOR);
			if (nmi_gap_us >= 1000)
				msleep(nmi_gap_us / 1000);
			else
				udelay(nmi_gap_us);
		}
#endif
		msleep(50);
	}
	rc = fki_interval_revoke(&st->handle, st->gen);
	st->remote_rc = ready ? rc : -ETIMEDOUT;
	pr_info("fki-selftest: remote revoke cpu=%u epoch=%llu ready=%d rc=%d\n",
		raw_smp_processor_id(), st->gen, ready, rc);
	kthread_complete_and_exit(&st->revoked, rc);
}

static bool join_revoker(struct fki_selftest *st, bool abort)
{
	if (abort)
		WRITE_ONCE(st->abort, true);
	/* Release the revoker on early begin error, rejected entry or
	 * timeout. Storage is static if the join itself fails. */
	complete(&st->kick);
	if (!wait_for_completion_timeout(&st->revoked, 10 * HZ)) {
		CHECK(st, false, "revoker did not join, retaining resources");
		return false;
	}
	st->remote = false;
	CHECK(st, !st->remote_rc, "remote result rc=%d", st->remote_rc);
	return !st->remote_rc;
}

#ifdef CONFIG_XNULINUX_FKI
static int timer_op(struct bh_bsp_deadline *d, u64 op, u64 when, u64 *event)
{
	struct fki_regs r = {
		.rax = BH_BSP_TIMER_CALL, .rdx = d->generation, .rdi = op, .rsi = when,
	};
	int rc = bh_bsp_deadline_service(d, &r, 0);

	if (!rc && event)
		*event = r.rcx;
	return rc;
}

static u64 clock_ns(const struct bh_bsp_deadline *d)
{
	return mul_u64_u32_shr(rdtsc_ordered() - d->tsc_base, d->scale, 32);
}

static int arm_timer(struct bh_bsp_deadline *d, u64 delay)
{
	int rc = timer_op(d, BH_BSP_TIMER_ARM, clock_ns(d) + delay, NULL);

	/* An immediately posted expiry is inconclusive for a real IRQ. */
	return rc ? rc : (hrtimer_active(&d->timer) ? 0 : -EAGAIN);
}

/* Replay the R92 WAIT and CANCEL controls on a live, pinned hrtimer.
 * The subsequent spin case must observe a distinct timer and landing. */
static int check_timer(struct fki_selftest *st)
{
	struct bh_bsp_deadline *d = st->timer;
	struct fki_regs stale = {
		.rax = BH_BSP_TIMER_CALL, .rdx = st->old_id, .rdi = BH_BSP_TIMER_POLL,
	};
	unsigned long stop = jiffies + HZ;
	u64 due = 0;
	int rc;

	if (bh_bsp_deadline_service(d, &stale, 0) != -ESTALE)
		return -EIO;
	rc = arm_timer(d, 20 * NSEC_PER_MSEC);
	while (!rc && !due) {
		rc = timer_op(d, BH_BSP_TIMER_WAIT, 0, &due);
		if (!rc)
			rc = fki_clock_bsp_check(d->generation, st->cpu);
		if (!rc && time_after(jiffies, stop))
			return -ETIMEDOUT;
	}
	if (rc)
		return rc;
	if (due != d->deadline || clock_ns(d) < due ||
	    timer_op(d, BH_BSP_TIMER_POLL, 0, &due) || due)
		return -EIO;
	rc = arm_timer(d, 10 * NSEC_PER_SEC);
	if (rc)
		return rc;
	rc = timer_op(d, BH_BSP_TIMER_CANCEL, 0, NULL);
	if (rc || hrtimer_active(&d->timer) || atomic_read(&d->pending))
		return -EIO;
	return 0;
}

/* The existing assembly spins after hostcall 64. Require a Linux timer
 * landing in that stream, not just a callback after a sleeping wait. */
static int active_timer(struct fki_selftest *st, u64 seq)
{
	struct bh_bsp_deadline *d = st->timer;
	struct fki_cpu *c = st->c;
	u64 due = 0;
	int rc;

	if (st->hostcalls != NR_HOSTCALLS || st->fired_seq)
		return 0;
	bh_bsp_deadline_landed(d, c, seq);
	if (d->irq.sequence != seq || !seq)
		return atomic_read(&d->pending) < 0 ? -EIO : 0;
	/* No admitted subsequent hostcall, so TAKE must not claim it.
	 * Do not manufacture a matching Monterey interrupt frame. */
	if (timer_op(d, BH_BSP_TIMER_TAKE, 0, NULL) != -ESTALE)
		return -EIO;
	rc = timer_op(d, BH_BSP_TIMER_POLL, 0, &due);
	if (rc || !due)
		return -EIO;
	if (c->reason != FKI_EXIT_EVENT || (c->regs.vector & 0xff) != LOCAL_TIMER_VECTOR ||
	    !c->regs.r14 || !seq || !fki_view_drained(st->view) ||
	    due != d->deadline || clock_ns(d) < due || !preemptible() || irqs_disabled())
		return -EAGAIN;
	if (timer_op(d, BH_BSP_TIMER_POLL, 0, &due) || due)
		return -EIO;
	st->fired_seq = seq;
	complete(&st->kick);
	return 0;
}
#endif

static void run_main(struct fki_selftest *st)
{
	struct task_struct *revoker;
	u64 seq = 0, exits0 = st->c->exits, holds0 = st->c->holds;
	unsigned long deadline = jiffies + 10 * HZ;
	unsigned int other;
	bool joined = false, blocked = false, joining = false;
	int rc;

	reset_regs(st, fki_selftest_payload, NR_HOSTCALLS);
	reinit_completion(&st->kick);
	reinit_completion(&st->revoked);
	st->abort = false;
	st->remote_rc = -EINPROGRESS;
	st->hostcalls = st->async = st->slices = 0;
	memset(st->by_vector, 0, sizeof(st->by_vector));
	cpus_read_lock();
	other = cpumask_any_but(cpu_online_mask, st->cpu);
	revoker = other >= nr_cpu_ids ? ERR_PTR(-ENODEV) :
		  kthread_run_on_cpu(fki_selftest_revoker, st, other, "fki-revoke/%u");
	cpus_read_unlock();
	if (IS_ERR(revoker)) {
		CHECK(st, 0, "revoker thread %ld", PTR_ERR(revoker));
		return;
	}
	st->remote = true;

	for (;;) {
#ifdef CONFIG_XNULINUX_FKI
		rc = fki_clock_bsp_check(st->timer->generation, st->cpu);
		if (rc)
			break;
#endif
		rc = fki_interval_run(&st->handle, st->gen, st->c, &seq);
		st->slices++;
		if (rc < 0)
			break;
		if (rc == FKI_SLICE_HOSTCALL) {
			struct fki_regs *r = &st->c->regs;

			if (r->rsi != 0x830 || r->rdi != st->hostcalls ||
			    !preemptible() || irqs_disabled() || !fki_view_drained(st->view)) {
				rc = -EPROTO;
				break;
			}
			rc = fki_interval_begin_hostcall(&st->handle, st->gen, seq);
			if (rc)
				break;
			if (st->block) {
				/* Hold an actual servicing receipt across remote
				 * revocation. No synthetic userspace RPC or device. */
				joining = true;
				joined = join_revoker(st, false);
				if (joined) {
					rc = fki_interval_release(&st->handle, st->gen);
					CHECK(st, rc == -EBUSY, "service still owns the slot rc=%d", rc);
					rc = fki_interval_drain_host(&st->handle, st->gen);
					CHECK(st, rc == -EBUSY, "servicing is not drained rc=%d", rc);
				}
				rc = fki_interval_complete_hostcall(&st->handle, st->gen, seq);
				blocked = joined && rc == -ECANCELED;
				break;
			}
			r->rax = 3 * r->rdi + 1;
			rc = fki_interval_complete_hostcall(&st->handle, st->gen, seq);
			if (rc)
				break;
			if (++st->hostcalls == NR_HOSTCALLS) {
#ifdef CONFIG_XNULINUX_FKI
				rc = arm_timer(st->timer, 20 * NSEC_PER_MSEC);
				if (rc)
					break;
#else
				complete(&st->kick);
#endif
			}
		} else {
			st->async++;
			st->by_vector[st->c->regs.vector & 0xff]++;
#ifdef CONFIG_XNULINUX_FKI
			rc = fki_clock_bsp_check(st->timer->generation, st->cpu);
			if (!rc)
				rc = active_timer(st, seq);
			if (rc)
				break;
#endif
		}
		if (time_after(jiffies, deadline)) {
			rc = -ETIMEDOUT;
			break;
		}
		cond_resched();
	}

	if (!joining)
		joined = join_revoker(st, true);
	CHECK(st, rc == -ECANCELED && joined, "remote cancellation rc=%d joined=%d", rc, joined);
	if (!joined)
		return;
	if (st->block) {
		CHECK(st, blocked, "revoked service could not publish its reply");
		rc = fki_interval_complete_hostcall(&st->handle, st->gen, seq);
		CHECK(st, rc == -ESTALE, "completion cannot replay rc=%d", rc);
	} else {
		CHECK(st, st->hostcalls == NR_HOSTCALLS && st->c->regs.r13 == NR_HOSTCALLS,
		      "hostcalls %llu/%u serviced on restored task", st->hostcalls, NR_HOSTCALLS);
		CHECK(st, st->async > 0 && st->c->regs.r14 > 0,
		      "foreign spin %llu with %llu Linux IRQ landings", st->c->regs.r14, st->async);
#ifdef CONFIG_XNULINUX_FKI
		CHECK(st, st->fired_seq && st->fired_seq < seq,
		      "due Linux local timer in spin, sequence %llu", st->fired_seq);
		CHECK(st, seq && st->c->test_posted_seq == seq &&
		      st->c->reason == FKI_EXIT_EVENT &&
		      (st->c->regs.vector & 0xff) == X86_TRAP_NMI,
		      "ARMED recall and NMI landing seq=%llu posted=%llu",
		      seq, st->c->test_posted_seq);
#else
		WRITE_ONCE(nmi_target, UINT_MAX);
		if (nmi_gap_us >= 1000)
			CHECK(st, atomic_read(&expected_nmis) == 0, "all %u test NMIs claimed by Linux",
			      nmis);
		else
			CHECK(st, atomic_read(&expected_nmis) < nmis, "%u of %u test NMIs claimed",
			      nmis - atomic_read(&expected_nmis), nmis);
#endif
	}
	pr_info("fki-selftest: slices=%llu exits=%llu held=%llu timer=%llu nmi=%llu\n",
		st->slices, st->c->exits - exits0, st->c->holds - holds0,
		st->by_vector[LOCAL_TIMER_VECTOR], st->by_vector[NMI_VECTOR]);
	rc = fki_interval_run(&st->handle, st->gen, st->c, &seq);
	CHECK(st, rc == -ECANCELED, "no re-entry after recall rc=%d", rc);
}

static void run_fault(struct fki_selftest *st)
{
	u64 seq = 0;
	unsigned long deadline = jiffies + HZ;
	int rc;

	rc = open_interval(st, true);
	if (rc) {
		CHECK(st, 0, "reopen interval rc=%d", rc);
		return;
	}
	reset_regs(st, fki_selftest_fault, 0);
	do {
		rc = fki_interval_run(&st->handle, st->gen, st->c, &seq);
	} while (!rc && time_before(jiffies, deadline));
	CHECK(st, rc == -EFAULT, "foreign #UD ends the interval (rc=%d)", rc);
	CHECK(st, st->c->regs.vector == X86_TRAP_UD && st->c->regs.r15 == 0x1234 &&
	      st->c->regs.rip > (u64)fki_selftest_fault, "fault frame vector=%llu rip=%pS r15=%llx",
	      st->c->regs.vector, (void *)st->c->regs.rip, st->c->regs.r15);
	rc = fki_interval_run(&st->handle, st->gen, st->c, &seq);
	CHECK(st, rc == -ECANCELED, "no re-entry after a fault (rc=%d)", rc);
}

static void run_negative(struct fki_selftest *st)
{
	u64 seq = 0;
	int rc;

	rc = open_interval(st, false);
	if (rc) {
		CHECK(st, 0, "open interval rc=%d", rc);
		return;
	}
	rc = fki_interval_run(&st->handle, st->gen, st->c, &seq);
	CHECK(st, rc == -ENXIO, "entry without an MM claim refused (rc=%d)", rc);
	rc = fki_interval_claim_selftest(&st->handle, st->gen, st->c, st->view);
	CHECK(st, rc == 0, "claim (rc=%d)", rc);
	rc = fki_interval_prepare_entry(&st->handle, st->gen, &seq);
	CHECK(st, rc == -EOPNOTSUPP, "old prepare_entry path still refuses (rc=%d)", rc);
	rc = fki_interval_run(&st->handle, st->gen + 1, st->c, &seq);
	CHECK(st, rc == -ESTALE, "wrong generation refused (rc=%d)", rc);
	rc = fki_interval_begin_hostcall(&st->handle, st->gen, 1);
	CHECK(st, rc == -ESTALE, "stale hostcall receipt refused (rc=%d)", rc);
	CHECK(st, seq == 0 && st->c->entries == 0, "no entry was committed");
}

#ifdef CONFIG_XNULINUX_FKI
/* The earlier service pin covers the whole test, including both grants,
 * negative submissions and cleanup. Use real grants, never interval IDs
 * as a substitute for the clock's monotonically increasing generation. */
static noinline int provider_cycle(struct fki_selftest *st, bool block)
{
	struct fki_first_start request = {};
	struct fki_region duplicate = {};
	struct bh_bsp_deadline timer;
	struct fki_bsp_clock pair;
	u64 old_epoch = st->gen, id;
	int rc, err;

	rc = fki_contig_alloc(PAGE_SIZE, &st->loan);
	if (rc)
		return rc;
	id = (unsigned long)st->loan.handle;
	if (!st->loan.va || st->loan.size < PAGE_SIZE || id <= st->old_id) {
		rc = -EIO;
		goto release;
	}
	rc = fki_contig_alloc(PAGE_SIZE, &duplicate);
	if (!rc)
		fki_contig_free(&duplicate);
	if (rc != -EBUSY) {
		rc = -EIO;
		goto release;
	}
	/* Invalid prior identity, not an executable request. No first
	 * tables, image, entry or stack can ever be submitted here. */
	request.grant_id = st->old_id;
	request.grant_pa = st->loan.pa;
	request.grant_bytes = st->loan.size;
	rc = fki_exec_first_start_v2(st->cpu, &st->loan, &request, FKI_FIRST_STAGE_ONLY);
	if (rc != -ESTALE) {
		rc = -EIO;
		goto release;
	}
	rc = fki_clock_bsp_bind(id, st->cpu, &pair);
	if (rc)
		goto release;
	bh_bsp_deadline_init(&timer, &pair, st->cpu);
	st->timer = &timer;
	st->block = block;
	st->fired_seq = 0;
	rc = pair.generation == id ? check_timer(st) : -ESTALE;
	if (!rc && block)
		rc = arm_timer(&timer, 10 * NSEC_PER_SEC);
	if (!rc)
		rc = open_interval(st, true);
	if (!rc && fki_interval_revoke(&st->handle, old_epoch) != -ESTALE)
		rc = -EIO;
	if (!rc) {
		run_main(st);
		rc = fki_clock_bsp_check(id, st->cpu);
	}
	if (block && !rc && !hrtimer_active(&timer.timer))
		rc = -EAGAIN;
	bh_bsp_deadline_retire(&timer);
	st->timer = NULL;
	if (timer.generation || atomic_read(&timer.pending) || timer.irq.sequence ||
	    timer_op(&timer, BH_BSP_TIMER_POLL, 0, NULL) != -ESTALE)
		rc = -EIO;
	close_interval(st);
	if (st->reserved || st->remote)
		return -EBUSY;
	err = fki_clock_bsp_unbind(id);
	if (err)
		return err;	/* keep the pinned grant on an unverified unbind */
	if (fki_clock_bsp_check(id, st->cpu) != -ESTALE)
		rc = -EIO;
release:
	fki_contig_free(&st->loan);
	if (st->loan.handle || st->loan.va || st->loan.size)
		return -EBUSY;
	err = fki_x86_contig_retry();
	if (!rc && !err)
		st->old_id = id;
	return rc ? rc : err;
}

static int check_firmware(void)
{
	const void *data = NULL;
	unsigned long size = 0;
	void *blob = NULL;
	int rc;

	if (!firmware) {
		pr_info("fki-selftest: firmware NOT_REQUESTED\n");
		return 0;
	}
	rc = fki_blob_get("xnu/kernel-x86_64.macho", &data, &size, &blob);
	if (rc)
		return rc;
	if (!blob || !data || !size) {
		rc = -ENODATA;
	} else if (IS_BUILTIN(CONFIG_CRYPTO_LIB_SHA256)) {
		u8 hash[SHA256_DIGEST_SIZE];

		sha256(data, size, hash);
		pr_info("fki-selftest: firmware bytes=%lu sha256=%*phN\n",
			size, SHA256_DIGEST_SIZE, hash);
	} else {
		rc = -EOPNOTSUPP;
	}
	if (blob)
		fki_blob_put(blob);
	return rc;
}

static void run_provider(struct fki_selftest *st)
{
	static const char message[] = "fki-selftest: pinned Linux service generation checks";
	u8 seed[32];
	int rc, image_rc;

	rc = fki_exec_services_get();
	CHECK(st, !rc, "service gate rc=%d", rc);
	if (rc)
		return;
	if (fki_version() != FKI_VERSION || fki_exec_linux_cpu(st->cpu) != st->cpu) {
		CHECK(st, false, "FKI version or CPU selection");
		goto out;
	}
	rc = fki_random_wait();
	CHECK(st, !rc, "RNG ready rc=%d", rc);
	if (rc)
		goto out;
	fki_random(seed, sizeof(seed));
	memzero_explicit(seed, sizeof(seed));
	fki_log(message, sizeof(message) - 1);
	image_rc = check_firmware();
	rc = provider_cycle(st, false);
	CHECK(st, !rc, "active grant=%llu rc=%d", st->old_id, rc);
	if (!st->failures) {
		rc = provider_cycle(st, true);
		CHECK(st, !rc, "blocked service on next grant=%llu rc=%d", st->old_id, rc);
	}
	if (firmware)
		CHECK(st, !image_rc, "firmware round trip rc=%d", image_rc);
out:
	fki_exec_services_put();
}
#endif

static int fki_selftest_thread(void *data)
{
	struct fki_selftest *st = data;
	struct fki_foreign_layout layout = {
		.gdt = { 0, 0x00af9b000000ffffULL, 0x00cf93000000ffffULL },
		.nr_gdt = 3,
	};
	int rc;

	st->c = fki_cpu_alloc(st->cpu, &layout);
	st->view = fki_view_alloc();
	st->stack = (void *)get_zeroed_page(GFP_KERNEL);
	if (!st->c || !st->view || !st->stack) {
		CHECK(st, 0, "allocation");
		goto out;
	}
	rc = fki_cpu_xstate_init(st->c);
	if (!rc)
		rc = fki_cpu_map_into(st->c, st->view);
	if (!rc)
		rc = fki_view_map_kernel(st->view, (unsigned long)fki_selftest_payload, PAGE_SIZE,
					 PAGE_KERNEL_ROX);
	if (!rc)
		rc = fki_view_map_kernel(st->view, (unsigned long)st->stack, PAGE_SIZE, PAGE_KERNEL);
	if (rc) {
		CHECK(st, 0, "view build rc=%d", rc);
		goto out;
	}
	st->c->foreign_cr3 = fki_view_cr3(st->view);
	st->c->foreign_sel[0] = st->c->foreign_sel[1] = st->c->foreign_sel[4] = 0x10;
	st->c->foreign_tsc_aux = 0;	/* foreign vCPU index 0 */

	run_negative(st);
	close_interval(st);
	if (st->failures)
		goto out;
#ifdef CONFIG_XNULINUX_FKI
	run_provider(st);
#else
	rc = open_interval(st, true);
	if (rc) {
		CHECK(st, 0, "open interval rc=%d", rc);
	} else {
		rc = register_nmi_handler(NMI_LOCAL, fki_selftest_nmi, 0, "fki_selftest");
		if (rc) {
			CHECK(st, 0, "NMI handler rc=%d", rc);
		} else {
			run_main(st);
			if (!st->remote)
				unregister_nmi_handler(NMI_LOCAL, "fki_selftest");
		}
	}
	close_interval(st);
#endif
	if (!st->failures) {
		run_fault(st);
		close_interval(st);
	}
out:
	if (st->reserved || st->remote || fki_view_free(st->view)) {
		CHECK(st, false, "incomplete return, retaining view, CPU and stack");
	} else {
		fki_cpu_free(st->c);
		free_page((unsigned long)st->stack);
	}
	pr_info("fki-selftest: %s on cpu %u with PTI %s (%d failures)\n",
		st->failures ? "FAILED" : "PASSED", st->cpu,
		boot_cpu_has(X86_FEATURE_PTI) ? "on" : "off", st->failures);
	return st->failures ? -EIO : 0;
}

static int __init fki_selftest_init(void)
{
	static struct fki_selftest st;
	struct task_struct *t;

#ifdef CONFIG_XNULINUX_FKI
	if (!provider)
		return 0;
	if (!fki_interval_provider_ready()) {
		pr_info("fki-selftest: skipped (built-in interval unavailable)\n");
		return 0;
	}
#endif
	cpus_read_lock();
	if (num_online_cpus() < 2 || !fki_cpu_host_supported()) {
		pr_info("fki-selftest: skipped (cpus=%u, host supported=%d)\n", num_online_cpus(),
			fki_cpu_host_supported());
		cpus_read_unlock();
		return 0;
	}
	st.cpu = cpumask_last(cpu_online_mask);
	init_completion(&st.kick);
	init_completion(&st.revoked);
	t = kthread_run_on_cpu(fki_selftest_thread, &st, st.cpu, "fki-selftest/%u");
	cpus_read_unlock();
	return PTR_ERR_OR_ZERO(t);
}
late_initcall(fki_selftest_init);
