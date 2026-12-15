// SPDX-License-Identifier: GPL-2.0-only
/*
 * Linux ownership of a native FKI execution interval. No module exports.
 * Entry remains unavailable until arch/x86 can perform and restore the
 * transition with continuous protection and acknowledged asynchronous exit.
 */
#include <linux/completion.h>
#include <linux/cpu.h>
#include <linux/cpuhotplug.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/percpu.h>
#include <linux/preempt.h>
#include <linux/sched/task.h>
#include <linux/spinlock.h>
#include <asm/fki_entry.h>
#include <asm/fki_task_mm.h>
#include <asm/xnufusion_mm.h>
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
#include <linux/smp.h>
#include <asm/apic.h>
#include <asm/fki_switch.h>
#include <asm/processor-flags.h>
#include <asm/cpufeature.h>
#include <asm/pgtable.h>
#include <asm/special_insns.h>
#include <asm/msr.h>
#include <asm/processor.h>
#include <asm/tlbflush.h>
#include <asm/trapnr.h>
#endif

enum interval_phase {
	INTERVAL_FREE,
	INTERVAL_READY,
	INTERVAL_ENTRY,
	INTERVAL_SERVICE_READY,
	INTERVAL_SERVICING,
	INTERVAL_RETURNED,
};

struct fki_slot {
	struct fki_interval *handle;
	struct task_struct *owner;
	u64 generation;
	u64 sequence;
	unsigned int cpu;
	enum interval_phase phase;
	bool revoked;
	/* Borrowed until MM retirement under the binding mutex. */
	const struct xnufusion_mm_lease *lease;
	const struct xnufusion_mm_binding *binding;
	struct mm_struct *task_mm;
	u64 map_generation;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	/* Published Linux-owned execution root and the block mapped into it. */
	struct fki_view *view;
	/* CPL3 member of the published task pair, NULL for Idle. It is
	 * published, noted, landed and withdrawn together with view. */
	struct fki_view *user_view;
	u64 staged_sequence;
	u64 copied_sequence;
	u64 flushed_sequence;	/* receipt for this exact entry and old view */
	struct fki_cpu *entry_cpu;	/* borrowed during this committed slice */
	const struct fki_cpu *view_cpu;
	struct completion *withdrawn;	/* owned by the binding through notifier removal */
#endif
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	const struct fki_cpu *test_cpu;
	struct fki_view *test_view;
#endif
};

/* No foreign execution, sleeping work or remote callback occurs under lock. */
static DEFINE_RAW_SPINLOCK(interval_lock);
static DEFINE_PER_CPU(struct fki_slot, interval_slot);
static u64 last_generation;
static bool hotplug_ready;

/* Allocation and initialization are infrequent. Find an existing reservation
 * independently of the caller's hint, even if it was inadvertently overwritten.
 */
static unsigned int find_handle_locked(struct fki_interval *handle)
{
	unsigned int cpu;

	for_each_possible_cpu(cpu) {
		if (per_cpu(interval_slot, cpu).handle == handle)
			return cpu;
	}
	return nr_cpu_ids;
}

void fki_interval_init(struct fki_interval *handle)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&interval_lock, flags);
	handle->slot_cpu = find_handle_locked(handle);
	raw_spin_unlock_irqrestore(&interval_lock, flags);
}

static bool linux_worker(void)
{
	return in_task() && (current->flags & PF_KTHREAD) && preemptible();
}

static struct fki_slot *slot_locked(struct fki_interval *handle)
{
	struct fki_slot *slot;

	if (!handle || handle->slot_cpu >= nr_cpu_ids || !cpu_possible(handle->slot_cpu))
		return NULL;
	slot = &per_cpu(interval_slot, handle->slot_cpu);
	return slot->handle == handle ? slot : NULL;
}

/* The caller serializes the lifetime of i separately from this lock. */
static int owner_locked(struct fki_slot *i, u64 generation, bool on_cpu)
{
	if (!i || !generation || i->phase == INTERVAL_FREE || i->generation != generation)
		return -ESTALE;
	if (i->owner != current)
		return -EPERM;
	if (on_cpu && i->cpu != raw_smp_processor_id())
		return -EXDEV;
	return 0;
}

