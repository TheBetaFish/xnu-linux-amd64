/* SPDX-License-Identifier: GPL-2.0-only */
/* Private to the bound worker in cpu.c. The interval authorizes each
 * request and its completion. Nothing in an IRQ dereferences XNU data.
 */
#ifndef BH_BSP_DEADLINE_H
#define BH_BSP_DEADLINE_H

#define BH_BSP_TIMER_CALL 0x584e5554494d4531ULL /* XNUTIME1 */

enum bh_bsp_timer_op {
	BH_BSP_TIMER_ARM = 1,
	BH_BSP_TIMER_CANCEL = 2,
	BH_BSP_TIMER_TAKE = 3,
	BH_BSP_TIMER_WAIT = 4,
	BH_BSP_TIMER_POLL = 5,
	/* Once, before the first ARM: XNU registers its original idt64 stub
	 * for Linux's local timer vector. RSI entry, R8 vector. */
	BH_BSP_TIMER_VECTOR = 6,
};

/* Delivery state of one recorded timer receipt. Only an entry that the
 * transition actually committed with the prepared frame is DELIVERED. */
enum bh_bsp_irq_state {
	BH_BSP_IRQ_NONE,
	BH_BSP_IRQ_ARMED,	/* frame requested for the next entry */
	BH_BSP_IRQ_DELIVERED,	/* XNU entered its stub; TAKE must follow */
};

/* Only the worker reads or writes this record. Scalar comparisons only.
 * A local timer landing need not have caused the expiry (e.g. broadcast
 * ticks and posted deadlines). Both facts are required independently.
 */
struct bh_bsp_irq {
	u64 sequence, rip, rsp, rflags, deadline, cs, ss;
};

/* Exactly one on-stack timer per bound BSP run. Only the worker changes
 * deadline, always after joining the previous callback. The hard IRQ
 * publishes once, the worker claims once. No global slot to reuse.
 */
struct bh_bsp_deadline {
	struct hrtimer timer;
	struct bh_bsp_irq irq;
	struct swait_queue_head idle;
	u64 generation, tsc_base, deadline;
	u32 scale;
	unsigned int cpu;
	atomic_t pending;	/* 0, 1 (due), or terminal clock/CPU error */
	/* expected: the relocated __intr_0xec from loader metadata (0: none,
	 * VECTOR refused). entry: the accepted registration. */
	u64 expected_entry, entry;
	/* Resume RIP of the last hostcall. Landings there stay masked until
	 * XNU leaves that instruction (sti; int $0x80; cli windows). */
	u64 resume_rip;
	enum bh_bsp_irq_state inject;
};

/* Identical to Monterey's shift-zero PAL nanotime since tsc_at_boot.
 * A CLOCK_MONOTONIC delay is only a wakeup estimate. Linux may slew it.
 * Recheck in the caller's time domain before reporting an expiry.
 */
static int bh_bsp_deadline_left(const struct bh_bsp_deadline *d, ktime_t *left)
{
	u64 cycles, now;

	if (smp_processor_id() != d->cpu)
		return -EXDEV;
	cycles = rdtsc_ordered();
	if (cycles < d->tsc_base)
		return -ERANGE;
	now = mul_u64_u32_shr(cycles - d->tsc_base, d->scale, 32);
	*left = now >= d->deadline ? 0 :
		ns_to_ktime(min_t(u64, d->deadline - now, KTIME_MAX));
	return 0;
}

static enum hrtimer_restart bh_bsp_deadline_fire(struct hrtimer *t)
{
	struct bh_bsp_deadline *d = container_of(t, struct bh_bsp_deadline, timer);
	ktime_t left;
	int rc = bh_bsp_deadline_left(d, &left);

	if (!rc && left) {
		hrtimer_set_expires(t, ktime_add_safe(hrtimer_cb_get_time(t), left));
		return HRTIMER_RESTART;
	}
	/* The pinned IRQ already lands on the owner CPU. No second IPI,
	 * callback into XNU, or wakeup of an unrelated sleeping service.
	 */
	atomic_set(&d->pending, rc ? rc : 1);
	swake_up_one(&d->idle);
	return HRTIMER_NORESTART;
}

static void bh_bsp_deadline_init(struct bh_bsp_deadline *d,
				 const struct fki_bsp_clock *a, unsigned int cpu)
{
	d->irq = (struct bh_bsp_irq){};
	d->generation = a->generation;
	d->tsc_base = a->tsc_base;
	d->scale = a->scale;
	d->cpu = cpu;
	d->deadline = 0;
	d->expected_entry = 0;
	d->entry = 0;
	d->resume_rip = 0;
	d->inject = BH_BSP_IRQ_NONE;
	atomic_set(&d->pending, 0);
	init_swait_queue_head(&d->idle);
	hrtimer_setup_on_stack(&d->timer, bh_bsp_deadline_fire, CLOCK_MONOTONIC,
			       HRTIMER_MODE_REL_PINNED_HARD);
}

/* Call only after FKI_SLICE_ASYNC has landed in Linux and passed the
 * MM/TLB and clock checks. The interval CPU code checks the local timer
 * ISR bit before Linux handles that vector. Ignore abandoned entries,
 * stale register contents, unrelated IRQs and non-BSP frames. The stubs
 * push a sign-extended byte, the scalar protocol uses the unsigned vector.
 * No saved register is changed and no instruction pointer is selected.
 */
static inline void bh_bsp_deadline_landed(struct bh_bsp_deadline *d,
					 const struct fki_cpu *c, u64 seq)
{
	const struct fki_regs *r = &c->regs;
	bool masked = !c->user_mode && d->resume_rip && r->rip == d->resume_rip;
	bool frame_ok = c->user_mode ?
		(c->user_abi && r->cs == c->user_abi->user64_cs && r->ss == c->user_abi->user_ds) :
		(r->cs == FKI_FOREIGN_CS && r->ss == 0x10);

	if (!masked)
		d->resume_rip = 0;
	d->irq = (struct bh_bsp_irq){};
	if (masked)
		return;
	if (d->inject != BH_BSP_IRQ_NONE || !seq || seq == U64_MAX ||
	    !d->generation || c->cpu != d->cpu ||
	    c->reason != FKI_EXIT_EVENT || (r->vector & 0xff) != LOCAL_TIMER_VECTOR ||
	    r->error || !frame_ok ||
	    !(r->rflags & X86_EFLAGS_IF) || !r->rip || !r->rsp ||
	    !d->deadline || atomic_read(&d->pending) != 1)
		return;
	d->irq = (struct bh_bsp_irq){
		.sequence = seq, .rip = r->rip, .rsp = r->rsp,
		.rflags = r->rflags, .deadline = d->deadline, .cs = r->cs, .ss = r->ss,
	};
}

/* An IRQ claim must be the very next admitted service. A due expiry
 * alone is sufficient only for the non-IRQ idle and active safe points.
 * This check does not build an XNU interrupt frame or cause re-entry.
 */
static bool bh_bsp_irq_matches(const struct bh_bsp_deadline *d,
			       const struct fki_regs *r, u64 seq)
{
	const struct bh_bsp_irq *i = &d->irq;

	return d->inject == BH_BSP_IRQ_DELIVERED &&
	       i->sequence && seq && seq - 1 == i->sequence &&
	       i->deadline == d->deadline && atomic_read(&d->pending) == 1 &&
	       r->rsi == i->rip && r->r8 == i->rsp && r->r9 == LOCAL_TIMER_VECTOR &&
	       r->r10 == i->cs && r->r11 == i->rflags && r->r12 == i->ss;
}

/* Called after a checked owner landing and begin_hostcall, with IRQs
 * enabled. ARM replaces both an armed timer and an unclaimed expiry.
 * CANCEL joins the handler even if it is rearming after an early wake.
 * A rejected request cannot consume a pending expiry. RCX is meaningful
 * only after a successful interval_complete_hostcall.
 */