int fki_interval_cpu_busy(unsigned int cpu)
{
	unsigned long flags;
	int rc;

	if (cpu >= nr_cpu_ids || !cpu_possible(cpu))
		return -EINVAL;
	raw_spin_lock_irqsave(&interval_lock, flags);
	rc = per_cpu(interval_slot, cpu).handle ? -EBUSY : 0;
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

/* ONLINE teardown is fallible. A target hotplug thread cannot recall a CPU
 * which cannot schedule it. Revocation and acknowledged return remain separate.
 */
static int __init fki_interval_register_hotplug(void)
{
	int rc = cpuhp_setup_state_nocalls(CPUHP_AP_ONLINE_DYN, "x86/fki:online",
					   NULL, fki_interval_cpu_busy);

	if (rc < 0)
		return rc;
	WRITE_ONCE(hotplug_ready, true);
	return 0;
}
arch_initcall(fki_interval_register_hotplug);

int fki_interval_reserve(struct fki_interval *handle, unsigned int cpu, u64 *generation)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc;

	if (!handle || !generation || cpu >= nr_cpu_ids || !cpu_possible(cpu))
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	if (!READ_ONCE(hotplug_ready))
		return -EOPNOTSUPP;
	/* Take the hotplug reader only for publication, never for service I/O. */
	cpus_read_lock();
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = &per_cpu(interval_slot, cpu);
	if (!cpu_online(cpu) || !cpu_active(cpu))
		rc = -ENODEV;
	else if (cpu != raw_smp_processor_id())
		rc = -EXDEV;
	else if (i->handle || find_handle_locked(handle) < nr_cpu_ids)
		rc = -EBUSY;
	else if (last_generation == U64_MAX)
		rc = -EOVERFLOW;
	else {
		get_task_struct(current);
		i->owner = current;
		i->generation = ++last_generation;
		i->sequence = 0;
		i->cpu = cpu;
		i->revoked = false;
		i->phase = INTERVAL_READY;
		i->handle = handle;
		handle->slot_cpu = cpu;
		*generation = i->generation;
		rc = 0;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	cpus_read_unlock();
	return rc;
}

static bool has_claim(const struct fki_slot *slot)
{
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	if (slot->test_cpu)
		return true;
#endif
	return slot->lease != NULL;
}

static int claimable_locked(struct fki_slot *slot, u64 epoch)
{
	int rc = owner_locked(slot, epoch, false);

	if (rc)
		return rc;
	if (slot->revoked)
		return -ECANCELED;
	if (slot->phase != INTERVAL_READY || slot->sequence || has_claim(slot))
		return -EBUSY;
	return 0;
}

/* Slot release cannot overtake the lease; binding destruction requires
 * all leases to have been detached. The binding mutex nests outside this lock.
 */
int fki_interval_claim_mm(struct fki_interval *handle, u64 epoch,
			  const struct xnufusion_mm_lease *lease, struct mm_struct *mm)
{
	struct fki_slot *slot;
	unsigned long flags;
	int rc;

	if (!lease || !lease->binding || !lease->generation || !mm)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(handle);
	rc = claimable_locked(slot, epoch);
	if (!rc) {
		slot->lease = lease;
		slot->binding = lease->binding;
		slot->map_generation = lease->generation;
		slot->task_mm = mm;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

static bool mm_matches(const struct fki_slot *slot,
		       const struct xnufusion_mm_lease *lease, struct mm_struct *mm)
{
	return slot->lease == lease && slot->binding == lease->binding &&
	       slot->map_generation == lease->generation && slot->task_mm == mm;
}

#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
int fki_interval_claim_selftest(struct fki_interval *handle, u64 epoch, struct fki_cpu *c,
				struct fki_view *view)
{
	struct fki_slot *slot;
	unsigned long flags, root;
	int rc;

	if (!c || !view)
		return -EINVAL;
	if (!linux_worker() || current->mm)
		return -EPERM;
	root = fki_view_cr3(view);
	if (!root || root != c->foreign_cr3)
		return -EINVAL;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(handle);
	rc = claimable_locked(slot, epoch);
	if (!rc && c->cpu != slot->cpu)
		rc = -EXDEV;
	if (!rc) {
		slot->test_cpu = c;
		slot->test_view = view;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}
#endif

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
/*
 * A view always selects PCID zero and a flushing load. Linux owns every
 * tagged context (kern_pcid() is ASID + 1, with a separate PTI user tag).
 * Reject encoded flags, tags or an alias of the live Linux kernel root.
 * The caller has already matched this CPU's task MM against build_cr3().
 */
static bool interval_root_valid(const struct fki_view *view)
{
	unsigned long root = fki_view_cr3(view);

	lockdep_assert_irqs_disabled();
	return root && !(root & ~CR3_ADDR_MASK) && root != read_cr3_pa();
}

static bool pair_drained(const struct fki_slot *slot)
{
	return (!slot->view || fki_view_drained(slot->view)) &&
	       (!slot->user_view || fki_view_drained(slot->user_view));
}

/* The member the next entry of c loads. */
static struct fki_view *entry_view(const struct fki_slot *slot, const struct fki_cpu *c)
{
	struct fki_view *v = c->user_mode ? slot->user_view : slot->view;

	if (!v || !slot->view || !fki_view_published(slot->view) ||
	    (slot->user_view && (!fki_view_published(slot->user_view) ||
				 !interval_root_valid(slot->user_view) ||
				 fki_view_cr3(slot->user_view) == fki_view_cr3(slot->view))) ||
	    !interval_root_valid(slot->view) || c->foreign_cr3 != fki_view_cr3(v) ||
	    c->kernel_cr3 != fki_view_cr3(slot->view) ||
	    c->user_cr3 != (slot->user_view ? fki_view_cr3(slot->user_view) : 0))
		return NULL;
	return v;
}

/*
 * Publish the MM owner's Linux-owned execution root for this exact lease,
 * map generation and CPU block. Called with the binding mutex held, after
 * the transition pages were mapped into the root. Commit later requires
 * this pairing. Withdrawal is serialized with commit and landing.
 */
int fki_interval_publish_view(struct fki_interval *handle, u64 epoch,
			      const struct xnufusion_mm_lease *lease, struct mm_struct *mm,
			      struct fki_view *view, struct fki_cpu *c,
			      struct completion *withdrawn)
{
	struct fki_slot *slot;
	unsigned long flags;
	int rc;

	if (!lease || !mm || !view || !c || !withdrawn)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(handle);
	rc = owner_locked(slot, epoch, true);
	if (!rc && slot->revoked)
		rc = -ECANCELED;
	if (!rc && (slot->phase != INTERVAL_READY || slot->view || slot->user_view ||
		    slot->view_cpu || slot->entry_cpu || slot->withdrawn || !fki_view_drained(view)))
		rc = -EBUSY;
	if (!rc && !mm_matches(slot, lease, mm))
		rc = -ESTALE;
	if (!rc && !x86_fki_linux_mm_current(mm))
		rc = -EXDEV;
	if (!rc && (c->cpu != slot->cpu || fki_view_published(view) ||
		    !interval_root_valid(view)))
		rc = -EINVAL;
	if (!rc) {
		reinit_completion(withdrawn);
		slot->withdrawn = withdrawn;
		c->foreign_cr3 = c->kernel_cr3 = fki_view_cr3(view);
		c->user_cr3 = 0;
		c->user_mode = false;
		c->user_window = false;
		slot->view = view;
		slot->user_view = NULL;
		slot->view_cpu = c;
		fki_view_mark_published(view, true);
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

int fki_interval_replace_view(struct fki_interval *handle, u64 epoch, u64 sequence,
			      const struct xnufusion_mm_lease *lease, struct mm_struct *mm,
			      struct fki_view *first, struct fki_view *next,
			      struct fki_view *ufirst, struct fki_view *unext,
			      struct fki_cpu *cpu)
{
	struct fki_slot *slot;
	unsigned long flags;
	int rc;

	if (!handle || !lease || !mm || !first || !next || first == next || !cpu || !sequence ||
	    (unext && (unext == next || unext == first || unext == ufirst)) ||
	    (ufirst && (ufirst == next || ufirst == first)))
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(handle);
	rc = owner_locked(slot, epoch, true);
	if (!rc && slot->revoked)
		rc = -ECANCELED;
	if (!rc && (slot->sequence != sequence || slot->flushed_sequence != sequence ||
		    !mm_matches(slot, lease, mm) ||
		    slot->view != first || slot->user_view != ufirst || slot->view_cpu != cpu ||
		    cpu->user_mode || cpu->user_window ||
		    cpu->foreign_cr3 != fki_view_cr3(first) || cpu->kernel_cr3 != fki_view_cr3(first) ||
		    cpu->user_cr3 != (ufirst ? fki_view_cr3(ufirst) : 0)))
		rc = -ESTALE;
	if (!rc && (!x86_fki_linux_mm_current(mm) || cpu->cpu != slot->cpu))
		rc = -EXDEV;
	if (!rc && (!interval_root_valid(next) || fki_view_cr3(next) == fki_view_cr3(first) ||
		    (ufirst && fki_view_cr3(next) == fki_view_cr3(ufirst))))
		rc = -EINVAL;
	if (!rc && unext && (!fki_cpu_user_entry_safe() || !cpu->user_abi ||
			     !interval_root_valid(unext) ||
			     fki_view_cr3(unext) == fki_view_cr3(next) ||
			     fki_view_cr3(unext) == fki_view_cr3(first) ||
			     (ufirst && fki_view_cr3(unext) == fki_view_cr3(ufirst))))
		rc = -EINVAL;
	if (!rc && (slot->phase != INTERVAL_SERVICING || slot->entry_cpu ||
		    !slot->withdrawn || !fki_view_published(first) || !pair_drained(slot) ||
		    (ufirst && !fki_view_published(ufirst)) ||
		    fki_view_published(next) || !fki_view_drained(next) ||
		    (unext && (fki_view_published(unext) || !fki_view_drained(unext)))))
		rc = -EBUSY;
	if (!rc) {
		/* Landing already flushed both old members. The binding keeps
		 * its one withdrawal completion until the current pair is
		 * revoked. Both members change in this one critical section. */
		fki_view_mark_published(first, false);
		if (ufirst)
			fki_view_mark_published(ufirst, false);
		fki_view_mark_published(next, true);
		if (unext)
			fki_view_mark_published(unext, true);
		cpu->foreign_cr3 = cpu->kernel_cr3 = fki_view_cr3(next);
		cpu->user_cr3 = unext ? fki_view_cr3(unext) : 0;
		slot->view = next;
		slot->user_view = unext;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}
#endif

static int entry_allowed_locked(struct fki_slot *i, u64 gen)
{
	int rc = owner_locked(i, gen, true);

	if (rc)
		return rc;
	if (i->revoked)
		return -ECANCELED;
	if (!has_claim(i))
		return -ENXIO;
	if (i->phase != INTERVAL_READY)
		return -EBUSY;
	if (i->sequence == U64_MAX)
		return -EOVERFLOW;
	return 0;
}

int fki_interval_check_mm(struct fki_interval *handle, u64 epoch,
			  const struct xnufusion_mm_lease *lease, struct mm_struct *mm)
{
	struct fki_slot *slot;
	unsigned long flags;
	int rc;

	if (!lease || !mm)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(handle);
	rc = entry_allowed_locked(slot, epoch);
	if (!rc && !mm_matches(slot, lease, mm))
		rc = -ESTALE;
	if (!rc && !x86_fki_linux_mm_current(mm))
		rc = -EXDEV;
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

/*
 * Only a future in-tree arch transition may commit under interval_lock,
 * after entry_allowed_locked. There is no runtime selector or callback.
 */
static __maybe_unused void commit_entry_locked(struct fki_slot *i, u64 *seq)
{
	i->phase = INTERVAL_ENTRY;
	*seq = ++i->sequence;
}

int fki_interval_prepare_entry(struct fki_interval *handle, u64 gen, u64 *seq)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc;

	if (!seq)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	rc = entry_allowed_locked(i, gen);
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc ? rc : -EOPNOTSUPP;
}

/*
 * Private tail for an arch-authenticated return, after complete restoration
 * of Linux task and CPU state, before releasing the migration pin protecting
 * the landing on the owner CPU. No production caller establishes that condition. A counter, timer, interrupted instruction or response
 * from another task must never call this function on behalf of the owner.
 */
static __maybe_unused int fki_interval_return_to_host(struct fki_interval *handle,
						     u64 gen, u64 seq, bool hostcall)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc;

	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	rc = owner_locked(i, gen, true);
	if (!rc && (!seq || seq != i->sequence || i->phase != INTERVAL_ENTRY))
		rc = -ESTALE;
	if (!rc) {
		i->phase = hostcall && !i->revoked ? INTERVAL_SERVICE_READY : INTERVAL_RETURNED;
		if (hostcall && i->revoked)
			rc = -ECANCELED;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
/* Called under interval_lock. Completion belongs to the binding rather
 * than to the worker or view, so a notifier can wait across lease release.
 */
static void withdraw_view_locked(struct fki_slot *i)
{
	if (!i->view || !i->revoked || i->phase == INTERVAL_ENTRY || i->entry_cpu ||
	    i->flushed_sequence != i->sequence ||
	    !pair_drained(i))
		return;
	fki_view_mark_published(i->view, false);
	if (i->user_view)
		fki_view_mark_published(i->user_view, false);
	i->view = NULL;
	i->user_view = NULL;
	i->view_cpu = NULL;
	complete_all(i->withdrawn);
	i->withdrawn = NULL;
}

/*
 * Match Linux's effective feature policy to this CPU. INVPCID is an
 * instruction, not a CR4 mode. Linux native_flush_tlb_global() may use
 * INVPCID type 2 with either value of PCIDE, or the normal PGE path.
 * Like setup_pcid(), never rely on a PCID flush without PGE.
 */
static bool interval_tlb_ready(void)
{
	const unsigned long mask = X86_CR4_PGE | X86_CR4_PCIDE;
	unsigned long cr4 = __read_cr4();
	bool pcid = cpu_feature_enabled(X86_FEATURE_PCID);
	bool pge = cpu_feature_enabled(X86_FEATURE_PGE);

	if (((cr4 ^ cr4_read_shadow()) & mask) ||
	    !!(cr4 & X86_CR4_PCIDE) != pcid || !!(cr4 & X86_CR4_PGE) != pge)
		return false;
	if (pcid && (!pge || !this_cpu_has(X86_FEATURE_PCID)))
		return false;
	return !cpu_feature_enabled(X86_FEATURE_INVPCID) ||
	       this_cpu_has(X86_FEATURE_INVPCID);
}

/*
 * NMI delivery and the hostcall-vector ISR check both use Linux's installed
 * APIC driver. Check the enabled mode, including AP CPUs, before entering.
 * Neither this check nor a recall changes APIC mode or the NMI policy.
 */
static bool interval_apic_ready(void)
{
	u64 base;

	if (!apic->read || !this_cpu_has(X86_FEATURE_APIC) ||
	    rdmsrq_safe(MSR_IA32_APICBASE, &base) || !(base & MSR_IA32_APICBASE_ENABLE))
		return false;
	if (!!(base & X2APIC_ENABLE) != !!x2apic_mode)
		return false;
	return !x2apic_mode || (x2apic_supported() && this_cpu_has(X86_FEATURE_X2APIC));
}

/*
 * Built-in provider initialization and each slice use a single CPU sample.
 * This neither admits DIRECT nor promotes the P0.1 recall evidence to
 * PCID, x2APIC or a physical platform. The provider must remain usable
 * for staging while first-start qualification is held.
 */
bool fki_interval_provider_ready(void)
{
	bool ready;

	preempt_disable();
	ready = IS_ENABLED(CONFIG_XNULINUX_FKI) && READ_ONCE(hotplug_ready) &&
		cpu_feature_enabled(X86_FEATURE_PTI) &&
		(boot_cpu_has(X86_FEATURE_RDTSCP) || boot_cpu_has(X86_FEATURE_RDPID)) &&
		!cpu_feature_enabled(X86_FEATURE_IBT) &&
		(read_cr0() & X86_CR0_WP) && (__supported_pte_mask & _PAGE_NX) &&
		fki_cpu_host_supported() && interval_tlb_ready() && interval_apic_ready();
	preempt_enable();
	return ready;
}

/*
 * The only production path that commits an entry and returns to the host.
 * Commit and landing both happen under interval_lock with interrupts off on
 * the reserved CPU; the foreign slice runs between them without the lock.
 */
int fki_interval_run(struct fki_interval *handle, u64 gen, struct fki_cpu *c, u64 *seq)
{
	struct fki_slot *i;
	struct fki_view *entered = NULL;
	unsigned long host_cr3 = 0, flags;
	bool irqoff;
	int rc, kind = -1;
	/* Private BSP receipt. Only negative returns end an interval run.
	 * A rejected entry never acquired a sequence or a new event frame. */
	struct {
		u64 seq, reason, vector, error, rip, rsp, rflags, cr2, cs, ss;
		bool pending, inject, user;
		int slice, delivery;
		bool captured, event, attempted, restored, landed, mm_veto, cr3_match, dynamic;
	} obs = {};
	struct fki_debugger_snapshot debugger;
	bool have_debugger = false;
	const char *stage = "precommit";

	if (!c || !seq)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	preempt_disable();
	/* Check local control state on the CPU that will enter. Leave the
	 * independent architecture selftests on their original host check.
	 */
	if (!(IS_ENABLED(CONFIG_XNULINUX_FKI) ?
	      fki_interval_provider_ready() : fki_cpu_host_supported())) {
		preempt_enable();
		return -EOPNOTSUPP;
	}
	local_irq_save(flags);
	raw_spin_lock(&interval_lock);
	i = slot_locked(handle);
	rc = entry_allowed_locked(i, gen);
	if (!rc && c->cpu != i->cpu)
		rc = -EXDEV;
	/* Recheck both effective and persistent affinity under the actual
	 * entry migration pin, including after every sleeping service. */
	if (!rc && i->view &&
	    (!is_percpu_thread() || !cpu_active(i->cpu) ||
	     !cpumask_equal(&current->cpus_mask, cpumask_of(i->cpu)) ||
	     !cpumask_test_cpu(i->cpu, current->cpus_ptr)))
		rc = -EXDEV;
	/* Only a newly prepared hardware gate can enter with IF clear.
	 * A masked hostcall or an NMI in masked XNU code has no such
	 * authority. A vetoed commit has not yet consumed its gate. */
	if (!rc && c->handler_pending && (!i->view || c->user_mode ||
	    c->foreign_cr3 != c->kernel_cr3 || (c->regs.rflags & X86_EFLAGS_IF) ||
	    c->regs.cs != FKI_FOREIGN_CS || !c->user_abi ||
	    (c->regs.rip != c->user_abi->ks_dispatch_user && c->regs.rip != c->pf_entry &&
	     c->regs.rip != c->gp_entry && c->regs.rip != c->ud_entry &&
	     c->regs.rip != c->bp_entry)))
		rc = -EPROTO;
	if (!rc && !c->handler_pending && !(c->regs.rflags & X86_EFLAGS_IF))
		rc = -EOPNOTSUPP;
	/*
	 * Only a published Linux-owned execution root, paired with this block,
	 * may be loaded. The loan's task MM (with Linux's kernel half) never is.
	 * Record the CPU before the first load so retirement can find it.
	 */
	if (!rc) {
		if (i->view && i->view_cpu == c && entry_view(i, c)) {
			struct fki_view *member = entry_view(i, c);

			/* A new commit must not overwrite an unpaid CPU bit. A
			 * replacement consumes the old pair but retains its receipt. */
			if (i->entry_cpu || i->flushed_sequence != i->sequence ||
			    !pair_drained(i)) {
				rc = -EBUSY;
			} else if (!x86_fki_linux_mm_current(i->task_mm) || !interval_root_valid(member) ||
				   (c->user_mode && !fki_cpu_user_entry_safe())) {
				rc = -EXDEV;
			} else {
				host_cr3 = __read_cr3();
				entered = member;
			}
		}
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
		else if (!i->view && i->test_cpu == c && i->test_view &&
			 c->foreign_cr3 == fki_view_cr3(i->test_view)) {
			if (!fki_view_drained(i->test_view) || i->entry_cpu ||
			    i->flushed_sequence != i->sequence) {
				rc = -EBUSY;
			} else {
				host_cr3 = __read_cr3();
				entered = i->test_view;
			}
		}
#endif
		else
			rc = -EOPNOTSUPP;
		if (entered) {
			c->inject_delivered = 0;
			c->inject_rsp = 0;
			if (!c->handler_pending)
				c->user_injected = false;
		}
		if (entered && !fki_cpu_xstate_ready(c)) {
			rc = -EOPNOTSUPP;
		} else if (entered && c->handler_pending) {
			if (c->inject_rip && (!c->user_injected ||
			    c->inject_rip != c->irq_vector_entry || !c->user_window))
				rc = -EPROTO;
		} else if (entered && c->inject_rip && c->user_mode) {
			/* An IRQ owed to XNU at CPL3 enters through the user ABI
			 * with XNU's own vector number. Same lock and pair. */
			if (entered != i->user_view || c->inject_rip != c->irq_vector_entry ||
			    fki_cpu_user_deliver(c, i->view, LOCAL_TIMER_VECTOR, 0, true, false)) {
				stage = "precommit-user-irq";
				rc = -EFAULT;
			} else {
				entered = i->view;
				c->user_injected = true;
			}
		} else if (entered && c->inject_rip && c->user_window) {
			/* XNU has not reached its kernel stack: no frame. */
			rc = -EBUSY;
		} else if (entered && c->inject_rip &&
			   (entered != i->view ||
			    !(c->inject_rsp = fki_view_prepare_irq_frame(entered, c)))) {
			/* Same lock, view, lease and owner as the commit below. No
			 * unchecked or partial frame becomes a delivery; the saved
			 * context keeps IF for the existing admission rules. */
			c->inject_rsp = 0;
			stage = "precommit-kernel-irq";
			rc = -EFAULT;
		}
		/* A prepared CPL3 IRQ also owes a real commit. */
		if (entered && !rc) {
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
			if (!i->view)
				c->test_return_cr3 = 0;
#endif
			i->entry_cpu = c;
			WRITE_ONCE(c->recall, FKI_RECALL_PREP);
#if defined(CONFIG_X86_FKI_XROOT_SELFTEST) || defined(CONFIG_X86_FKI_ENTRY_SELFTEST)
			c->test_posted_seq = 0;
#endif
			i->flushed_sequence = 0;
			/* Joint obligation: both members owe a flush on this CPU. */
			fki_view_note_cpu(i->view ? i->view : entered, i->cpu);
			if (i->user_view)
				fki_view_note_cpu(i->user_view, i->cpu);
			commit_entry_locked(i, seq);
		}
	}
	raw_spin_unlock(&interval_lock);
	if (rc)
		goto out;

	kind = fki_cpu_slice(c);
	irqoff = irqs_disabled();
	if (unlikely(!irqoff))
		local_irq_disable();

	if (IS_ENABLED(CONFIG_DEBUG_ENTRY)) {
		obs.seq = *seq;
		obs.pending = c->handler_pending;
		obs.inject = !!c->inject_rip;
		obs.user = c->user_mode;
		obs.captured = true;
		obs.reason = c->reason;
		obs.event = c->reason == FKI_EXIT_EVENT;
		obs.vector = obs.event ? c->regs.vector & 0xff : 0;
		obs.error = obs.event ? c->regs.error : 0;
		obs.rip = c->regs.rip;
		obs.rsp = c->regs.rsp;
		obs.rflags = c->regs.rflags;
		obs.cs = c->regs.cs;
		obs.ss = c->regs.ss;
		/* CR2 is meaningful only for an actual page-fault event. */
		obs.cr2 = obs.event && obs.vector == X86_TRAP_PF ? c->foreign_cr2 : 0;
		obs.slice = kind;
		obs.cr3_match = obs.event && c->cr3_at_exit == c->foreign_cr3;
		obs.dynamic = c->dynamic_start != 0;
		stage = "slot";
	}

	/* On the same reserved CPU after restoring Linux task and MM state.
	 * ENTRY excludes withdrawal until the local receipt is recorded.
	 */
	raw_spin_lock(&interval_lock);
	i = slot_locked(handle);
	if (WARN_ON_ONCE(!i || i->generation != gen || i->sequence != *seq ||
			 i->phase != INTERVAL_ENTRY || i->entry_cpu != c ||
			 i->owner != current || i->cpu != raw_smp_processor_id() ||
			 READ_ONCE(c->recall) != FKI_RECALL_CLOSED)) {
		rc = -ESTALE;
		goto unlock_landing;
	}
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	/* The unleased test thread may be in lazy TLB mode. A genuine
	 * Linux IRQ can switch it to init_mm during event dispatch.
	 * Compare the root on the actual return, before that dispatch.
	 * The leased worker still checks the live task MM below.
	 */
	if (WARN_ON_ONCE(!i->view && (i->test_view != entered || i->test_cpu != c ||
			 host_cr3 != c->linux_cr3 || host_cr3 != c->test_return_cr3))) {
		i->revoked = true;
		rc = -EFAULT;
		goto unlock_landing;
	}
#endif
	stage = "restore";
	/* A revoke vetoes a response, never the restoration checks. Check
	 * the hardware root and Linux's active translation policy even for
	 * an owner returning from a remote recall. An MM notifier may already
	 * have changed tlb_gen, so reserve that test for actual resumption.
	 * Linux can update unrelated CR4 bits in its interrupt handlers.
	 */
	if (WARN_ON_ONCE(!irqoff || (i->view &&
			 ((i->view != entered && i->user_view != entered) || i->view_cpu != c ||
			  host_cr3 != c->linux_cr3 || host_cr3 != __read_cr3() ||
			  current->mm != i->task_mm || current->active_mm != i->task_mm ||
			  this_cpu_read(cpu_tlbstate.loaded_mm) != i->task_mm ||
			  !interval_tlb_ready())))) {
		i->revoked = true;
		rc = -EFAULT;
		goto unlock_landing;
	}
	obs.restored = true;
	stage = "tlb";
	/* Local Linux flush covers every alias and paging-structure cache,
	 * including PCID zero and both PTI tags. Check the PGE fallback too.
	 * On a lost receipt leave ENTRY and the CPU block pinned. No timeout,
	 * stop or retry can convert a missing acknowledgement into a drain.
	 */
	if (i->view && entered != i->view && entered != i->user_view)
		entered = NULL;
	/* Land every member that was noted at commit; both receipts or none. */
	{
		bool landed = entered && fki_view_land(i->view ? i->view : entered);

		if (i->user_view)
			landed = fki_view_land(i->user_view) && landed;
		if (WARN_ON_ONCE(!landed ||
				 (i->view && (host_cr3 != __read_cr3() || !interval_tlb_ready())))) {
			if (i->view)
				fki_view_note_cpu(i->view, i->cpu);
			if (i->user_view)
				fki_view_note_cpu(i->user_view, i->cpu);
			if (!i->view && entered)
				fki_view_note_cpu(entered, i->cpu);
			i->revoked = true;
			rc = -EFAULT;
			goto unlock_landing;
		}
	}
	obs.landed = true;
	stage = "classify";
	if (i->view && !i->revoked && !x86_fki_linux_mm_current(i->task_mm)) {
		obs.mm_veto = true;
		stage = "mm";
		kind = FKI_SLICE_FAULT;
	}
	/* Visible under interval_lock only after Linux restored this MM
	 * and all users of the old view discharged their obligations. */
	/* A CPL3 exception enters XNU at the next commit, through the
	 * kernel member. Failure to build that entry is terminal. */
	if (c->reason != FKI_EXIT_ABANDONED)
		c->handler_pending = false;
	if (kind == FKI_SLICE_USER || kind == FKI_SLICE_SYSCALL ||
	    kind == FKI_SLICE_KERNEL) {
		int delivery = -ECANCELED;

		stage = "delivery";
		if (!i->revoked && i->view && !c->inject_rip) {
			obs.attempted = true;
			if (kind == FKI_SLICE_KERNEL)
				delivery = fki_cpu_kernel_deliver(c, i->view);
			else
				delivery = fki_cpu_user_deliver(c, i->view,
					c->regs.vector & 0xff, c->regs.error, false,
					kind == FKI_SLICE_SYSCALL);
		}
		if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && obs.attempted && delivery &&
		    kind == FKI_SLICE_KERNEL && obs.vector == X86_TRAP_BP) {
			debugger = (struct fki_debugger_snapshot){};
			fki_cpu_debugger_snapshot(c, i->view, &debugger);
			have_debugger = debugger.matched;
		}
		obs.delivery = delivery;
		kind = delivery ? FKI_SLICE_FAULT : FKI_SLICE_ASYNC;
	}
	/* TLB acknowledgement is distinct from permission to resume.
	 * Even a vetoed, fully restored owner owes a verifiable receipt. */
	i->flushed_sequence = *seq;
	i->entry_cpu = NULL;
	if (kind == FKI_SLICE_FAULT) {
		i->revoked = true;
		i->phase = INTERVAL_RETURNED;
		rc = -EFAULT;
	} else if (i->revoked || (!(c->regs.rflags & X86_EFLAGS_IF) &&
		   !(kind == FKI_SLICE_ASYNC && c->handler_pending))) {
		/* A masked landing cannot grant a resumable hostcall receipt. */
		rc = i->revoked ? -ECANCELED : -EOPNOTSUPP;
		i->revoked = true;
		i->phase = INTERVAL_RETURNED;
	} else if (kind == FKI_SLICE_HOSTCALL) {
		i->phase = INTERVAL_SERVICE_READY;
		rc = FKI_SLICE_HOSTCALL;
	} else {
		i->phase = INTERVAL_READY;
		rc = 0;
	}
	/* Publish delivery only after restore, local flush and the revoke/IF
	 * decision. An abandoned entry carries no delivery receipt. */
	c->inject_delivered = rc >= 0 && (c->inject_rsp || c->user_injected) &&
			      c->reason == FKI_EXIT_EVENT;
	if (c->reason != FKI_EXIT_ABANDONED)
		c->user_injected = false;
	withdraw_view_locked(i);
unlock_landing:
	c->inject_rsp = 0;
	raw_spin_unlock(&interval_lock);
out:
	local_irq_restore(flags);
	preempt_enable();
	/* No logging in the switch, under interval_lock or on a valid exit.
	 * The BSP caller terminates on the first negative return per grant. */
	if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && rc < 0) {
		if (!obs.captured)
			pr_info("fki: first failure epoch=%llu committed=0 stage=%s rc=%d\n",
				gen, stage, rc);
		else
			pr_info("fki: first failure epoch=%llu committed=1 seq=%llu stage=%s rc=%d class=%d final=%d reason=%llu event=%u vector=%llu err=%#llx rip=%#llx rsp=%#llx flags=%#llx cs=%#llx ss=%#llx cr2=%#llx cr3_match=%u dynamic=%u pending=%u inject=%u user=%u restored=%u landed=%u mm_veto=%u delivery_attempt=%u delivery_rc=%d\n",
				gen, obs.seq, stage, rc, obs.slice, kind, obs.reason, obs.event,
				obs.vector, obs.error, obs.rip, obs.rsp, obs.rflags, obs.cs, obs.ss,
				obs.cr2, obs.cr3_match, obs.dynamic, obs.pending, obs.inject, obs.user,
				obs.restored, obs.landed, obs.mm_veto, obs.attempted, obs.delivery);
		if (have_debugger) {
			pr_info("fki: XNU debugger state seq=%llu state_ok=%u stack_ok=%u op=%u depth=%u message=%#lx format=%#lx args=%#lx data=%#lx caller=%#lx immediate=%#lx frame_caller=%#lx\n",
				obs.seq, debugger.state_ok, debugger.stack_ok, debugger.op,
				debugger.depth, debugger.message, debugger.format, debugger.args,
				debugger.data, debugger.caller, debugger.immediate, debugger.frame_caller);
			if (debugger.count)
				pr_info("fki: XNU debugger args seq=%llu count=%u values=%#lx,%#lx,%#lx,%#lx,%#lx,%#lx\n",
					obs.seq, debugger.count, debugger.values[0], debugger.values[1],
					debugger.values[2], debugger.values[3], debugger.values[4],
					debugger.values[5]);
		}
	}
	return rc;
}
#endif

/* The real byte service can sleep and migrate with its Linux task. Check the
 * origin receipt against the interval, but use this CPU's published Linux MM.
 * MM invalidation and completion serialize their veto with this same lock.
 */
int fki_interval_check_service(struct fki_task_mm *task, u64 epoch,
			       u64 map_generation, u64 sequence)
{
	unsigned long flags;
	struct fki_slot *slot;
	int rc;

	if (!task)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(&task->interval);
	rc = owner_locked(slot, epoch, false);
	if (!rc && (task->epoch != epoch || !sequence || slot->sequence != sequence))
		rc = -ESTALE;
	if (!rc && slot->revoked)
		rc = -ECANCELED;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	if (!rc && slot->view && slot->flushed_sequence != sequence)
		rc = -ESTALE;
#endif
	if (!rc && slot->phase != INTERVAL_SERVICE_READY && slot->phase != INTERVAL_SERVICING)
		rc = -EBUSY;
	if (!rc && (!map_generation || map_generation != slot->map_generation ||
		    !mm_matches(slot, &task->lease, task->root)))
		rc = -ESTALE;
	if (!rc && !x86_fki_linux_mm_current(slot->task_mm))
		rc = -EXDEV;
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

int fki_interval_begin_hostcall(struct fki_interval *handle, u64 gen, u64 seq)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc;

	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	/* The arch receipt already fixes the origin CPU; ordinary I/O follows its task. */
	rc = owner_locked(i, gen, false);
	if (!rc && (!seq || seq != i->sequence))
		rc = -ESTALE;
	if (!rc && i->revoked)
		rc = -ECANCELED;
	if (!rc && i->phase != INTERVAL_SERVICE_READY)
		rc = -EBUSY;
	if (!rc)
		i->phase = INTERVAL_SERVICING;
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

/* A sleeping Linux service may finish on a different CPU. The owning task
 * can settle its references there. A new entry still requires the original CPU.
 */
int fki_interval_complete_hostcall(struct fki_interval *handle, u64 gen, u64 seq)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc;

	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	rc = owner_locked(i, gen, false);
	if (!rc && (!seq || seq != i->sequence || i->phase != INTERVAL_SERVICING))
		rc = -ESTALE;
	if (!rc) {
		i->phase = i->revoked ? INTERVAL_RETURNED : INTERVAL_READY;
		if (i->revoked)
			rc = -ECANCELED;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
/*
 * XNUURET1 inside a claimed hostcall (SERVICING). Reads the saved state
 * through the published kernel member and arms the next entry in the user
 * member. The service sequence, flush receipt and drained pair are the
 * same conditions as a map replacement.
 */
/* XNUPAGE1 accepts no page-table assertion as an allocation. Verify
 * the exact post-INT site in the pinned image and the live grant. */
int fki_interval_page(struct fki_interval *handle, u64 epoch, u64 generation,
		      u64 sequence, struct fki_cpu *c)
{
	struct fki_slot *i;
	unsigned long flags;
	u64 pa, op;
	u8 *state;
	int rc;

	if (!c || !handle || !generation || !sequence || !linux_worker())
		return -EINVAL;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	rc = owner_locked(i, epoch, true);
	if (rc)
		goto out;
	pa = c->regs.rdi;
	op = c->regs.rsi;
	rc = -ESTALE;
	if (i->revoked || i->phase != INTERVAL_SERVICING || i->entry_cpu ||
	    i->view_cpu != c || !i->view || i->sequence != sequence ||
	    i->flushed_sequence != sequence || i->map_generation != generation ||
	    c->owned_generation != generation || c->regs.rdx != generation ||
	    !pair_drained(i) || !entry_view(i, c) || c->user_mode ||
	    !x86_fki_linux_mm_current(i->task_mm))
		goto out;
	rc = -EACCES;
	if (!c->owned || !c->dynamic_start || c->regs.cs != FKI_FOREIGN_CS ||
	    op > 3 || c->regs.rip != (op == 3 ? c->high_receipt : c->page_receipt) ||
	    (pa & ~PAGE_MASK) || pa < c->dynamic_start || pa < c->irq_loan_pa ||
	    pa - c->irq_loan_pa >= c->irq_loan_bytes)
		goto out;
	state = c->owned + PHYS_PFN(pa - c->irq_loan_pa);
	/* A release of never-grabbed startup memory grants no rights.
	 * CPM can return an already acquired, evacuated page. Neither
	 * branch can recycle live user bytes or page tables. */
	rc = -EBUSY;
	if (fki_view_role_busy(i->view, pa) || fki_view_role_busy(i->user_view, pa) ||
	    *state == FKI_VM_HIGH_TABLE || (*state && (op == 1 || op == 3)))
		goto out;
	*state = op == 3 ? FKI_VM_HIGH_TABLE : op ? FKI_VM_ALLOCATED : 0;
	rc = 0;
out:
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

int fki_interval_user_return(struct fki_interval *handle, u64 epoch, u64 sequence,
			     struct fki_cpu *c, unsigned long state_va)
{
	struct fki_slot *slot;
	unsigned long flags;
	int rc;

	if (!c || !sequence)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	if (!fki_cpu_user_entry_safe()) {
		raw_spin_unlock_irqrestore(&interval_lock, flags);
		return -EOPNOTSUPP;
	}
	slot = slot_locked(handle);
	rc = owner_locked(slot, epoch, true);
	if (!rc && slot->revoked)
		rc = -ECANCELED;
	if (!rc && (slot->sequence != sequence || slot->flushed_sequence != sequence ||
		    slot->view_cpu != c || c->cpu != slot->cpu))
		rc = -ESTALE;
	if (!rc && (slot->phase != INTERVAL_SERVICING || slot->entry_cpu ||
		    !slot->view || !slot->user_view || !pair_drained(slot) ||
		    !fki_view_published(slot->user_view) || !entry_view(slot, c)))
		rc = -EBUSY;
	if (!rc && !x86_fki_linux_mm_current(slot->task_mm))
		rc = -EXDEV;
	if (!rc)
		rc = fki_cpu_user_load(c, slot->view, state_va);
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}
#endif

#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY)
/* Both the worker and the grant survive until flush_work. Serialize
 * each bounded RAM copy against revoke. No device, userspace, allocation
 * or wait is reached with this lock (or a staging alias) held. */
int fki_interval_stage_io(struct fki_task_mm *task, u64 epoch, u64 generation, u64 sequence,
			  unsigned long pa, void *stage, void *bounce, bool output,
			  size_t offset, size_t length, size_t result_offset)
{
	struct fki_slot *slot;
	unsigned long flags;
	int rc;

	if (!task || !stage || !bounce || !sequence || !generation || !linux_worker() ||
	    offset > FKI_ABI9_SLOT_SIZE || length > FKI_ABI9_SLOT_SIZE - offset ||
	    (output && (offset < 64 || (result_offset != 16 && result_offset != 32))))
		return -EINVAL;
	if (!fki_bsp_copy_begin())
		return -ESHUTDOWN;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(&task->interval);
	rc = owner_locked(slot, epoch, true);
	if (!rc && (task->epoch != epoch || slot->map_generation != generation ||
		    slot->sequence != sequence || slot->flushed_sequence != sequence ||
		    !mm_matches(slot, &task->lease, task->root)))
		rc = -ESTALE;
	if (!rc && (slot->revoked || !slot->view))
		rc = -ECANCELED;
	if (!rc && (slot->phase != (output ? INTERVAL_READY : INTERVAL_SERVICE_READY) ||
		    slot->entry_cpu || !fki_view_published(slot->view) || !slot->view_cpu ||
		    slot->view_cpu->foreign_cr3 != fki_view_cr3(slot->view) ||
		    !fki_view_drained(slot->view) ||
		    (output ? (slot->staged_sequence != sequence || slot->copied_sequence == sequence) :
		     slot->staged_sequence == sequence) || !virt_addr_valid(stage) || __pa(stage) != pa ||
		    !x86_fki_linux_mm_current(task->root) ||
		    !fki_view_service_pages(slot->view, pa, FKI_ABI9_SLOT_SIZE)))
		rc = -EACCES;
	if (!rc) {
		if (output) {
			slot->copied_sequence = sequence;
			if (length)
				memcpy((u8 *)stage + offset, (u8 *)bounce + offset, length);
			memcpy((u8 *)stage + result_offset, (u8 *)bounce + result_offset, sizeof(s64));
		} else {
			slot->staged_sequence = sequence;
			memcpy(bounce, stage, FKI_ABI9_SLOT_SIZE);
		}
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	fki_bsp_copy_end();
	return rc;
}
#endif

static void revoke_locked(struct fki_slot *i)
{
#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
	/* Sample before the kick, under the same lock as commit and landing. */
	if (i->view && i->phase == INTERVAL_ENTRY) {
		fki_view_test_note_active_revoke(i->view);
		if (i->user_view)
			fki_view_test_note_active_revoke(i->user_view);
	}
#endif
	i->revoked = true;
	if (i->phase == INTERVAL_READY || i->phase == INTERVAL_SERVICE_READY)
		i->phase = INTERVAL_RETURNED;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	withdraw_view_locked(i);
#endif
}

static void kick_locked(struct fki_slot *i)
{
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	if (i->phase == INTERVAL_ENTRY) {
		struct fki_cpu *c = i->entry_cpu;

		if (WARN_ON_ONCE(!c || i->cpu == raw_smp_processor_id()))
			return;
		/*
		 * One atomic decision: cancel PREP or close ARMED
		 * and issue its NMI. Do not re-sample admission policy
		 * here and strand a committed, IRQ-masked owner.
		 * A late edge can land in Linux, where native NMI
		 * dispatch and its configured policy still apply.
		 */
		if (xchg(&c->recall, (u64)FKI_RECALL_CLOSED) == FKI_RECALL_ARMED) {
#if defined(CONFIG_X86_FKI_XROOT_SELFTEST) || defined(CONFIG_X86_FKI_ENTRY_SELFTEST)
			c->test_posted_seq = i->sequence;
#endif
			__apic_send_IPI(i->cpu, NMI_VECTOR);
		}
	}
#endif
}

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
/* A slow service is not a wedged CPU. Sample just a committed loan,
 * under the same lock as landing. Compare the handle by address only:
 * the worker may still be initializing or already closing the MM.
 * 0 idle, 1 new entry, 2 unchanged, -ETIMEDOUT recall requested. */
int fki_interval_watch_entry(struct fki_interval *handle, unsigned int cpu,
			     u64 *epoch, u64 *sequence, bool expire)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc = 0;

	if (!handle || !epoch || !sequence || cpu >= nr_cpu_ids ||
	    !cpu_possible(cpu) || !in_task())
		return -EINVAL;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = &per_cpu(interval_slot, cpu);
	if (i->handle != handle || i->phase != INTERVAL_ENTRY || i->revoked ||
	    !i->view || !i->entry_cpu || i->cpu == raw_smp_processor_id()) {
		*epoch = *sequence = 0;
	} else if (i->generation != *epoch || i->sequence != *sequence) {
		*epoch = i->generation;
		*sequence = i->sequence;
		rc = 1;
	} else if (!expire) {
		rc = 2;
	} else {
		/* No new entry between the last comparison and the veto.
		 * The controller then cancels the grant outside this lock. */
		revoke_locked(i);
		kick_locked(i);
		rc = -ETIMEDOUT;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}
#endif

/* A successful request publishes a veto. It cannot assert architectural exit. */
int fki_interval_revoke(struct fki_interval *handle, u64 gen)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc = 0;

	if (!in_task())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	if (!i || !gen || i->phase == INTERVAL_FREE || i->generation != gen) {
		rc = -ESTALE;
	} else {
		revoke_locked(i);
		kick_locked(i);
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
#if defined(CONFIG_XNULINUX_FKI) && defined(CONFIG_X86_FKI_INTERVAL_ENTRY)
	/* Never acquire the byte transport lock under interval_lock. */
	if (!rc)
		fki_interval_rpc_stop(handle, gen);
#endif
	return rc;
}

/* A returned phase alone says nothing about outstanding translations.
 * In particular keep the task MM attached until actual view withdrawal.
 * All callers hold interval_lock. */
static bool interval_detached(const struct fki_slot *i)
{
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	if (i->entry_cpu || i->view || i->user_view || i->view_cpu || i->withdrawn)
		return false;
#endif
	return true;
}

/* Keep the CPU occupied during owner-side MM retirement. A remote revoke
 * or a timeout can never return success on behalf of an active interval.
 */
int fki_interval_drain_host(struct fki_interval *handle, u64 gen)
{
	struct fki_slot *i;
	unsigned long flags;
	int rc;

	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	rc = owner_locked(i, gen, false);
	if (!rc) {
		revoke_locked(i);
		if (i->phase != INTERVAL_RETURNED || !interval_detached(i))
			rc = -EBUSY;
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

/* Reject wrong identities before issuing a veto. Invalidate the slot's
 * borrowed pointers before MM drops the lease and its backing references.
 */
int fki_interval_retire_mm(struct fki_interval *handle, u64 epoch,
			   const struct xnufusion_mm_lease *lease, struct mm_struct *mm)
{
	struct fki_slot *slot;
	unsigned long flags;
	int rc;

	if (!lease || !mm)
		return -EINVAL;
	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	slot = slot_locked(handle);
	rc = owner_locked(slot, epoch, false);
	if (!rc && !mm_matches(slot, lease, mm))
		rc = -ESTALE;
	if (!rc) {
		revoke_locked(slot);
		if (slot->phase != INTERVAL_RETURNED || !interval_detached(slot)) {
			rc = -EBUSY;
		} else {
			slot->lease = NULL;
			slot->binding = NULL;
			slot->map_generation = 0;
			slot->task_mm = NULL;
		}
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	return rc;
}

int fki_interval_release(struct fki_interval *handle, u64 gen)
{
	struct task_struct *owner = NULL;
	struct fki_slot *i;
	unsigned long flags;
	int rc;

	if (!linux_worker())
		return -EPERM;
	raw_spin_lock_irqsave(&interval_lock, flags);
	i = slot_locked(handle);
	/* Reclamation of an already restored or unused reservation is task-owned. */
	rc = owner_locked(i, gen, false);
	if (!rc && (i->lease || !interval_detached(i) ||
		    (i->phase != INTERVAL_READY && i->phase != INTERVAL_RETURNED)))
		rc = -EBUSY;
	if (!rc) {
		owner = i->owner;
		handle->slot_cpu = nr_cpu_ids;
		*i = (struct fki_slot){};
	}
	raw_spin_unlock_irqrestore(&interval_lock, flags);
	if (owner)
		put_task_struct(owner);
	return rc;
}