static int bh_bsp_deadline_service(struct bh_bsp_deadline *d, struct fki_regs *r, u64 seq)
{
	ktime_t left;
	int event, rc;

	if (!d->generation || r->rdx != d->generation)
		return -ESTALE;
	if (r->rax != BH_BSP_TIMER_CALL ||
	    r->rdi < BH_BSP_TIMER_ARM || r->rdi > BH_BSP_TIMER_VECTOR)
		return -EINVAL;
	/* A delivered IRQ is claimed first, by its own TAKE. */
	if (d->inject != BH_BSP_IRQ_NONE && r->rdi != BH_BSP_TIMER_TAKE)
		return -EPROTO;
	if (r->rdi == BH_BSP_TIMER_VECTOR) {
		/* Exactly the relocated stub named by loader metadata, for the
		 * vector Linux uses, once. Execute rights are checked again in
		 * the published view at every injection. Consumes no expiry. */
		if (d->entry)
			return -EALREADY;
		if (!d->expected_entry || r->rsi != d->expected_entry ||
		    r->r8 != LOCAL_TIMER_VECTOR)
			return -EINVAL;
		d->entry = r->rsi;
		r->rcx = 0;
		return 0;
	}
	if (r->rdi == BH_BSP_TIMER_ARM && !d->entry)
		return -EPROTO;
	if (r->rdi == BH_BSP_TIMER_TAKE) {
		if (!bh_bsp_irq_matches(d, r, seq))
			return -ESTALE;
		d->inject = BH_BSP_IRQ_NONE;
	} else if (r->rdi == BH_BSP_TIMER_ARM ? (!r->rsi || r->rsi == U64_MAX) : r->rsi != 0) {
		return -EINVAL;
	}

	d->irq = (struct bh_bsp_irq){};
	r->rcx = 0;
	if (r->rdi == BH_BSP_TIMER_WAIT) {
		/* No indefinite park while a revoke waits on this service.
		 * Queue first, then sample pending, closing the wakeup race.
		 * A timeout or a spurious wake alone never posts a deadline.
		 * The caller rechecks the interval after this sleep.
		 */
		DECLARE_SWAITQUEUE(wait);
		ktime_t timeout = ns_to_ktime(NSEC_PER_MSEC);

		if (prepare_to_swait_event(&d->idle, &wait, TASK_INTERRUPTIBLE))
			return -EINTR;
		if (!atomic_read(&d->pending))
			schedule_hrtimeout(&timeout, HRTIMER_MODE_REL);
		finish_swait(&d->idle, &wait);
	}
	if (r->rdi == BH_BSP_TIMER_TAKE || r->rdi == BH_BSP_TIMER_WAIT ||
	    r->rdi == BH_BSP_TIMER_POLL) {
		event = atomic_xchg(&d->pending, 0);
		if (event < 0)
			return event;
		if (event)
			r->rcx = d->deadline;
		return 0;
	}

	hrtimer_cancel(&d->timer);
	event = atomic_xchg(&d->pending, 0);
	if (event < 0)
		return event;
	d->deadline = r->rsi;
	if (r->rdi == BH_BSP_TIMER_CANCEL)
		return 0;

	preempt_disable();
	rc = bh_bsp_deadline_left(d, &left);
	if (!rc) {
		if (left)
			hrtimer_start(&d->timer, left, HRTIMER_MODE_REL_PINNED_HARD);
		else
			atomic_set(&d->pending, 1);
	}
	preempt_enable();
	return rc;
}

/*
 * Request delivery of the receipt just recorded: the next entry prepares
 * the interrupt frame through the published view and enters XNU's stub
 * (fki_interval_run, fki_view_prepare_irq_frame, fki_switch_64.S). Only
 * for the landing that recorded it, with the context unchanged since.
 */
static void bh_bsp_deadline_inject(struct bh_bsp_deadline *d, struct fki_cpu *c, u64 seq)
{
	const struct fki_regs *r = &c->regs;
	const struct bh_bsp_irq *i = &d->irq;

	if (!d->entry || d->inject != BH_BSP_IRQ_NONE || c->inject_rip ||
	    !i->sequence || i->sequence != seq || r->rip != i->rip ||
	    r->rsp != i->rsp || r->rflags != i->rflags || r->cs != i->cs ||
	    r->ss != i->ss || !(r->rflags & X86_EFLAGS_IF) ||
	    i->deadline != d->deadline || atomic_read(&d->pending) != 1)
		return;
	c->inject_rip = d->entry;
	d->inject = BH_BSP_IRQ_ARMED;
}

/*
 * Only the bound worker arbitrates receipts. A revoked or failed run
 * never comes here. An abandoned entry can move the existing receipt
 * exactly one sequence, without changing its interrupted context.
 * A committed entry must reach its own TAKE before any other service.
 */
static int bh_bsp_deadline_landing(struct bh_bsp_deadline *d, struct fki_cpu *c,
				   u64 seq, int kind)
{
	const struct fki_regs *r = &c->regs;
	const struct bh_bsp_irq *i = &d->irq;

	if (d->inject == BH_BSP_IRQ_NONE)
		return c->inject_rip || c->inject_delivered ? -EPROTO : 0;
	if (d->inject != BH_BSP_IRQ_ARMED || !seq || !i->sequence ||
	    seq - 1 != i->sequence || c->cpu != d->cpu || !d->entry ||
	    c->inject_rip != d->entry || i->deadline != d->deadline ||
	    atomic_read(&d->pending) != 1)
		return -ESTALE;
	if (c->reason == FKI_EXIT_ABANDONED) {
		if (c->user_injected) {
			/* The ISF is already prepared but no instruction ran.
			 * Keep the original interrupted frame and retry that gate. */
			if (!c->handler_pending || !c->user_abi || !c->user_window ||
			    c->user_mode || c->inject_delivered || kind != FKI_SLICE_ASYNC ||
			    r->rip != c->user_abi->ks_dispatch_user || seq == U64_MAX ||
			    i->cs != c->user_abi->user64_cs || i->ss != c->user_abi->user_ds)
				return -EPROTO;
			d->irq.sequence = seq;
			return 0;
		}
		if (kind != FKI_SLICE_ASYNC || c->inject_delivered ||
		    seq == U64_MAX || r->rip != i->rip || r->rsp != i->rsp ||
		    r->rflags != i->rflags || r->cs != FKI_FOREIGN_CS ||
		    r->ss != 0x10 || (r->vector & 0xff) != LOCAL_TIMER_VECTOR ||
		    r->error)
			return -EPROTO;
		d->irq.sequence = seq;
		return 0;
	}
	if (c->reason != FKI_EXIT_EVENT || !c->inject_delivered)
		return -EPROTO;

	c->inject_delivered = false;
	c->inject_rip = 0;
	d->inject = BH_BSP_IRQ_DELIVERED;
	if (kind != FKI_SLICE_HOSTCALL || r->cs != FKI_FOREIGN_CS ||
	    r->ss != 0x10 || r->error || (r->vector & 0xff) != FKI_HOSTCALL_VECTOR ||
	    r->rax != BH_BSP_TIMER_CALL || r->rdi != BH_BSP_TIMER_TAKE ||
	    r->rdx != d->generation || !bh_bsp_irq_matches(d, r, seq))
		return -EPROTO;
	return 0;
}

/* Every exit after init, including revoke or failed publish, joins any
 * callback before returning the worker stack or unbinding the clock.
 */
static int bh_bsp_deadline_retire(struct bh_bsp_deadline *d)
{
	int pending;

	hrtimer_cancel(&d->timer);
	pending = atomic_read(&d->pending);
	destroy_hrtimer_on_stack(&d->timer);
	atomic_set(&d->pending, 0);
	d->deadline = 0;
	d->irq = (struct bh_bsp_irq){};
	d->entry = 0;
	d->expected_entry = 0;
	d->resume_rip = 0;
	d->inject = BH_BSP_IRQ_NONE;
	d->generation = 0;
	return pending < 0 ? pending : 0;
}

#endif
