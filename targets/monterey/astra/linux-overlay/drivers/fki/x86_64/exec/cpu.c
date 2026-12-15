// SPDX-License-Identifier: GPL-2.0-only
/*
 * Foreign CPUs: one kernel thread per foreign CPU, bound to a Linux CPU; idle waits, kicks, one-shot timers, yields,
 * and the stop. (docs/architecture.md, sections 5 and 6)
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/hrtimer.h>
#include <linux/timer.h>
#include <linux/spinlock.h>
#include <linux/completion.h>
#include <linux/delay.h>
#include <linux/smp.h>
#include <linux/atomic.h>
#include <linux/rcupdate.h>
#include <linux/jiffies.h>
#include <linux/ktime.h>
#include <asm/tsc.h>
#include <asm/apic.h>
#include <asm/nmi.h>
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
#include <asm/xnufusion_mm.h>
#endif
#include "internal.h"
#include "arch/x86_64/world.h"

struct bh_cpu {
	struct task_struct *thread;	/* bh_kick reads it under rcu_read_lock; the stop clears it, then waits for RCU */
	struct completion done;
	struct bh_world_start st;
	bh_hostcall_fn fn;
	int linux_cpu;
	int running;
	int prepared;			/* thread created and bound, not woken: CPU_START only wakes it */
	u64 wake_ns;			/* ktime of the wake: the thread logs wake-to-run latency */
	int stop;
	int kicked;
	int polling;			/* in bh_idle's poll: a kick needs no interrupt (bh_kick) */
	int idling;			/* in bh_idle, polling or asleep: the watch does not count it as held in a host call */
	u64 poll_cycles;		/* bh_idle's adaptive poll window, TSC cycles (idle_poll_us) */
	struct hrtimer timer;
	void (*fire)(int cpu);
	long result;
	call_single_data_t kick_csd;	/* bh_kick's interrupt for a CPU that is running, not idle */
	atomic_t kick_inflight;		/* kick_csd is queued: it takes one sender at a time */
	atomic_t nmi_pending;		/* recall NMIs sent to it that nobody has claimed yet */
	/* how many of them (or diagnostic ones) found it in Linux (bh_cpu_nmi), and where. It only grows, for the module's
	 * life: each reader keeps the count it has reported (bh_cpu_report_nmi), so a restart never repeats an old one. */
	unsigned int nmi_seen;
	unsigned long nmi_ip, nmi_flags;
	atomic_t diag_pending;		/* the watch's diagnostic NMI sent to it, not claimed yet (0 or 1; expires a tick on) */
	atomic_t diag_forwarded;	/* diagnostic NMIs its handler claimed: each came in a host call that was only that */
};

static struct bh_cpu cpus[BH_MAX_CPUS];

/*
 * The recall. A foreign CPU that is in the foreign world and has made no host call for this long since
 * bh_cpu_stop_all asked it to stop is sent an NMI, the only interrupt that reaches a CPU running with interrupts off.
 * The NMI enters the foreign kernel's NMI handler, whose hosted path forwards it like any other vector (a host call);
 * the module's handler claims it (bh_cpu_claim_recall_nmi) and ends the run on that CPU, which returns to Linux.
 *
 * Only such a CPU: one that still makes host calls does not need one, because every host call after the stop ends its
 * run, and a CPU stuck in Linux has nothing for the NMI to do. Its host-call count (BHW_CALLS) is taken in the foreign
 * world before any switch, so a count that has not moved for a whole second, with the CPU in the foreign world, means
 * it makes none. (An NMI that lands in a host call anyway is held there and handed to Linux, world_asm.S, where
 * bh_cpu_nmi claims it.) 0: never send one, and wait for the thread as long as it takes (as before). The run-time
 * watch's diagnostic NMIs (wedge_nmis, below) are sent after the same test (bh_cpu_send_nmi), except that the watch
 * does not count as movement a host call that only forwarded one of its own NMIs; and never to a CPU still on the
 * host's boot IDT.
 */
static unsigned int recall_secs = 5;
module_param(recall_secs, uint, 0644);
MODULE_PARM_DESC(recall_secs, "seconds before recall of one unchanged BSP interval or a stalled stopping CPU (0: disable timed recall)");
/* Then wait as before: an NMI does nothing to a foreign kernel that is in its own NMI handler, or wedged in a way
 * that its NMI handler cannot get past (bh_tidt_other, a corrupt stack). */
#define BH_RECALL_NMIS		3
#define BH_RECALL_INTERVAL	2	/* seconds without a host call between them */
static bool nmi_registered;

/*
 * The run-time watch. A CPU that wedges in the foreign world while it runs, with interrupts off, is seen by nothing
 * else: the recall only looks once a stop has begun, and the RCU stall that follows says no more than that its Linux
 * CPU took no tick. So once a second every running CPU is judged as the recall judges a stopping one: in the foreign
 * world, with a host-call count that has not moved. After wedge_secs such seconds in a row it is reported (A), with
 * what every other running CPU did in the same second (M), and again when it makes host calls again (R). A CPU that
 * stays in Linux in one host call that long, and is not idle in bh_idle, is logged once (B).
 * The timer is pinned to Linux CPU 0: the foreign CPUs run on Linux CPUs 1 and up, and a timer on one of them would
 * stop with it. A stop (bh_cpu_stop_all) stops the watch first, so that it and the recall never look at a CPU at once.
 *
 * To learn where a reported CPU is, the watch also sends it up to wedge_nmis diagnostic NMIs, one a tick while it stays
 * wedged (N), under exactly the recall's guard (bh_cpu_send_nmi), and none while it is still on the host's boot IDT,
 * where an NMI would end its run (an early-boot wedge: logged once). The foreign kernel's NMI handler forwards each as a
 * host call; the handler claims it (bh_cpu_claim_diag_nmi), notes where the kernel was, and lets it go on. That host
 * call is the NMI's, not the kernel's, so it does not end the stretch. One that nobody claimed by the next tick is
 * given up (L): a later NMI is Linux's own (a backtrace request), never taken for it.
 */
static unsigned int wedge_secs = 3;
module_param(wedge_secs, uint, 0644);
MODULE_PARM_DESC(wedge_secs, "seconds a running foreign CPU may stay in the foreign world without a host call before the watch reports it (0: no watch)");
static unsigned int wedge_nmis = 3;
module_param(wedge_nmis, uint, 0644);
MODULE_PARM_DESC(wedge_nmis, "diagnostic NMIs the watch sends, one a second, to a CPU it reports, to learn where the foreign kernel is (0: none)");

/*
 * The placement boot.sh already gives the loader (linux_cpu=, ncpus=), repeated here so every AP's thread can be
 * created and bound at module load, before the guest starts any CPU: see bh_cpu_prepare. 0 ncpus: not told, and
 * threads are created at their CPU_START as before.
 */
static unsigned int bh_first_linux_cpu = (unsigned int)-1;
static unsigned int bh_ncpus_param;
module_param_named(linux_cpu, bh_first_linux_cpu, uint, 0444);
MODULE_PARM_DESC(linux_cpu, "Linux CPU of foreign CPU 0 (boot.sh passes the loader's linux_cpu)");
module_param_named(ncpus, bh_ncpus_param, uint, 0444);
MODULE_PARM_DESC(ncpus, "foreign CPUs this instance starts (boot.sh passes the loader's ncpus): their threads are prepared at load");

static u64 tsc_to_ns(u64 cycles)
{
	unsigned int khz = tsc_khz;	/* checked before CPU initialization */

	/* At 2 GHz or above every u64 cycle delta fits signed ktime_t. At
	 * lower rates, clamp before the division can exceed even u64. */
	if (unlikely(cycles > KTIME_MAX / NSEC_PER_MSEC) &&
	    khz < 2 * NSEC_PER_MSEC &&
	    cycles > mul_u64_u32_div(KTIME_MAX, khz, NSEC_PER_MSEC))
		return KTIME_MAX;
	return mul_u64_u32_div(cycles, NSEC_PER_MSEC, khz);
}

#if defined(CONFIG_X86_FKI_INTERVAL)
#ifndef MODULE
#include <linux/cpu.h>
#include <linux/sched/signal.h>
#include "../fki_x86_contig_bound.h"
#include "../fki_x86_exec_api.h"
#include "../fki.h"
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
#include <linux/efi.h>
#include <linux/string.h>
#include "../fki_x86_clock.h"
#include "../fki_internal.h"
#include <linux/slab.h>
#include <asm/fki_switch.h>
#include <asm/irq_vectors.h>
#include <asm/processor-flags.h>
#endif

struct bh_loan_work {
	/* Relocated XNU __intr_0xec (__HIB,__text) from loader metadata for
	 * this exact image and slide; 0 when absent (no IRQ delivery). */
	u64 timer_vector_entry, fault_vector_entry;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	/* XNULINUX 2026-12-12. Generated CPL3 ABI, valid only if bound. */
	struct fki_xnu_user_abi user_abi;
	bool user_abi_bound;
#endif
	u64 gp_vector_entry, ud_vector_entry, bp_vector_entry;
	u64 bsp_cpu_data, bsp_ktss64, bsp_scfstks;
	struct kthread_work work;
	struct completion returned;
	struct kthread_worker *worker;
	struct bh_cpu_loan *state;
	struct fki_region *ram0;
	struct fki_first_start start;
	u64 entry_kind;
	/* The controller owns its reservation until after the worker flush. */
	u64 control_epoch;
	unsigned int control_cpu, recall_limit;
	unsigned int cpu;
	u64 generation;
	int result;
};

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
#include "bsp_identity.h"
#endif

/* A failed destroy (including a live staging pin) keeps state->binding. */
static int bh_cpu_drain_bound(struct bh_loan_work *run, bool destroy)
{
	struct bh_cpu_loan *state = run->state;
	int rc;

	if (!state->binding || state->generation != run->generation)
		return -ESTALE;
	if (state->worker != run->worker)
		return -EPERM;
	rc = xnufusion_mm_revoke(state->binding, state->generation);
	if (rc)
		return rc;
	if (state->task.epoch) {
		rc = fki_task_mm_close(&state->task);
		if (rc)
			return rc;
	}
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	/* Keep the same epoch while a published or draining view might read
	 * the EFI page. On failure, retain worker ownership for a retry. */
	if (state->clock_bound) {
		rc = fki_clock_bsp_unbind(state->generation);
		if (rc)
			return rc;
		state->clock_bound = false;
	}
	/* Close has detached the published view and retired its CPU mappings. */
	fki_cpu_free(state->entry_cpu);
	state->entry_cpu = NULL;
#endif
	return destroy ? xnufusion_mm_destroy(&state->binding) : 0;
}

#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
/* Monterey master_ldt[0..LDTSZ_MIN), verified against the selected
 * __HIB,__desc. Only USER_CTHREAD is present. The admitted 64-bit path
 * uses GS base and does not rewrite it. No private task LDT or compat.
 * Linux owns the live tables, TR and the storage for this fixed copy. */
static const u64 monterey_kernel_ldt[3] = { [1] = 0x00cff2000000ffffULL };
static_assert(((XNU_ASSYM_USER64_CS >> 3) + 1) * sizeof(u64) == 0x30);
static const struct fki_foreign_layout monterey_bsp_layout = {
	.gdt = { 0, 0x00af9b000000ffffULL, 0x00cf93000000ffffULL,
		 [XNU_ASSYM_USER_DS >> 3] = 0x00cff3000000ffffULL,
		 [XNU_ASSYM_USER64_CS >> 3] = 0x00affb000000ffffULL },
	.nr_gdt = (XNU_ASSYM_USER64_CS >> 3) + 1,
	.ldt = monterey_kernel_ldt,
	.nr_ldt = ARRAY_SIZE(monterey_kernel_ldt),
};

/* xnu_boot_args.MemoryMap follows the 8-byte prefix and 1024-byte command
 * line in Monterey boot_args v2. prepare_first() already checked both pages
 * against this allocation. Other loans have no binding in this provider. */
static bool bh_bsp_single_loan(const struct bh_loan_work *run)
{
	const struct fki_first_start *s = &run->start;
	const u8 *args = (const u8 *)run->ram0->va + s->args_offset;
	struct {
		u32 pa, bytes, stride, version;
	} map;
	efi_memory_desc_t desc;

	memcpy(&map, args + 1032, sizeof(map));
	if (map.pa != s->grant_pa + s->args_offset + PAGE_SIZE ||
	    map.bytes != sizeof(desc) || map.stride != sizeof(desc) ||
	    map.version != EFI_MEMORY_DESCRIPTOR_VERSION)
		return false;
	memcpy(&desc, args + PAGE_SIZE, sizeof(desc));
	return desc.type == EFI_CONVENTIONAL_MEMORY && desc.phys_addr == s->grant_pa &&
	       desc.num_pages == (s->grant_bytes >> PAGE_SHIFT) &&
	       desc.attribute == EFI_MEMORY_WB && !desc.virt_addr;
}

/* The sole EFI descriptor is at the start of this RO/NX page. Its last
 * 64 bytes are reserved for Linux, outside boot_args.MemoryMapSize. The
 * direct-map staging alias is live until this synchronous job completes.
 * The generation comes from the lender, never from the serialized image. */
static_assert(sizeof(struct fki_bsp_clock) == 64);
static_assert(offsetof(struct fki_bsp_clock, generation) == 8);
static_assert(sizeof(efi_memory_desc_t) + sizeof(struct fki_bsp_clock) <= PAGE_SIZE);

static int bh_bsp_check_clock(const struct bh_loan_work *run,
			      const struct fki_bsp_clock *anchor, const void *slot)
{
	int rc = fki_clock_bsp_check(run->generation, run->cpu);

	if (rc)
		return rc;
	return memcmp(slot, anchor, sizeof(*anchor)) ? -ESTALE : 0;
}

/* Pin the real linker's late-data extent BEFORE the first instruction.
 * Walk only the staged prefix within this validated, single loan. The
 * checked entry must belong to this RX __TEXT. An argument supplied at
 * lockdown cannot change which PFNs are to be sealed. No new wire ABI. */
struct bh_late_extent {
	u64 first, limit;
	u64 stage_pa;
};

static int bh_monterey_late_range(const struct bh_loan_work *run, struct bh_late_extent *late)
{
	const struct fki_first_start *s = &run->start;
	const u8 *ram = run->ram0->va;
	const u64 high = 0xffffff8000000000ULL + s->grant_pa;
	struct {
		u32 magic, cpu, subtype, type, ncmds, size, flags, reserved;
	} h;
	struct {
		u32 cmd, size;
		char name[16];
		u64 va, bytes, fileoff, filesize;
		u32 maxprot, initprot, nsects, flags;
	} seg;
	struct {
		char section[16], segment[16];
		u64 addr, bytes;
		u32 offset, align, reloff, nreloc, flags, reserved[3];
	} sec;
	unsigned long offset;

	static_assert(sizeof(h) == 32 && sizeof(seg) == 72 && sizeof(sec) == 80);
	if (s->args_offset > s->grant_bytes || s->entry_offset >= s->args_offset ||
	    (s->args_offset & ~PAGE_MASK) || s->grant_pa >= BIT_ULL(32) ||
	    s->grant_bytes > BIT_ULL(32) - s->grant_pa)
		return -EINVAL;
	for (offset = 0; offset <= s->entry_offset; offset += PAGE_SIZE) {
		u64 pos = offset + sizeof(h), end;
		struct bh_late_extent found = {};
		bool text = false;
		u32 i;

		memcpy(&h, ram + offset, sizeof(h));
		if (h.magic != 0xfeedfacf || h.cpu != 0x01000007 || h.type != 2 ||
		    !(h.flags & BIT(21)) || h.size > s->args_offset - pos ||
		    h.ncmds > h.size / 8)
			continue;
		end = pos + h.size;
		/* A page which is not a staged header may also contain a
		 * Mach-O constant. Only the entry-bearing image is eligible. */
		for (i = 0; i < h.ncmds; ++i) {
			if (end - pos < 8)
				break;
			memcpy(&seg, ram + pos, 8);
			if (seg.size < 8 || seg.size > end - pos || (seg.size & 7))
				break;
			if (seg.cmd != 0x19) {
				pos += seg.size;
				continue;
			}
			if (seg.size < sizeof(seg))
				break;
			memcpy(&seg, ram + pos, sizeof(seg));
			if ((u64)seg.nsects * sizeof(sec) != seg.size - sizeof(seg) ||
			    seg.va < high || seg.va - high > s->args_offset ||
			    seg.bytes > s->args_offset - (seg.va - high))
				break;
			if (!strncmp(seg.name, "__TEXT", sizeof(seg.name))) {
				if (text || seg.fileoff || seg.va != high + offset ||
				    seg.initprot != 5 || seg.maxprot != 5 ||
				    seg.filesize > seg.bytes || end - offset > seg.filesize ||
				    s->entry_offset - offset >= seg.filesize || s->entry_offset < end)
					break;
				text = true;
			} else if (!strncmp(seg.name, "__DATA", sizeof(seg.name))) {
				u32 j;

				if (seg.initprot != 3 || seg.maxprot != 3)
					break;
				for (j = 0; j < seg.nsects; ++j) {
					memcpy(&sec, ram + pos + sizeof(seg) + j * sizeof(sec), sizeof(sec));
					if (strncmp(sec.section, "__l64_stage", sizeof(sec.section)))
						continue;
					/* The existing per-CPU area has 64 slots. Only the
					 * BSP's first 16 KiB is eligible in this profile. */
					if (found.stage_pa || strncmp(sec.segment, "__DATA", sizeof(sec.segment)) ||
					    (sec.addr & ~PAGE_MASK) || sec.addr < seg.va ||
					    sec.bytes != 64 * FKI_ABI9_SLOT_SIZE || sec.bytes > seg.bytes ||
					    sec.addr - seg.va > seg.bytes - sec.bytes || sec.flags ||
					    sec.nreloc || sec.align < PAGE_SHIFT || sec.align >= 32 ||
					    (sec.addr & (BIT_ULL(sec.align) - 1)) ||
					    seg.filesize > seg.bytes || seg.filesize < sec.bytes ||
					    sec.offset < seg.fileoff ||
					    sec.offset - seg.fileoff != sec.addr - seg.va ||
					    sec.offset - seg.fileoff > seg.filesize - sec.bytes)
						return -ENOEXEC;
					found.stage_pa = s->grant_pa + (sec.addr - high);
				}
			} else if (!strncmp(seg.name, "__XNU_LATE", sizeof(seg.name))) {
				static const char segment[16] = "__XNU_LATE";
				static const char names[][16] = {
					"__const", "__kalloc_type", "__kalloc_var"
				};
				/* Strides of Monterey's fixed and variable views. */
				static const unsigned int strides[] = { 0, 64, 80 };
				u64 used = 0;
				u32 j, seen = 0;

				if (found.limit || memcmp(seg.name, segment, sizeof(segment)) ||
				    (seg.nsects != 1 && seg.nsects != ARRAY_SIZE(names)) ||
				    !seg.bytes || ((seg.va | seg.bytes) & ~PAGE_MASK) ||
				    seg.initprot != 3 || seg.maxprot != 3 ||
				    seg.filesize != seg.bytes || seg.fileoff > U64_MAX - seg.filesize)
					break;
				for (j = 0; j < seg.nsects; j++) {
					unsigned int k;
					u64 start;

					memcpy(&sec, ram + pos + sizeof(seg) + j * sizeof(sec), sizeof(sec));
					for (k = 0; k < ARRAY_SIZE(names); k++)
						if (!memcmp(sec.section, names[k], sizeof(sec.section)))
							break;
					if (k == ARRAY_SIZE(names) || (seen & BIT(k)) ||
					    memcmp(sec.segment, segment, sizeof(segment)) ||
					    sec.flags || sec.reloff || sec.nreloc || sec.reserved[0] ||
					    sec.reserved[1] || sec.reserved[2] || !sec.bytes ||
					    sec.align > PAGE_SHIFT ||
					    (strides[k] && (sec.align < 3 || sec.bytes % strides[k])))
						break;
					start = ALIGN(used, BIT_ULL(sec.align));
					if (start > seg.bytes || sec.bytes > seg.bytes - start ||
					    sec.addr != seg.va + start || sec.offset != seg.fileoff + start)
						break;
					used = start + sec.bytes;
					seen |= BIT(k);
				}
				if (j != seg.nsects || seen != BIT(seg.nsects) - 1 ||
				    ALIGN(used, PAGE_SIZE) != seg.bytes)
					break;
				found.first = s->grant_pa + (seg.va - high);
				found.limit = found.first + seg.bytes;
			}
			pos += seg.size;
		}
		if (!text)
			continue;
		if (i != h.ncmds || pos != end || !found.limit || !found.stage_pa)
			return -ENOEXEC;
		*late = found;
		return 0;
	}
	return -ENOEXEC;
}

/* The original linux64_x86_call ABI 9 staging records, with addresses
 * represented as numeric physical offsets. Never dereference them.
 * Allocation precedes the receipt check. No XNU alias is passed into a
 * blocking operation. A veto after completion discards Linux's copy. */
struct bh_abi9_message {
	u64 req, len, reply, max;
	s64 result;
};

struct bh_abi9_frame {
	u64 buf, len;
	s64 result;
};

/* XNULINUX 2026-12-12. AFK ABI 9 CONSOLE_READ on the Linux worker. */
#define BH_CONSOLE_READ 993
static int bh_bsp_read_key(struct fki_task_mm *task, u64 seq, u64 generation,
			   u8 *byte, long *reply)
{
	unsigned long in, out;
	int rc, done;

	rc = fki_interval_check_service(task, task->epoch, generation, seq);
	if (!rc)
		rc = fki_interval_begin_hostcall(&task->interval, task->epoch, seq);
	if (rc)
		return rc;
	*reply = fki_chan_read(0, byte, 1);
	if (!*reply && (fki_chan_state(0, &in, &out) & FKI_CHAN_HUP) && !in)
		*reply = fki_chan_reopen(0);
	rc = fki_interval_check_service(task, task->epoch, generation, seq);
	done = fki_interval_complete_hostcall(&task->interval, task->epoch, seq);
	return rc ? rc : done;
}

static int bh_bsp_device(struct bh_loan_work *run, struct fki_cpu *cpu,
			 const struct bh_late_extent *layout, u64 sequence)
{
	struct fki_task_mm *task = &run->state->task;
	const u64 call = cpu->regs.rax, base = layout->stage_pa;
	const size_t room = FKI_ABI9_SLOT_SIZE - 64;
	u64 offset = base - run->start.grant_pa;
	size_t payload = 64, bytes = 0, result_at;
	u8 *copy;
	long reply = -EIO;
	int rc;

	static_assert(sizeof(struct bh_abi9_message) == 40);
	static_assert(sizeof(struct bh_abi9_frame) == 24);
	if (cpu->regs.rdi != base || cpu->regs.rsi || cpu->regs.rdx != run->generation ||
	    base < run->start.grant_pa || offset >= run->start.args_offset ||
	    FKI_ABI9_SLOT_SIZE > run->start.args_offset - offset)
		return -ESTALE;
	copy = kmalloc(FKI_ABI9_SLOT_SIZE, GFP_KERNEL);
	if (!copy)
		return -ENOMEM;
	rc = fki_interval_stage_io(task, task->epoch, run->generation, sequence, base,
				   (u8 *)run->ram0->va + offset, copy, false, 0, 0, 0);
	if (rc)
		goto out;
	rc = -EINVAL;
	if (call == 830) {
		struct bh_abi9_message *q = (void *)copy;

		if (q->req != base + 64 || q->len > room || q->max > room - q->len ||
		    q->reply != q->req + q->len)
			goto out;
		payload += q->len;
		rc = fki_bsp_rpc(task, task->epoch, run->generation, sequence,
				 copy + 64, q->len, copy + payload, q->max, &reply);
		if (rc)
			goto out;
		if (reply > (long)q->max) {
			rc = -EMSGSIZE;
			goto out;
		}
		q->result = reply;
		result_at = offsetof(struct bh_abi9_message, result);
		if (reply > 0)
			bytes = reply;
	} else if (call == BH_CONSOLE_READ) {
		struct bh_abi9_frame *q = (void *)copy;

		if (q->buf != base + 64 || q->len != 1)
			goto out;
		rc = bh_bsp_read_key(task, sequence, run->generation, copy + 64, &reply);
		if (rc)
			goto out;
		if (reply > 1) {
			rc = -EMSGSIZE;
			goto out;
		}
		q->result = reply;
		result_at = offsetof(struct bh_abi9_frame, result);
		bytes = reply == 1;
	} else {
		struct bh_abi9_frame *q = (void *)copy;
		bool send = call == 816;

		if ((!send && call != 817) || q->buf != base + 64 || q->len > room)
			goto out;
		rc = fki_bsp_net(task, task->epoch, run->generation, sequence,
				 send, copy + 64, q->len, &reply);
		if (rc)
			goto out;
		if (reply > (long)q->len || (send && reply > 0 && reply != (long)q->len)) {
			rc = -EMSGSIZE;
			goto out;
		}
		q->result = reply;
		result_at = offsetof(struct bh_abi9_frame, result);
		if (!send && reply > 0)
			bytes = reply;
	}
	rc = fki_interval_stage_io(task, task->epoch, run->generation, sequence, base,
				   (u8 *)run->ram0->va + offset, copy, true, payload, bytes, result_at);
out:
	kfree_sensitive(copy);
	return rc;
}

#include "bsp_deadline.h"

/* beringia/abi.h, BERINGIA_CALL_HALT, reason zero only. */
#define BH_BSP_HALT_CALL 3ULL
#define BH_BSP_CONSOLE_CALL 0x584e55434f4e3031ULL /* XNUCON01 */
#define BH_BSP_CALENDAR_CALL 0x584e555554433031ULL /* XNUUTC01 */

/* XNU console bytes on the worker's Linux stack. Before SEAL they are
 * early boot output: one kernel log line per CR/LF. After SEAL chan0 is the
 * session terminal: each byte goes there once, at once, and never into the
 * kernel log. A byte the channel does not take is lost and only counted, by
 * kind (0: ring full or the reader's stream over; -EPIPE: no reader;
 * -ESHUTDOWN: service stopped; other). The first loss of a generation is
 * reported at once; when the channel takes bytes again (reopen) and at the
 * end of the generation the counts are reported. No wait, no retry loop,
 * no session content in the log, no guest address.
 */
enum { BH_CON_FULL, BH_CON_PIPE, BH_CON_SHUTDOWN, BH_CON_OTHER, BH_CON_KINDS };

struct bh_bsp_console {
	bool channel;
	bool reported;
	unsigned long lost[BH_CON_KINDS];
	unsigned int used;
	char line[240];
};

static void bh_bsp_flush_line(struct bh_bsp_console *log)
{
	if (log->used) {
		fki_log(log->line, log->used);
		log->used = 0;
	}
}

static void bh_bsp_line(struct bh_bsp_console *log, u8 ch)
{
	if (ch == '\n' || ch == '\r') {
		bh_bsp_flush_line(log);
		return;
	}
	if ((ch < ' ' && ch != '\t') || ch == 0x7f) {
		static const char hex[] = "0123456789abcdef";

		if (sizeof(log->line) - log->used < 4)
			bh_bsp_flush_line(log);
		log->line[log->used++] = '\\';
		log->line[log->used++] = 'x';
		log->line[log->used++] = hex[ch >> 4];
		log->line[log->used++] = hex[ch & 15];
	} else {
		log->line[log->used++] = ch;
	}
	if (log->used == sizeof(log->line))
		bh_bsp_flush_line(log);
}

/* Counts since the last report; reset after reporting. */
static void bh_bsp_console_report(struct bh_bsp_console *log, const char *when)
{
	unsigned long *n = log->lost;
	unsigned long sum = n[BH_CON_FULL] + n[BH_CON_PIPE] + n[BH_CON_SHUTDOWN] + n[BH_CON_OTHER];

	if (!sum)
		return;
	pr_alert("fki: console: %lu terminal bytes lost %s (full %lu, no reader %lu, stopped %lu, other %lu)\n",
		 sum, when, n[BH_CON_FULL], n[BH_CON_PIPE], n[BH_CON_SHUTDOWN], n[BH_CON_OTHER]);
	memset(log->lost, 0, sizeof(log->lost));
}

static void bh_bsp_putc(struct bh_bsp_console *log, u8 ch)
{
	long rc;

	if (!log->channel) {
		bh_bsp_line(log, ch);
		return;
	}
	rc = fki_chan_write(0, &ch, 1);
	if (rc == 1) {
		bh_bsp_console_report(log, "before chan0 took bytes again");
		return;
	}
	log->lost[!rc ? BH_CON_FULL : rc == -EPIPE ? BH_CON_PIPE :
		  rc == -ESHUTDOWN ? BH_CON_SHUTDOWN : BH_CON_OTHER]++;
	if (!log->reported) {
		log->reported = true;
		pr_alert("fki: console: chan0 refused a terminal byte (rc %ld); lost bytes are counted, not logged\n", rc);
	}
}

/* End of a generation: the last early line and the remaining loss counts. */
static void bh_bsp_console_end(struct bh_bsp_console *log)
{
	bh_bsp_flush_line(log);
	bh_bsp_console_report(log, "at the end of the run");
}

/* Query the bound BSP clock from the worker's Linux task context. Keep
 * the paired RAW reading and Linux timekeeping structures host private.
 */
static int bh_bsp_calendar(u64 generation, u64 *ns)
{
	struct fki_x86_calendar_pair pair;
	int rc;

	rc = fki_clock_host_calendar_snapshot(generation, &pair);
	if (rc)
		return rc;
	if (pair.generation != generation)
		return -ESTALE;
	if (pair.version != FKI_CALENDAR_VERSION || pair.mode != FKI_CLOCK_HOST_RAW_NS ||
	    pair.reserved || pair.before_raw_ns != pair.after_raw_ns)
		return -EPROTO;
	if (pair.utc_sec < 0 || pair.utc_nsec >= NSEC_PER_SEC ||
	    (!pair.utc_sec && !pair.utc_nsec) ||
	    (u64)pair.utc_sec > ((u64)S64_MAX - pair.utc_nsec) / NSEC_PER_SEC)
		return -ERANGE;
	*ns = (u64)pair.utc_sec * NSEC_PER_SEC + pair.utc_nsec;
	return 0;
}

/* Only after Idle, including before lockdown. Scalar services consume
 * no pmap revision. Claimed timer data lives only in the uncommitted CPU
 * frame until completion. Log only accepted bytes.
 */
static int bh_bsp_scalar(struct bh_loan_work *run, struct fki_regs *r, u64 seq,
			 bool idle, struct bh_bsp_deadline *timer, struct bh_bsp_console *log)
{
	struct fki_task_mm *task = &run->state->task;
	u64 utc = 0;
	int rc, completed;

	if (!idle || r->rdx != run->generation)
		rc = -ESTALE;
	else if (r->rax == BH_BSP_CONSOLE_CALL)
		rc = r->rdi > U8_MAX || r->rsi ? -EINVAL : 0;
	else if (r->rax == BH_BSP_CALENDAR_CALL)
		rc = r->rdi || r->rsi ? -EINVAL : bh_bsp_calendar(run->generation, &utc);
	else
		rc = bh_bsp_deadline_service(timer, r, seq);
	if (!rc)
		rc = fki_interval_check_service(task, task->epoch, run->generation, seq);
	if (rc)
		fki_interval_revoke(&task->interval, task->epoch);
	completed = fki_interval_complete_hostcall(&task->interval, task->epoch, seq);
	if (rc || completed)
		return rc ? rc : completed;
	if (r->rax == BH_BSP_CONSOLE_CALL)
		bh_bsp_putc(log, r->rdi);
	else if (r->rax == BH_BSP_CALENDAR_CALL)
		r->rcx = utc;
	r->rdx = run->generation;
	r->rax = 0;
	return 0;
}

#define BH_BSP_MAPS_CALL 0x584e554d41505331ULL /* XNUMAPS1 */
#define BH_BSP_PAGE_CALL 0x584e555041474531ULL /* XNUPAGE1 */
#define BH_BSP_URET_CALL 0x584e555552455431ULL /* XNUURET1 */

/* Private DEBUG_ENTRY receipt. The interval has dropped its lock.
 * Report only grant-relative page indices, never absolute addresses.
 * -1 marks an invalid action or an index outside the bound loan. */
static noinline void bh_bsp_page_rejected(const struct fki_cpu *c, u64 seq)
{
	const u64 pa = c->regs.rdi, op = c->regs.rsi;
	const u64 base = c->irq_loan_pa, bytes = c->irq_loan_bytes;
	const u64 start = c->dynamic_start;
	const bool in_loan = pa >= base && pa - base < bytes;
	const bool valid_start = start && start >= base && start - base < bytes;
	const s64 page = in_loan ? (s64)((pa - base) >> PAGE_SHIFT) : -1;
	const s64 first = valid_start ? (s64)((start - base) >> PAGE_SHIFT) : -1;

	pr_info("fki: page rejected seq=%llu action=%d page=%lld first_dynamic=%lld "
		"owned=%d start=%d cs_ok=%d site_ok=%d aligned=%d below=%d in_loan=%d\n",
		seq, op <= 3 ? (int)op : -1, page, first, !!c->owned, !!start,
		c->regs.cs == FKI_FOREIGN_CS,
		c->regs.rip == (op == 3 ? c->high_receipt : c->page_receipt),
		!(pa & ~PAGE_MASK), pa < start, in_loan);
}

static int bh_cpu_enter_bsp(struct bh_loan_work *run)
{
	const struct fki_first_start *s = &run->start;
	struct fki_task_mm *task = &run->state->task;
	unsigned long high = 0xffffff8000000000ULL + s->grant_pa;
	struct fki_bsp_clock anchor;
	struct bh_bsp_console log = {};
	struct bh_bsp_deadline timer;
	struct bh_late_extent late;
	void *slot;
	struct fki_cpu *c;
	u64 sequence = 0, revision = 0;
	unsigned long idle_root = 0, idle_end = 0;
	/* Logical roots of the published task pair; zero while Idle. Every
	 * later kernel pmap sync republishes this pair, never Idle alone. */
	unsigned long task_root = 0, task_user = 0;
	bool idle = false, sealed = false;
	u64 opcode = 0, epoch = task->epoch;
	int rc, completed, check;
	int interval_rc = 0, timer_retire_rc, rpc_retire_rc;
	u64 previous = 0, call_rip = 0;
	bool ran = false;
	const char *stop_at = "publish";

	if (!run->control_epoch || !run->recall_limit || !epoch ||
	    run->control_cpu == run->cpu || run->control_epoch == epoch ||
	    task->interval.slot_cpu != run->cpu || !cpu_active(run->control_cpu) ||
	    task->lease.binding != run->state->binding ||
	    task->lease.generation != run->generation || !task->root || current->mm != task->root)
		return -ESTALE;
	if (!fki_interval_provider_ready() || !bh_bsp_single_loan(run)) {
		pr_err("fki: BSP worker admission failed cpu=%u\n", run->cpu);
		return -EOPNOTSUPP;
	}
	rc = bh_monterey_late_range(run, &late);
	if (!rc)
		rc = bh_bsp_bind_vectors(run);
	if (rc) {
		pr_err("fki: BSP image bind failed cpu=%u rc=%d\n", run->cpu, rc);
		return rc;
	}
	if (!run->user_abi_bound || !run->timer_vector_entry)
		return -ENOEXEC;
	slot = (u8 *)run->ram0->va + s->args_offset + 2 * PAGE_SIZE - sizeof(anchor);
	if (memchr_inv(slot, 0, sizeof(anchor)))
		return -ESTALE;
	c = fki_cpu_alloc(run->cpu, &monterey_bsp_layout);
	if (!c)
		return -ENOMEM;
	run->state->entry_cpu = c;
	c->irq_loan_pa = s->grant_pa;
	c->irq_loan_bytes = s->grant_bytes;
	c->irq_args_pa = s->grant_pa + s->args_offset;
	c->irq_stack_min = s->grant_pa + s->tables_end;
	c->irq_cpu_data = run->bsp_cpu_data;
	c->irq_vector_entry = run->timer_vector_entry;
	c->pf_entry = run->fault_vector_entry;
	c->gp_entry = run->gp_vector_entry;
	c->ud_entry = run->ud_vector_entry;
	c->bp_entry = run->bp_vector_entry;
	c->page_receipt = high + XNU_VECTOR_PAGE_RECEIPT;
	c->high_receipt = high + XNU_VECTOR_HIGH_RECEIPT;
	c->owned = kvcalloc(s->grant_bytes >> PAGE_SHIFT, 1, GFP_KERNEL);
	if (!c->owned)
		return -ENOMEM;
	c->owned_generation = run->generation;
	c->user_abi = run->user_abi_bound ? &run->user_abi : NULL;
	rc = fki_cpu_prepare_monterey_sysenter(c);
	if (rc) {
		pr_err("fki: BSP CPU admission failed cpu=%u rc=%d\n", run->cpu, rc);
		return rc;
	}
	rc = fki_cpu_xstate_init(c);
	if (rc) {
		pr_err("fki: BSP XSTATE admission failed cpu=%u rc=%d\n", run->cpu, rc);
		return rc;
	}
	/* IRET lands at the Mach-O assembly entry with a page-aligned stack
	 * top. Its own CALL supplies the native C stack alignment. Only the
	 * boot_args register is a physical rather than high alias address. */
	c->regs = (struct fki_regs) {
		.rip = high + s->entry_offset,
		.rsp = high + s->stack_end,
		.rdi = s->grant_pa + s->args_offset,
		.cs = FKI_FOREIGN_CS,
		.ss = 0x10,
		.rflags = X86_EFLAGS_FIXED | X86_EFLAGS_IF,
	};
	rc = fki_clock_bsp_bind(run->generation, run->cpu, &anchor);
	if (rc) {
		pr_err("fki: BSP clock bind failed cpu=%u rc=%d\n", run->cpu, rc);
		return rc;
	}
	run->state->clock_bound = true;
	if (anchor.generation != run->generation)
		return -ESTALE;
	memcpy(slot, &anchor, sizeof(anchor));
	bh_bsp_deadline_init(&timer, &anchor, run->cpu);
	timer.expected_entry = run->timer_vector_entry;
	rc = fki_bsp_rpc_ready(run->generation);
	if (!rc)
		rc = xnufusion_mm_publish_first(&task->lease, &task->interval, epoch, c);
	while (!rc) {
		previous = sequence;
		ran = false;
		interval_rc = 0;
		call_rip = 0;
		stop_at = "clock";
		opcode = 0;
		/* A change of CPU, generation or timekeeper ends this run. Never
		 * advance the foreign epoch, even after a sleeping service. */
		rc = bh_bsp_check_clock(run, &anchor, slot);
		if (rc)
			break;
		/* A failed deadline callback is terminal even if XNU never
		 * polls. Leave a real pending expiry for the timer service. */
		stop_at = "pending";
		check = atomic_read(&timer.pending);
		if (check < 0) {
			rc = check;
			break;
		}
		stop_at = "interval";
		rc = fki_interval_run(&task->interval, task->epoch, c, &sequence);
		interval_rc = rc;
		ran = true;
		if (rc < 0)
			break;
		stop_at = "post-clock";
		check = bh_bsp_check_clock(run, &anchor, slot);
		if (check) {
			rc = check;
			break;
		}
		/* Arbitrate before any dispatch, including device services with
		 * their own begin/complete pair, scalar calls and map changes. */
		stop_at = "timer-landing";
		check = bh_bsp_deadline_landing(&timer, c, sequence, rc);
		if (check) {
			fki_interval_revoke(&task->interval, task->epoch);
			rc = check;
			break;
		}
		if (!rc) {
			/* An abandoned delivery keeps its request and receipt. */
			if (idle && !c->inject_rip && !c->user_window && !c->handler_pending) {
				bh_bsp_deadline_landed(&timer, c, sequence);
				bh_bsp_deadline_inject(&timer, c, sequence);
			}
			cond_resched();
			continue;
		}
		if (rc != FKI_SLICE_HOSTCALL) {
			rc = -EPROTO;
			break;
		}
		opcode = c->regs.rax;
		call_rip = c->regs.rip;
		stop_at = "hostcall";
		/* Landings at this resume instruction are not interrupt windows. */
		timer.resume_rip = c->regs.rip;
		/* ABI 9 devices use the existing begin/complete protocol inside
		 * their AFK service. Do not claim a second hostcall below. */
		if (c->regs.rax == 830 || c->regs.rax == 816 || c->regs.rax == 817 ||
		    c->regs.rax == BH_CONSOLE_READ) {
			stop_at = "device";
			rc = sealed ? bh_bsp_device(run, c, &late, sequence) : -EPERM;
			if (rc) {
				fki_interval_revoke(&task->interval, task->epoch);
				break;
			}
			c->regs.rax = 0;
			c->regs.rdx = run->generation;
			continue;
		}
		rc = fki_interval_check_service(task, task->epoch, run->generation, sequence);
		if (!rc)
			rc = fki_interval_begin_hostcall(&task->interval, task->epoch, sequence);
		if (rc)
			break;
		if (c->regs.rax == BH_BSP_CONSOLE_CALL || c->regs.rax == BH_BSP_TIMER_CALL ||
		    c->regs.rax == BH_BSP_CALENDAR_CALL) {
			stop_at = "scalar";
			rc = bh_bsp_scalar(run, &c->regs, sequence, idle, &timer, &log);
			continue;
		}
		/* XNU's local pmap revision excludes unrelated landings. The
		 * interval independently authenticates its own service sequence.
		 * Never reuse a generation, roll a revision over, or acknowledge
		 * a retired view after cancellation. */
		stop_at = "dispatch";
		opcode = c->regs.rax;
		switch (opcode) {
		case BH_BSP_HALT_CALL:
			/* Completion can still veto this service. A guest halt
			 * report cannot prove BSD progress or a Linux drain. */
			if (!idle || !sealed || c->user_mode || !revision)
				rc = -EPERM;
			else if (c->regs.rip != high + BH_LINK_HALT_RETURN)
				rc = -EPROTO;
			else if (c->regs.rdx != run->generation)
				rc = -ESTALE;
			else if (c->regs.rdi || c->regs.rsi)
				rc = -EOPNOTSUPP;
			break;
		case 0x584e5549444c4531ULL: /* XNUIDLE1 */
			rc = idle ? -EALREADY :
				c->regs.rip != high + BH_LINK_IDLE_RETURN ? -EPROTO :
				xnufusion_mm_replace_idle(&task->lease, &task->interval, task->epoch,
							   sequence, c, c->regs.rdi, c->regs.rsi);
			break;
		case 0x584e555345414c31ULL: /* XNUSEAL1 */
		case 0x584e55504d415031ULL: /* XNUPMAP1 */
			if (!idle || c->regs.rdx != run->generation || revision == U64_MAX ||
			    c->regs.rcx != revision + 1) {
				rc = -ESTALE;
				break;
			}
			/* Lockdown follows kernel pmap activation. Plain publications
			 * carry no seal range, including after lockdown. */
			if (c->regs.rax == 0x584e555345414c31ULL ? !revision :
			    (c->regs.r8 || c->regs.r9 || c->regs.r10)) {
				rc = -EPROTO;
				break;
			}
			if (c->regs.rax == 0x584e555345414c31ULL) {
				if (c->regs.r8 != late.first || c->regs.r9 != late.limit) {
					rc = -ESTALE;
					break;
				}
				/* Lockdown precedes the first task. */
				rc = task_root ? -EPROTO :
					xnufusion_mm_seal_kernel(&task->lease, &task->interval,
						task->epoch, sequence, c, c->regs.rdi, c->regs.rsi,
						late.first, late.limit, c->regs.r10);
			} else if (task_root) {
				/* The request still names Idle; the live pair is
				 * republished from the same quiescent loan. */
				rc = c->regs.rdi != idle_root || c->regs.rsi != idle_end ? -ESTALE :
					xnufusion_mm_switch_task(&task->lease, &task->interval,
						task->epoch, sequence, c, task_root, task_user, idle_end);
			} else {
				rc = xnufusion_mm_sync_kernel(&task->lease, &task->interval,
						task->epoch, sequence, c, c->regs.rdi, c->regs.rsi);
			}
			break;
		case BH_BSP_MAPS_CALL:
			/* RDI is a logical kernel PML4, RSI the separate user
			 * PML4 (zero only for Idle). Keep MAPS off the PMAP
			 * revision stream. Interval sequence always advances. */
			if (!idle || !idle_root)
				rc = -EPERM;
			else if (c->regs.rdx != run->generation)
				rc = -ESTALE;
			else if (!c->regs.rdi || ((c->regs.rdi | c->regs.rsi) & ~PAGE_MASK) ||
				 ((c->regs.rdi == idle_root) != !c->regs.rsi))
				rc = -EINVAL;
			else if (c->regs.rsi && !sealed)
				rc = -EPERM;
			else if (c->regs.rsi && !c->user_abi)
				rc = -EOPNOTSUPP;
			else
				rc = xnufusion_mm_switch_task(&task->lease, &task->interval,
						task->epoch, sequence, c, c->regs.rdi,
						c->regs.rsi, idle_end);
			if (!rc) {
				task_root = c->regs.rsi ? c->regs.rdi : 0;
				task_user = c->regs.rsi;
			}
			break;
		case BH_BSP_PAGE_CALL:
			rc = !idle ? -EPERM :
				fki_interval_page(&task->interval, task->epoch, run->generation,
						  sequence, c);
			if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && rc == -EACCES)
				bh_bsp_page_rejected(c, sequence);
			break;
		case BH_BSP_URET_CALL:
			/* RDI: the thread's x86_saved_state64 (kernel VA). On
			 * success c->regs is the CPL3 frame; nothing below may
			 * write it. */
			if (!idle || !sealed || !task_root || !c->user_abi)
				rc = -EPERM;
			else if (c->regs.rdx != run->generation)
				rc = -ESTALE;
			else
				rc = fki_interval_user_return(&task->interval, task->epoch,
							      sequence, c, c->regs.rdi);
			break;
		default:
			rc = -EOPNOTSUPP;
		}
		if (!rc)
			stop_at = "complete";
		/* The MM service may sleep. Validate the still-claimed sequence
		 * and the clock before completion arbitrates a racing revoke. */
		if (!rc)
			rc = fki_interval_check_service(task, task->epoch, run->generation, sequence);
		if (!rc)
			rc = bh_bsp_check_clock(run, &anchor, slot);
		if (rc)
			fki_interval_revoke(&task->interval, task->epoch);
		completed = fki_interval_complete_hostcall(&task->interval, task->epoch, sequence);
		if (!rc)
			rc = completed;
		/* A user return replaced the frame (RAX is now the user's):
		 * no hostcall reply and no halt decoding. */
		if (!rc && c->user_mode)
			continue;
		/* Only the completed service, never a register supplied by a
		 * returning task, can terminate a successful synchronous run. */
		if (!rc && opcode == BH_BSP_HALT_CALL) {
			if (!sequence || task->epoch != epoch || task->lease.generation != run->generation ||
			    c->regs.rax != opcode || c->regs.rip != high + BH_LINK_HALT_RETURN) {
				rc = -ESTALE;
				break;
			}
			run->state->halt_generation = run->generation;
			run->state->halt_epoch = epoch;
			run->state->halt_sequence = sequence;
			break;
		}
		if (!rc) {
			if (c->regs.rax == 0x584e555345414c31ULL) {
				if (sealed) {
					rc = -EALREADY;
					break;
				}
				rc = fki_chan_open(0);
				if (rc)
					break;
				/* Early output ends here, as one complete log line. */
				bh_bsp_flush_line(&log);
				log.channel = true;
				sealed = true;
			}
			if (c->regs.rax == BH_BSP_MAPS_CALL || c->regs.rax == BH_BSP_PAGE_CALL) {
				/* Proof of the exact root now published. */
				c->regs.rcx = ~c->regs.rdi;
			} else if (idle)
				c->regs.rcx = ~(++revision);
			else {
				idle = true;
				idle_root = c->regs.rdi;
				idle_end = c->regs.rsi;
				/* Log an unslid offset only for an accepted frame.
				 * The owner config has DEBUG_ENTRY but no dynamic debug. */
				if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && c->regs.rip >= high &&
				    c->regs.rip - high < s->args_offset)
					pr_info("fki: Idle commit cpu=%u grant=%llu seq=%llu return_offset=%#llx\n",
						run->cpu, run->generation, sequence, c->regs.rip - high);
			}
			c->regs.rdx = run->generation;
			c->regs.rax = 0;
		}
	}
	c->inject_rip = 0;
	c->inject_rsp = 0;
	c->inject_delivered = false;
	check = bh_bsp_deadline_retire(&timer);
	timer_retire_rc = check;
	if (!rc) {
		stop_at = "timer-retire";
		rc = check;
	}
	check = fki_bsp_rpc_retire(run->generation);
	rpc_retire_rc = check;
	if (!rc) {
		stop_at = "rpc-retire";
		rc = check;
	}
	if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && rc < 0)
		pr_info("fki: failed worker stage=%s grant=%llu epoch=%llu prev=%llu seq=%llu rc=%d ran=%u interval_rc=%d opcode=%#llx call_rip=%#llx revision=%llu idle=%u sealed=%u timer_retire=%d rpc_retire=%d\n",
			stop_at, run->generation, epoch, previous, sequence, rc, ran,
			interval_rc, opcode, call_rip, revision, idle, sealed, timer_retire_rc, rpc_retire_rc);
	bh_bsp_console_end(&log);
	if (log.channel)
		fki_chan_close(0);
	if (IS_ENABLED(CONFIG_DEBUG_ENTRY) && rc)
		pr_info("fki: BSP stop cpu=%u grant=%llu seq=%llu rc=%d\n",
			run->cpu, run->generation, sequence, rc);
	return rc;
}
#endif

/* Check PF_NO_SETAFFINITY and the persistent mask too, since a
 * migration pin can hide a widened mask behind a singleton cpus_ptr. */
static bool bh_cpu_bound_here(unsigned int cpu)
{
	return is_percpu_thread() && raw_smp_processor_id() == cpu &&
	       cpu_active(cpu) && cpumask_equal(&current->cpus_mask, cpumask_of(cpu)) &&
	       cpumask_test_cpu(cpu, current->cpus_ptr);
}

static bool bh_cpu_worker_bound(const struct bh_loan_work *run)
{
	return bh_cpu_bound_here(run->cpu);
}

/* The original region and its spans remain live throughout this synchronous
 * job. The binding moves to persistent output before an interval is opened.
 */
static void bh_cpu_thread(struct kthread_work *work)
{
	struct bh_loan_work *run = container_of(work, struct bh_loan_work, work);
	struct bh_cpu_loan *state = run->state;
	struct fki_task_mm *task = &state->task;
	const struct fki_first_start *start = &run->start;
	struct xnufusion_mm_first_tables tables;
	struct xnufusion_mm_span span;
	u64 sequence = 0;
	int rc, drain_rc;

	if (READ_ONCE(run->worker->task) != current) {
		run->result = -EPERM;
		return;
	}
	if (!run->ram0) {
		run->result = bh_cpu_drain_bound(run, true);
		return;
	}
	if (state->binding || task->epoch || task->root || task->lease.binding ||
	    state->clock_bound || state->entry_cpu) {
		run->result = -EBUSY;
		return;
	}
	if (run->generation <= state->generation) {
		run->result = -ESTALE;
		return;
	}
	if (!bh_cpu_worker_bound(run)) {
		run->result = -EXDEV;
		return;
	}
	if (start->grant_id != run->generation || start->grant_pa != run->ram0->pa ||
	    start->grant_bytes != run->ram0->size) {
		run->result = -ESTALE;
		return;
	}
	/* Only boot_args and the adjacent EFI description enter the host MM,
	 * read-only and non-executable. The allocator checks the table image
	 * and the complete entry, stack and argument layout before binding. */
	span = (struct xnufusion_mm_span) {
		.offset_pages = start->args_offset >> PAGE_SHIFT,
		.nr_pages = 2,
	};
	rc = fki_x86_bind_first_loan(run->ram0, run->generation, &span, 1, &state->binding);
	if (rc) {
		run->result = rc;
		return;
	}
	state->worker = run->worker;
	state->generation = run->generation;
	rc = fki_task_mm_open(task, run->cpu, state->binding, run->generation);
	if (rc)
		pr_err("fki: BSP mm open failed cpu=%u rc=%d\n", run->cpu, rc);
	/* Binding can sleep before interval reservation vetoes CPU offline.
	 * An unbound worker may happen to be back on the requested CPU. */
	if (!rc && !bh_cpu_worker_bound(run))
		rc = -EXDEV;
	if (!rc) {
		tables = (struct xnufusion_mm_first_tables) {
			.root_page = start->tables_begin >> PAGE_SHIFT,
			.nr_pages = (start->tables_end - start->tables_begin) >> PAGE_SHIFT,
		};
		rc = xnufusion_mm_prepare_first(&task->lease, &task->interval, task->epoch,
						run->generation, start->grant_pa >> PAGE_SHIFT,
						start->grant_bytes >> PAGE_SHIFT, &tables, &sequence);
		if (rc)
			pr_err("fki: BSP first tables failed cpu=%u rc=%d\n", run->cpu, rc);
		if (!rc) {
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
			if (run->entry_kind == FKI_FIRST_DIRECT_V1)
				rc = bh_cpu_enter_bsp(run);
			else
#endif
				rc = -EOPNOTSUPP;
		}
	}
	if (!rc && (run->entry_kind != FKI_FIRST_DIRECT_V1 ||
		    state->halt_generation != run->generation || !state->halt_sequence ||
		    !state->halt_epoch || state->halt_epoch != task->epoch))
		rc = -EPROTO;
	drain_rc = bh_cpu_drain_bound(run, false);
	run->result = drain_rc ? drain_rc : rc;
}

/* Completion permits cancellation of a synchronous module_init request
 * even though module_exit cannot run yet. Only the final flush releases
 * ownership of run, which is on the submitting task's stack. */
static void bh_cpu_bound_work(struct kthread_work *work)
{
	struct bh_loan_work *run = container_of(work, struct bh_loan_work, work);

	bh_cpu_thread(work);
	complete(&run->returned);
}

struct bh_first_control {
	struct bh_loan_work *run;
	struct task_struct *submitter;
	struct completion done;
	unsigned int cpu;
};

/* first_start_lock serializes submissions. This second reservation never
 * acquires a lease or enters XNU. Static lifetime keeps even an unexpected
 * release error from leaving a pointer into a returning stack. */
static int bh_cpu_control(void *arg)
{
	static struct fki_interval control_slot;
	struct bh_first_control *ctl = arg;
	struct bh_loan_work *run = ctl->run;
	bool interrupted = false;
	u64 epoch;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	u64 watch_epoch = 0, watch_sequence = 0;
	unsigned int quiet = 0;
	bool expired = false;
	int watch_err = 0;
#endif
	int rc, release;

	fki_interval_init(&control_slot);
	rc = fki_interval_reserve(&control_slot, ctl->cpu, &epoch);
	if (rc)
		goto done;
	/* ONLINE_DYN teardown veto follows sched_cpu_deactivate. Protect this
	 * sleeping task from balance_push in that gap. Drop the hotplug reader
	 * before queuing, calling the stop path or joining any work. */
	cpus_read_lock();
	if (ctl->cpu == run->cpu || !bh_cpu_bound_here(ctl->cpu) ||
	    !cpu_active(run->cpu)) {
		cpus_read_unlock();
		rc = -EXDEV;
		goto release;
	}
	migrate_disable();
	cpus_read_unlock();
	if (fatal_signal_pending(ctl->submitter)) {
		rc = -EINTR;
		goto unpin;
	}
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	/* Capture the admitted finite recall window before queueing work.
	 * A concurrent write of zero must never disarm an active loan. */
	run->recall_limit = READ_ONCE(recall_secs);
	if (!run->recall_limit || !fki_interval_provider_ready()) {
		pr_err("fki: BSP control admission failed cpu=%u recall=%u\n", ctl->cpu, run->recall_limit);
		rc = -EOPNOTSUPP;
		goto unpin;
	}
	run->control_cpu = ctl->cpu;
	run->control_epoch = epoch;
#endif
	if (!kthread_queue_work(run->worker, &run->work)) {
		rc = -EBUSY;
		goto unpin;
	}
	/* Even if the submitter is now restricted to the loan CPU, its fatal
	 * signal is observable on this Linux CPU. This timeout is a sampling
	 * interval. It cannot establish receipt of an NMI or end the loan. */
	while (!wait_for_completion_timeout(&run->returned, HZ)) {
		if (!interrupted && fatal_signal_pending(ctl->submitter)) {
			interrupted = true;
			fki_x86_cancel_first(run->generation);
		}
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
		if (!interrupted && !expired) {
			unsigned int limit = READ_ONCE(recall_secs);
			int observed;

			limit = min_not_zero(limit, run->recall_limit);
			observed = fki_interval_watch_entry(&run->state->task.interval,
						run->cpu, &watch_epoch, &watch_sequence,
						quiet >= limit - 1);
			if (observed < 0 && observed != -ETIMEDOUT) {
				/* A failed observation cannot authorize more entries.
				 * Cancellation still joins the original work item. */
				watch_err = observed;
				interrupted = true;
				fki_x86_cancel_first(run->generation);
			} else if (observed == -ETIMEDOUT) {
				expired = true;
				fki_x86_cancel_first(run->generation);
				pr_warn("fki: BSP recall cpu=%u grant=%llu epoch=%llu seq=%llu, awaiting drain\n",
					run->cpu, run->generation, watch_epoch, watch_sequence);
			}
			quiet = observed == 2 ? quiet + 1 : 0;
		}
#endif
	}
	kthread_flush_work(&run->work);
	rc = run->result;
#ifdef CONFIG_X86_FKI_INTERVAL_ENTRY
	if (watch_err && (!rc || rc == -ECANCELED))
		rc = watch_err;
	if (expired && (!rc || rc == -ECANCELED))
		rc = -ETIMEDOUT;
#endif
	if (!rc && interrupted)
		rc = -EINTR;
unpin:
	migrate_enable();
release:
	release = fki_interval_release(&control_slot, epoch);
	if (WARN_ON_ONCE(release))
		rc = release;
done:
	complete(&ctl->done);
	return rc;
}

static int bh_cpu_submit_direct(struct bh_loan_work *run)
{
	struct bh_first_control ctl = { .run = run, .submitter = current };
	struct task_struct *controller;
	bool interrupted;
	int rc;

	init_completion(&ctl.done);
	/* The controller validates its actual slot and mask before it can
	 * queue the first foreign work. Creation alone confers no rights. */
	cpus_read_lock();
	ctl.cpu = raw_smp_processor_id();
	if (ctl.cpu == run->cpu || !cpu_active(ctl.cpu)) {
		cpus_read_unlock();
		return -EXDEV;
	}
	controller = kthread_create_on_cpu(bh_cpu_control, &ctl, ctl.cpu, "fki-ctl/%u");
	if (!IS_ERR(controller))
		get_task_struct(controller);
	cpus_read_unlock();
	if (IS_ERR(controller))
		return PTR_ERR(controller);
	wake_up_process(controller);
	interrupted = wait_for_completion_killable(&ctl.done);
	if (interrupted) {
		fki_x86_cancel_first(run->generation);
		wait_for_completion(&ctl.done);
	}
	/* This handoff is synchronous. Hold the extra controller reference
	 * through exit and the submitting stack through both joins. */
	rc = kthread_stop_put(controller);
	if (rc > 0)
		return -EPROTO;
	return !rc && interrupted ? -EINTR : rc;
}

static int bh_cpu_submit_bound(struct bh_loan_work *run)
{
	bool interrupted = false;

	if (!run->worker || !run->state || !in_task() || !preemptible())
		return -EINVAL;
	/* Keep the original admission check. Stop also has an independent
	 * bound controller after handoff. A retained close needs neither. */
	if (run->ram0 && run->entry_kind == FKI_FIRST_DIRECT_V1 &&
	    (READ_ONCE(run->worker->task) == current ||
	     cpumask_test_cpu(run->cpu, current->cpus_ptr)))
		return -EXDEV;
	init_completion(&run->returned);
	kthread_init_work(&run->work, bh_cpu_bound_work);
	if (run->ram0 && run->entry_kind == FKI_FIRST_DIRECT_V1)
		return bh_cpu_submit_direct(run);
	if (READ_ONCE(run->worker->task) == current) {
		bh_cpu_thread(&run->work);
	} else {
		if (!kthread_queue_work(run->worker, &run->work))
			return -EBUSY;
		if (run->ram0) {
			interrupted = wait_for_completion_killable(&run->returned);
			if (interrupted)
				fki_x86_cancel_first(run->generation);
		}
		/* A recall request cannot release the submitter-owned stack. */
		kthread_flush_work(&run->work);
	}
	if (run->result > 0)
		return -EPROTO;
	/* Never restart a submitted grant or mask a failed worker/drain. */
	if (!run->result && interrupted)
		return -EINTR;
	return run->result;
}

int bh_cpu_run_bound(struct kthread_worker *worker, unsigned int cpu,
		     struct bh_cpu_loan *state, struct fki_region *ram0,
		     const struct fki_first_start *start, u64 generation, u64 entry_kind)
{
	struct bh_loan_work run = {
		.worker = worker, .state = state, .ram0 = ram0,
		.cpu = cpu, .generation = generation, .entry_kind = entry_kind,
		.result = -EINPROGRESS,
	};

	if (entry_kind != FKI_FIRST_STAGE_ONLY && entry_kind != FKI_FIRST_DIRECT_V1)
		return -EINVAL;
	if (!ram0 || !start || !generation ||
	    cpu >= nr_cpu_ids || !cpu_possible(cpu))
		return -EINVAL;
	run.start = *start;
	return bh_cpu_submit_bound(&run);
}

int bh_cpu_close_bound(struct kthread_worker *worker, struct bh_cpu_loan *state,
		       u64 generation)
{
	struct bh_loan_work run = {
		.worker = worker, .state = state, .generation = generation,
		.result = -EINPROGRESS,
	};

	if (!generation)
		return -EINVAL;
	return bh_cpu_submit_bound(&run);
}
#endif /* !MODULE */
#else /* existing backend */
static int bh_cpu_thread(void *arg)
{
	struct bh_cpu *c = arg;
	int index = c - cpus;

	/* A prepared thread woken by the stop (it never ran the world) leaves at once, without entering it. */
	if (READ_ONCE(c->stop) || kthread_should_stop()) {
		c->running = 0;
		c->prepared = 0;
		complete_all(&c->done);
		return 0;
	}
	/* where the thread really runs (bound by kthread_bind): the record that two instances keep to their own CPUs.
	 * The wake-to-run time is what the guest's 10 s CPU bring-up waits on (XNU mp_wait_for_cpu_up): it must be
	 * microseconds to milliseconds, whatever the host's load. */
	bh_logf("cpu %d: thread on Linux CPU %d (%llu us after the wake)", index, raw_smp_processor_id(),
		c->wake_ns ? (ktime_get_ns() - c->wake_ns) / 1000 : 0);
	c->result = bh_world_run(index, c->st.cr3, c->st.rip, c->st.rsp, c->st.rdi, c->st.rsi, c->fn);
	bh_logf("cpu %d: left the foreign world (%ld)", index, c->result);
	c->running = 0;
	c->prepared = 0;
	/* complete_all: done for good until the next start, however many times it is waited for or tested (the stop
	 * waits, then tests every CPU again, and a wait would otherwise use the completion up) */
	complete_all(&c->done);
	return 0;
}

#endif /* CONFIG_X86_FKI_INTERVAL */

/*
 * The tasks are kept (get_task_struct) until here: bh_kick may still hold one under rcu_read_lock. A thread that has
 * completed its done may still be on its way out through this module's code (bh_cpu_thread's return); kthread_stop
 * waits until it has exited, so the module cannot be freed under it.
 */
static void bh_cpu_put_tasks(struct task_struct **t, int n)
{
	if (!n)
		return;
	synchronize_rcu();
	while (n) {
		kthread_stop(t[--n]);
		put_task_struct(t[n]);
	}
}

/* Take back a CPU's thread that has ended (or is ending): its timer first, which kicks it and calls fire. */
static struct task_struct *bh_cpu_detach(struct bh_cpu *c)
{
	struct task_struct *t = c->thread;

	hrtimer_cancel(&c->timer);
	WRITE_ONCE(c->fire, NULL);
	WRITE_ONCE(c->thread, NULL);
	c->prepared = 0;
	return t;
}

/*
 * Detach, cancel the timer and join task readers before calling. A queued
 * asynchronous CSD still owns its module callback even after a long delay.
 */
static void bh_cpu_drain_kicks(int first, int end)
{
	int i;

	for (i = first; i < end; i++) {
		unsigned long warn_at = jiffies + HZ;
		bool warned = false;

		while (atomic_read_acquire(&cpus[i].kick_inflight)) {
			if (!warned && time_after_eq(jiffies, warn_at)) {
				bh_logf("cpu %d: waiting for its queued kick interrupt", i);
				warned = true;
			}
			msleep(1);
		}
	}
	/* Linux calls the CSD with IRQs disabled. Wait past any callback
	 * epilogue that has cleared kick_inflight but has not returned. */
	synchronize_rcu();
}

/*
 * Create a foreign CPU's thread ahead of the start that needs it, bound and not yet running. The guest's bring-up
 * polls cpu_running for 10 s (XNU mp_wait_for_cpu_up) as if it were waiting for hardware; here there is none, and
 * kthread_create can sleep behind kthreadd, so a thread created inside CPU_START may miss that window when the host
 * is busy. Prepared at load (bh_cpu_init, with linux_cpu=/ncpus= from boot.sh) or at the first start that finds no
 * thread, later starts are a wake: the only latency left is the scheduler's, microseconds to milliseconds.
 */
static bool bh_cpu_prepare(int cpu, int linux_cpu)
{
#ifdef CONFIG_X86_FKI_INTERVAL
	/* The legacy ABI carries neither a loan nor its generation. */
	return false;
#else
	struct bh_cpu *c;
	struct task_struct *t;
	u64 t0;

	if (cpu < 0 || cpu >= BH_MAX_CPUS || (unsigned int)linux_cpu >= nr_cpu_ids || !cpu_online(linux_cpu))
		return false;
	c = &cpus[cpu];
	if (c->thread)
		return false;
	t0 = ktime_get_ns();
	t = kthread_create(bh_cpu_thread, c, BH_NAME "/%d", cpu);	/* beringia1/N for instance 1 */
	if (IS_ERR(t))
		return false;
	kthread_bind(t, linux_cpu);
	/* bh_kick may still wake it after it has ended (its timer, a kick from another CPU): keep the task until the stop */
	get_task_struct(t);
	c->linux_cpu = linux_cpu;
	c->stop = 0;
	c->kicked = 0;
	c->running = 0;
	c->prepared = 1;
	c->wake_ns = 0;
	atomic_set(&c->nmi_pending, 0);
	init_completion(&c->done);
	WRITE_ONCE(c->thread, t);
	bh_logf("cpu %d: prepared on Linux CPU %d in %llu us", cpu, linux_cpu, (ktime_get_ns() - t0) / 1000);
	return true;
#endif
}

/* The watch (wedge_secs). */
static struct timer_list bh_watch_timer;
static struct timer_list bh_early_timer;	/* debug_early_nmis (below): starts its sampling on Linux CPU 0 */
static struct hrtimer bh_early_hrtimer;		/* debug_early_nmis: the sampling, pinned to Linux CPU 0 */
static DEFINE_SPINLOCK(bh_watch_lock);	/* arming the timer: bh_cpu_start, the tick's own re-arm and the stop */
static bool watch_blocked;		/* a stop is under way, or the module is leaving: the timer is not armed */
static atomic_t watch_reports;		/* A lines since the module was loaded */
static atomic_t watch_boot_idt_skips;	/* stretches whose diagnostic NMIs were held back: on the host's boot IDT */

/* Its view of each CPU from tick to tick: only the tick uses it, and the stop while the timer is stopped. */
static struct bh_watch_view {
	u64 calls;			/* host-call count at the last tick */
	unsigned int forwarded;		/* diag_forwarded at the last tick */
	unsigned int quiet, held;	/* ticks in a row without a host call: in the foreign world; in Linux, not idle */
	bool reported, held_reported;	/* this stretch was logged: A (counted; R when it ends), B */
	unsigned int nmis;		/* diagnostic NMIs sent in this stretch (wedge_nmis) */
	bool diag_sent;			/* one was sent at the last tick: claimed by now, or given up (L) */
	bool boot_idt;			/* this stretch's were held back: it is on the host's boot IDT (logged once) */
	unsigned int seen;		/* NMIs bh_cpu_nmi reported */
} wviews[BH_MAX_CPUS];

/* One tick's look at every CPU, all taken before any is judged: the lines of one tick describe the same moment. */
static struct bh_watch_snap {
	u64 calls, delta;
	unsigned int forwarded;
	bool on, foreign;
	bool moved;			/* host calls of the foreign kernel's own: more than its forwarded diagnostic NMIs */
} wsnap[BH_MAX_CPUS];

static bool bh_cpu_send_nmi(int i, u64 calls, atomic_t *pending);
static void bh_cpu_report_nmi(int i, unsigned int *seen);

unsigned int bh_watch_reports(void)
{
	return atomic_read(&watch_reports);
}

unsigned int bh_watch_boot_idt_skips(void)
{
	return atomic_read(&watch_boot_idt_skips);
}

unsigned int bh_watch_nmis(void)
{
	return READ_ONCE(wedge_nmis);
}

/* Forget what the watch saw: a CPU's next stretch is counted from its host-call count, and NMI count, now. */
static void bh_watch_forget(int i, u64 calls)
{
	memset(&wviews[i], 0, sizeof(wviews[i]));
	wviews[i].calls = calls;
	wviews[i].forwarded = atomic_read(&cpus[i].diag_forwarded);
	wviews[i].seen = READ_ONCE(cpus[i].nmi_seen);	/* never report an old one again */
}

/*
 * The diagnostic NMI sent at the last tick is claimed by now (it takes microseconds), or it never will be: give it up,
 * so that it cannot take an NMI of Linux's own for it later. Pending only ever between a send and the next tick.
 */
static void bh_watch_expire(int i, struct bh_watch_view *v)
{
	if (!v->diag_sent)
		return;
	v->diag_sent = false;
	if (atomic_xchg(&cpus[i].diag_pending, 0) > 0)
		bh_logf("cpu %d: its diagnostic NMI was never claimed", i);
}

/* A CPU wedged for wedge_secs or more: one diagnostic NMI this tick, while fewer than wedge_nmis went this stretch. */
static void bh_watch_send_diag(int i, struct bh_watch_view *v, u64 calls)
{
	unsigned int max = READ_ONCE(wedge_nmis);

	if (!nmi_registered || v->nmis >= max)
		return;
	/*
	 * Not on the host's boot IDT (an early-boot kernel): there an NMI is an exception, which ends the run
	 * (BH_HC_TRAP). The IDT is the one saved at its last host call: one it loaded since is skipped too, which is safe,
	 * and a host call that would save a newer one ends the stretch.
	 */
	if (bh_world_on_boot_idt(&bh_worlds[i])) {
		if (!v->boot_idt) {
			v->boot_idt = true;
			atomic_inc(&watch_boot_idt_skips);
			bh_logf("cpu %d: still on the host's boot IDT: no diagnostic NMI", i);
		}
		return;
	}
	if (bh_cpu_send_nmi(i, calls, &cpus[i].diag_pending)) {
		v->nmis++;
		v->diag_sent = true;
		bh_logf("cpu %d: sent a diagnostic NMI to Linux CPU %d (%u of %u)", i, cpus[i].linux_cpu, v->nmis, max);
	} else {
		bh_logf("cpu %d: moved just before its diagnostic NMI: not sent", i);
	}
}

/* Linux CPU 0's timer, once a second while any CPU runs. */
static void bh_watch_tick(struct timer_list *unused)
{
	unsigned int limit = READ_ONCE(wedge_secs);
	bool any = false;
	int i, j;

	for (i = 0; i < BH_MAX_CPUS; i++) {
		struct bh_watch_snap *s = &wsnap[i];

		s->on = limit && READ_ONCE(cpus[i].running) && !READ_ONCE(cpus[i].stop);
		s->calls = READ_ONCE(bh_worlds[i].calls);
		s->forwarded = atomic_read(&cpus[i].diag_forwarded);
		s->foreign = READ_ONCE(bh_worlds[i].in_foreign);
		s->delta = s->calls - wviews[i].calls;
		s->moved = s->delta > (u64)(s->forwarded - wviews[i].forwarded);
	}
	for (i = 0; i < BH_MAX_CPUS; i++) {
		struct bh_watch_snap *s = &wsnap[i];
		struct bh_watch_view *v = &wviews[i];

		bh_watch_expire(i, v);
		if (!s->on) {
			/* no longer watched (it stopped running): what its last NMI found, and every A its end */
			if (v->nmis)
				bh_cpu_report_nmi(i, &v->seen);
			if (v->reported && s->moved)
				bh_logf("cpu %d: host calls again after %u s in the foreign world without one", i, v->quiet);
			else if (v->reported)
				bh_logf("cpu %d: no longer watched after %u s in the foreign world without a host call", i,
					v->quiet);
			bh_watch_forget(i, s->calls);
			continue;
		}
		bh_cpu_report_nmi(i, &v->seen);
		if (!s->moved && s->foreign) {
			v->quiet++;
			if (!v->reported && v->quiet >= limit) {
				v->reported = true;
				atomic_inc(&watch_reports);
				bh_logf("cpu %d: in the foreign world and no host call for %u s while running (Linux CPU %d)",
					i, v->quiet, READ_ONCE(cpus[i].linux_cpu));
				for (j = 0; j < BH_MAX_CPUS; j++)
					if (j != i && wsnap[j].on)
						bh_logf("cpu %d:   meanwhile %s, %llu host call(s) in the last second", j,
							wsnap[j].foreign ? "in the foreign world" : "in Linux, in a host call",
							wsnap[j].delta);
			}
			if (v->quiet >= limit)
				bh_watch_send_diag(i, v, s->calls);
		} else if (!s->moved && !READ_ONCE(cpus[i].idling)) {
			v->held++;
			if (!v->held_reported && v->held >= limit) {
				v->held_reported = true;
				bh_logf("cpu %d: in Linux in one host call (nr %llu) for %u s while running", i,
					READ_ONCE(bh_worlds[i].nr), v->held);
			}
		} else {
			if (v->reported)
				bh_logf("cpu %d: host calls again after %u s in the foreign world without one", i, v->quiet);
			v->quiet = 0;
			v->held = 0;
			v->reported = false;
			v->held_reported = false;
			v->nmis = 0;	/* a new stretch gets its own NMIs; diag_pending is 0: expired above */
			v->boot_idt = false;
		}
		v->calls = s->calls;
		v->forwarded = s->forwarded;
	}
	/* whether to go on, decided under the lock: a bh_cpu_start that found the timer pending relies on this tick */
	spin_lock(&bh_watch_lock);
	for (i = 0; i < BH_MAX_CPUS && !any; i++)
		any = READ_ONCE(cpus[i].running);
	if (any && !watch_blocked)
		mod_timer(&bh_watch_timer, jiffies + HZ);
	spin_unlock(&bh_watch_lock);
}

/* After a start: run the watch if it is not running (it stops by itself once no CPU runs). */
static void bh_watch_arm(void)
{
	unsigned long flags;

	spin_lock_irqsave(&bh_watch_lock, flags);
	if (READ_ONCE(wedge_secs) && !watch_blocked && !timer_pending(&bh_watch_timer)) {
		bh_watch_timer.expires = jiffies + HZ;
		add_timer_on(&bh_watch_timer, 0);
	}
	spin_unlock_irqrestore(&bh_watch_lock, flags);
}

/* Stop the watch and keep it stopped (a stop, the module's exit), or let starts run it again. */
static void bh_watch_block(bool block)
{
	unsigned long flags;

	spin_lock_irqsave(&bh_watch_lock, flags);
	watch_blocked = block;
	spin_unlock_irqrestore(&bh_watch_lock, flags);
	if (block) {
		timer_delete_sync(&bh_watch_timer);
		timer_delete_sync(&bh_early_timer);
		hrtimer_cancel(&bh_early_hrtimer);
	}
}

/*
 * Debug: fault injection into the foreign kernel's NMI path early in a CPU's life, where a kernel that is not ready
 * for one loses the CPU or the VM (docs/debugging.md, "The run-time wedge watch"). debug_early_nmis=K sends each
 * running CPU K NMIs from its first host call seen off the host's boot IDT on: for XNU an application processor's
 * first console line in i386_init_slave, and CPU 0's first in i386_init, both long before the CPU first runs a user
 * thread. Each counts as a diagnostic NMI, so the foreign kernel's module claims it and logs where the CPU was (the
 * loader's D line); the next one waits until it is claimed, and one unclaimed 2 ms on is given up.
 *
 * A CPU is sampled every BH_EARLY_PERIOD_NS from Linux CPU 0 and sent one at a sample that finds it in the foreign
 * world, then after the recall's test (bh_cpu_send_nmi). One that lands in a host call after all is held there and
 * handed to Linux (world_asm.S), where bh_cpu_nmi claims it. Writable while the run goes (it starts at the write, or at
 * the next CPU start); once per start of a CPU; never during a stop. To aim at a later stretch of one CPU's life:
 * debug_early_nmis_cpu=N leaves the others alone, and debug_early_nmis_from=C arms a CPU only once its host-call count
 * has reached C (for XNU's CPU 0, whose early host calls are console lines in a fixed order, a count is a place in its
 * boot). Write these before debug_early_nmis.
 */
#define BH_EARLY_PERIOD_NS	250000
#define BH_EARLY_CLAIM		8	/* samples (2 ms) an NMI may stay unclaimed */
static unsigned int debug_early_nmis;
static bool early_ready;			/* both set up (bh_cpu_init): a write at insmod comes before */
static struct bh_early {
	bool armed;			/* a host call off the boot IDT was seen */
	unsigned int sent;		/* NMIs sent since the CPU's start */
	unsigned int waiting;		/* samples the last one has been pending (0: none pending) */
	unsigned int unclaimed;		/* given up: the first BH_EARLY_LINES are logged, then counted */
	unsigned int summed;		/* sent when the last summary was logged */
} early[BH_MAX_CPUS];
#define BH_EARLY_LINES		3	/* lines of each kind per CPU: hard-interrupt context, see bh_early_fire */

/* From any CPU: start the sampling on Linux CPU 0 (bh_early_kick runs there and starts the pinned hrtimer). */
static void bh_early_arm(void)
{
	unsigned long flags;

	spin_lock_irqsave(&bh_watch_lock, flags);
	if (READ_ONCE(early_ready) && READ_ONCE(debug_early_nmis) && !watch_blocked && !timer_pending(&bh_early_timer)) {
		bh_early_timer.expires = jiffies + 1;
		add_timer_on(&bh_early_timer, 0);
	}
	spin_unlock_irqrestore(&bh_watch_lock, flags);
}

static void bh_early_kick(struct timer_list *unused)
{
	if (!READ_ONCE(watch_blocked) && !hrtimer_active(&bh_early_hrtimer))
		hrtimer_start(&bh_early_hrtimer, ns_to_ktime(BH_EARLY_PERIOD_NS), HRTIMER_MODE_REL_PINNED_HARD);
}

static int bh_early_set(const char *val, const struct kernel_param *kp)
{
	int r = param_set_uint(val, kp);

	if (!r)
		bh_early_arm();
	return r;
}

static const struct kernel_param_ops bh_early_ops = {
	.set = bh_early_set,
	.get = param_get_uint,
};
module_param_cb(debug_early_nmis, &bh_early_ops, &debug_early_nmis, 0644);
MODULE_PARM_DESC(debug_early_nmis, "debug: NMIs sent to each foreign CPU from its first host call off the host's boot IDT on, each once the last is claimed (0: none)");
static int debug_early_nmis_cpu = -1;
module_param(debug_early_nmis_cpu, int, 0644);
MODULE_PARM_DESC(debug_early_nmis_cpu, "debug: debug_early_nmis only for this foreign CPU (-1: every one)");
static unsigned int debug_early_nmis_from;
module_param(debug_early_nmis_from, uint, 0644);
MODULE_PARM_DESC(debug_early_nmis_from, "debug: debug_early_nmis arms a CPU only once its host-call count has reached this (0: at its first host call off the host's boot IDT)");

/* Hard interrupt context on Linux CPU 0: takes no lock (the watch's tick holds bh_watch_lock without disabling them). */
static enum hrtimer_restart bh_early_fire(struct hrtimer *t)
{
	unsigned int k = READ_ONCE(debug_early_nmis);
	bool more = false;
	int i;

	for (i = 0; i < BH_MAX_CPUS && k; i++) {
		struct bh_early *e = &early[i];
		struct bh_world *w = &bh_worlds[i];
		u64 calls;

		if (!READ_ONCE(cpus[i].running) || READ_ONCE(cpus[i].stop))
			continue;
		if (e->sent >= k && !e->waiting) {
			/* done: one summary of the CPU's NMIs (the lines above stop after BH_EARLY_LINES) */
			if (e->sent != e->summed) {
				e->summed = e->sent;
				bh_logf("cpu %d: debug: %u early NMIs sent, %u never claimed (debug_early_nmis)", i, e->sent,
					e->unclaimed);
			}
			continue;
		}
		if (READ_ONCE(debug_early_nmis_cpu) >= 0 && READ_ONCE(debug_early_nmis_cpu) != i)
			continue;
		more = true;
		if (e->waiting) {
			if (atomic_read(&cpus[i].diag_pending) <= 0) {
				e->waiting = 0;
			} else if (++e->waiting > BH_EARLY_CLAIM) {
				e->waiting = 0;
				if (atomic_xchg(&cpus[i].diag_pending, 0) > 0 && ++e->unclaimed <= BH_EARLY_LINES)
					bh_logf("cpu %d: debug: early NMI %u was never claimed (debug_early_nmis)", i, e->sent);
			}
			continue;
		}
		calls = READ_ONCE(w->calls);
		if (!e->armed) {
			if (!calls || calls < READ_ONCE(debug_early_nmis_from) || bh_world_on_boot_idt(w))
				continue;
			e->armed = true;
			bh_logf("cpu %d: debug: early NMIs from host call %llu, the first seen off the host's boot IDT (debug_early_nmis)",
				i, calls);
		}
		if (!READ_ONCE(w->in_foreign) || !nmi_registered)
			continue;
		if (bh_cpu_send_nmi(i, calls, &cpus[i].diag_pending)) {
			e->sent++;
			e->waiting = 1;
			/*
			 * Hard interrupt context: a line for every NMI made this CPU the console's printer for everyone's
			 * lines, interrupts off, with thousands of NMIs (2026-12-07, Linux CPU 0 in hvc_console_print from
			 * here until the soft-lockup panic). The first three and the last are enough, with the summary
			 * above; the loader's D lines say where some of them landed.
			 */
			if (e->sent <= BH_EARLY_LINES || e->sent == k)
				bh_logf("cpu %d: debug: early NMI %u of %u sent to Linux CPU %d after host call %llu (debug_early_nmis)",
					i, e->sent, k, cpus[i].linux_cpu, calls);
		}
	}
	if (!more || READ_ONCE(watch_blocked))
		return HRTIMER_NORESTART;
	hrtimer_forward_now(t, ns_to_ktime(BH_EARLY_PERIOD_NS));
	return HRTIMER_RESTART;
}

/* The Linux CPUs that hosted CPUs run on now: Linux work that must not wait keeps off them (main.c, the trace thread). */
void bh_cpu_hosted(struct cpumask *mask)
{
	int i;

	cpumask_clear(mask);
	for (i = 0; i < BH_MAX_CPUS; i++)
		if (READ_ONCE(cpus[i].running))
			cpumask_set_cpu(READ_ONCE(cpus[i].linux_cpu), mask);
}

int bh_cpu_start(int cpu, int linux_cpu, const struct bh_world_start *st, bh_hostcall_fn fn)
{
	struct bh_cpu *c;
	struct task_struct *t;
	bool prepared;

	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return -EOPNOTSUPP;
	if (cpu < 0 || cpu >= BH_MAX_CPUS || (unsigned int)linux_cpu >= nr_cpu_ids || !cpu_online(linux_cpu))
		return -EINVAL;
	c = &cpus[cpu];
	if (READ_ONCE(c->running))
		return -EBUSY;
	if (c->thread && !c->prepared) {	/* a thread of this CPU that ended without a bh_cpu_stop_all */
		wait_for_completion(&c->done);
		t = bh_cpu_detach(c);
		bh_cpu_put_tasks(&t, 1);
		bh_cpu_drain_kicks(cpu, cpu + 1);
	}
	prepared = c->thread != NULL;
	/* kthread_bind fixed this thread's Linux CPU at preparation time. */
	if (prepared && c->linux_cpu != linux_cpu)
		return -EINVAL;
	if (!prepared && !bh_cpu_prepare(cpu, linux_cpu))
		return -ENOMEM;
	c->st = *st;
	c->fn = fn;
	c->linux_cpu = linux_cpu;
	c->stop = 0;
	c->kicked = 0;
	atomic_set(&c->nmi_pending, 0);
	c->wake_ns = ktime_get_ns();
	c->prepared = 0;
	memset(&early[cpu], 0, sizeof(early[cpu]));	/* debug_early_nmis: this start's */
	smp_wmb();					/* before the tick can see it running */
	WRITE_ONCE(c->running, 1);
	wake_up_process(c->thread);
	bh_logf("cpu %d: start on Linux CPU %d (thread was %s)", cpu, linux_cpu, prepared ? "prepared" : "just created");
	bh_watch_arm();
	bh_early_arm();
	return 0;
}
EXPORT_SYMBOL(bh_cpu_start);

int bh_stop_requested(int cpu)
{
	/* No legacy host call may continue under the interval provider. */
	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return 1;
	return READ_ONCE(cpus[cpu].stop);
}
EXPORT_SYMBOL(bh_stop_requested);

int bh_cpu_claim_recall_nmi(int cpu)
{
	return cpu >= 0 && cpu < BH_MAX_CPUS && atomic_dec_if_positive(&cpus[cpu].nmi_pending) >= 0;
}
EXPORT_SYMBOL(bh_cpu_claim_recall_nmi);

/*
 * From the CPU's own host-call handler: the host call that brought the NMI is the NMI's, which the watch discounts. A
 * software NMI that debug_hc_nmi (world.c) injected into a host call is claimed here too.
 */
int bh_cpu_claim_diag_nmi(int cpu)
{
	if (cpu < 0 || cpu >= BH_MAX_CPUS ||
	    (atomic_dec_if_positive(&cpus[cpu].diag_pending) < 0 && !bh_world_claim_dbg_nmi(cpu)))
		return 0;
	atomic_inc(&cpus[cpu].diag_forwarded);
	return 1;
}
EXPORT_SYMBOL(bh_cpu_claim_diag_nmi);

/*
 * NMI context, on any CPU, for every NMI Linux takes: claim one that bh_cpu_recall or the watch sent to a CPU that
 * turned out to be in Linux after all (it left the foreign world just then), and keep where it was for the log. Only
 * as many as were sent, so Linux's own NMIs (a backtrace request) still reach their handlers. Nothing here may take a
 * lock or log: the NMI may have interrupted either.
 */
static int bh_cpu_nmi(unsigned int type, struct pt_regs *regs)
{
	int me = smp_processor_id(), i;

	for (i = 0; i < BH_MAX_CPUS; i++) {
		struct bh_cpu *c = &cpus[i];

		if (READ_ONCE(c->linux_cpu) != me)
			continue;
		if (atomic_dec_if_positive(&c->nmi_pending) < 0 && atomic_dec_if_positive(&c->diag_pending) < 0 &&
		    !bh_world_claim_dbg_nmi(i))
			continue;
		c->nmi_ip = regs->ip;
		c->nmi_flags = regs->flags;
		smp_wmb();
		WRITE_ONCE(c->nmi_seen, c->nmi_seen + 1);
		return NMI_HANDLED;
	}
	return NMI_DONE;
}

/*
 * Send an NMI (the recall's, or the watch's diagnostic one: pending is the count its claim takes), if the CPU is still
 * where the samples saw it: in the foreign world with the same host-call count. Checked again right before the NMI,
 * with nothing of this CPU's in between (interrupts off): a CPU that has made a host call since is no longer wedged,
 * and one that is making one would only have the NMI held for Linux (world_asm.S). Returns whether it was sent.
 */
static bool bh_cpu_send_nmi(int i, u64 calls, atomic_t *pending)
{
	struct bh_cpu *c = &cpus[i];
	struct bh_world *w = &bh_worlds[i];
	unsigned long flags;
	bool sent = false;

	atomic_inc(pending);
	smp_mb__after_atomic();		/* the count before the NMI (its handler on that CPU reads it) and the check */
	local_irq_save(flags);
	if (READ_ONCE(w->calls) == calls && READ_ONCE(w->in_foreign)) {
		apic->send_IPI(c->linux_cpu, NMI_VECTOR);
		sent = true;
	}
	local_irq_restore(flags);
	if (!sent)
		atomic_dec_if_positive(pending);	/* never below 0: a Linux NMI may have been claimed meanwhile */
	return sent;
}

static bool bh_cpu_recall(int i, u64 calls)
{
	return bh_cpu_send_nmi(i, calls, &cpus[i].nmi_pending);
}

static atomic_t nmi_reports;	/* lines bh_cpu_report_nmi printed (bh_cpu_nmi_reports, for the self-test) */

unsigned int bh_cpu_nmi_reports(void)
{
	return atomic_read(&nmi_reports);
}

/* What bh_cpu_nmi saw since the last call (*seen: how many NMIs were reported already). */
static void bh_cpu_report_nmi(int i, unsigned int *seen)
{
	struct bh_cpu *c = &cpus[i];
	unsigned int n = READ_ONCE(c->nmi_seen);

	if (n == *seen)
		return;
	*seen = n;
	smp_rmb();
	atomic_inc(&nmi_reports);
	bh_logf("cpu %d: an NMI found Linux CPU %d in Linux, at %pS with interrupts %s", i, c->linux_cpu,
		(void *)c->nmi_ip, (c->nmi_flags & X86_EFLAGS_IF) ? "on" : "off");
}

/* Ask every running CPU that has not been asked yet: also one that another CPU started after the stop began. */
static void bh_cpu_ask_stop(void)
{
	int i;

	for (i = 0; i < BH_MAX_CPUS; i++) {
		if (!READ_ONCE(cpus[i].running) || READ_ONCE(cpus[i].stop))
			continue;
		WRITE_ONCE(cpus[i].stop, 1);
		bh_kick(i);
	}
}

/* bh_cpu_stop_all's view of each CPU while it waits (one stop at a time: the modules' exit, the self-test) */
static struct bh_stop_view {
	u64 calls;			/* host-call count at the last sample */
	unsigned int quiet;		/* samples in a row (a second or more apart) in the foreign world without a host call */
	unsigned int nmis, seen;	/* recall NMIs sent; NMIs bh_cpu_nmi reported */
	bool back;
} views[BH_MAX_CPUS];

/* One sample of CPU i, which has not ended yet: recall it if it has been wedged in the foreign world long enough. */
static void bh_cpu_sample(int i, unsigned long t0, unsigned int waits)
{
	struct bh_stop_view *v = &views[i];
	struct bh_world *w = &bh_worlds[i];
	unsigned int limit = READ_ONCE(recall_secs);
	u64 now = READ_ONCE(w->calls);
	bool foreign = READ_ONCE(w->in_foreign), moved = now != v->calls;

	bh_cpu_report_nmi(i, &v->seen);
	if (moved || !foreign)
		v->quiet = 0;	/* making host calls (the next one ends its run), or in one in Linux: no NMI */
	else
		v->quiet++;
	v->calls = now;
	if (nmi_registered && limit && v->nmis < BH_RECALL_NMIS && v->quiet >= (v->nmis ? BH_RECALL_INTERVAL : limit)) {
		unsigned int quiet = v->quiet;

		v->quiet = 0;
		if (bh_cpu_recall(i, now)) {
			v->nmis++;
			bh_logf("cpu %d: in the foreign world and no host call for %u s, %u ms after the stop: sent an NMI to Linux CPU %d",
				i, quiet, jiffies_to_msecs(jiffies - t0), cpus[i].linux_cpu);
		} else {
			bh_logf("cpu %d: moved just before its recall NMI: not sent", i);
		}
	} else if (waits % 10 == 0) {
		bh_logf("cpu %d: still not back %u s after the stop (%s), waiting", i, jiffies_to_msecs(jiffies - t0) / 1000,
			!foreign ? "in Linux, in a host call" : moved ? "in the foreign world, making host calls" :
			"in the foreign world, making no host calls");
	}
}

/* CPU i's thread has ended: once. */
static void bh_cpu_back(int i, unsigned long t0)
{
	struct bh_stop_view *v = &views[i];

	if (v->back)
		return;
	v->back = true;
	bh_cpu_report_nmi(i, &v->seen);	/* a recall NMI, or the watch's last one, that found it in Linux */
	if (v->nmis)
		bh_logf("cpu %d: back after %u NMI(s), %u ms after the stop", i, v->nmis, jiffies_to_msecs(jiffies - t0));
	atomic_set(&cpus[i].nmi_pending, 0);	/* an NMI still on its way is unknown to Linux, which only logs it */
	atomic_set(&cpus[i].diag_pending, 0);	/* the same for the watch's last one; its view is forgotten at the end */
}

void bh_cpu_stop_all(void)
{
	struct task_struct *gone[BH_MAX_CPUS];
	unsigned long t0 = jiffies;
	unsigned int waits = 0;
	int i, n = 0;

	/* The bound BSP uses the interval's acknowledged recall. */
	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL)) {
#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
		fki_x86_stop_first();
#endif
		return;
	}

	/* the watch first: it and the recall never act on a CPU at the same time */
	bh_watch_block(true);
	memset(views, 0, sizeof(views));
	/*
	 * The NMI count from where the watch's reports end (its timer is stopped, so that count no longer moves, and it is
	 * never above nmi_seen): a diagnostic NMI sent at its last tick, which only its next tick would have reported, is
	 * reported by the stop if it found the CPU in Linux.
	 */
	for (i = 0; i < BH_MAX_CPUS; i++) {
		views[i].calls = READ_ONCE(bh_worlds[i].calls);
		views[i].seen = wviews[i].seen;
	}
	/* A thread prepared but never started is parked in kthread_create (not running): wake it with stop set, so it
	 * leaves at its entry and its done completes; bh_cpu_ask_stop below only sees running CPUs. */
	for (i = 0; i < BH_MAX_CPUS; i++) {
		if (READ_ONCE(cpus[i].thread) && READ_ONCE(cpus[i].prepared)) {
			WRITE_ONCE(cpus[i].stop, 1);
			cpus[i].prepared = 0;
			cpus[i].wake_ns = ktime_get_ns();
			wake_up_process(cpus[i].thread);
		}
	}
	/*
	 * Until no CPU is left (one that is still running may start another, BERINGIA_CALL_CPU_START). Every CPU that
	 * has not ended is sampled each second, not only the one being waited for: one CPU may be stuck in a host call
	 * in Linux, which no NMI helps, while another is wedged in the foreign world and needs its recall now.
	 */
	for (;;) {
		int first = -1;

		bh_cpu_ask_stop();
		for (i = 0; i < BH_MAX_CPUS; i++) {
			if (!READ_ONCE(cpus[i].thread))
				continue;
			if (completion_done(&cpus[i].done))
				bh_cpu_back(i, t0);
			else if (first < 0)
				first = i;
		}
		if (first < 0)
			break;
		if (wait_for_completion_timeout(&cpus[first].done, HZ))
			continue;	/* that one ended: look at all of them again, a sample comes a full second later */
		waits++;
		for (i = 0; i < BH_MAX_CPUS; i++)
			if (READ_ONCE(cpus[i].thread) && !completion_done(&cpus[i].done))
				bh_cpu_sample(i, t0, waits);
	}
	/*
	 * Every CPU is back, so none can start, kick or arm anything now. A timer could still fire (it kicks, and its
	 * fire function is the foreign-kernel module's, which is unloading), a kick from elsewhere (the loader's dump
	 * and shutdown parameters) could still hold a thread, and a kick's interrupt could still be queued.
	 */
	for (i = 0; i < BH_MAX_CPUS; i++)
		if (cpus[i].thread)
			gone[n++] = bh_cpu_detach(&cpus[i]);
	bh_cpu_put_tasks(gone, n);
	if (n)
		bh_cpu_drain_kicks(0, BH_MAX_CPUS);
	/* a later run is watched afresh: nothing it saw before the stop (a reported CPU) carries over */
	for (i = 0; i < BH_MAX_CPUS; i++)
		bh_watch_forget(i, READ_ONCE(bh_worlds[i].calls));
	bh_watch_block(false);
}
EXPORT_SYMBOL(bh_cpu_stop_all);

void bh_yield(void)
{
	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return;
	preempt_enable();
	local_irq_enable();
	cond_resched();
	local_irq_disable();
	preempt_disable();
}
EXPORT_SYMBOL(bh_yield);

/*
 * The interrupt itself makes the foreign kernel look at its pending word (it exits to Linux for it); here only the csd
 * is released for the next sender (the kernel has already unlocked it before calling this).
 */
static void bh_kick_ipi(void *info)
{
	struct bh_cpu *c = info;

	atomic_set_release(&c->kick_inflight, 0);
}

void bh_kick(int cpu)
{
	struct bh_cpu *c;
	struct task_struct *t;

	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return;
	c = &cpus[cpu];
	WRITE_ONCE(c->kicked, 1);
	smp_mb();			/* the kick before the look at polling; bh_idle_poll sets polling, then looks */
	rcu_read_lock();		/* the stop clears the thread, then waits for RCU before it lets the task go */
	t = READ_ONCE(c->thread);
	/*
	 * No CPU, or it slept in bh_idle: woken, it returns and looks. Otherwise it is running: in the foreign world it
	 * would only see its pending word at its next interrupt (the host tick, up to 1/HZ away). Interrupt its Linux CPU
	 * now. Several CPUs may kick the same one at once, and smp_call_function_single_async() lets only one caller use
	 * a csd (two would queue it twice and make its CPU's call list a cycle): the first sender claims it, and the
	 * others rely on that interrupt, which is still to come (the flag is cleared on the target, before it returns to
	 * the foreign kernel and reads its pending word).
	 */
	if (t && !wake_up_process(t) && !READ_ONCE(c->polling) && READ_ONCE(c->running) &&
	    c->linux_cpu != raw_smp_processor_id() &&
	    !atomic_xchg(&c->kick_inflight, 1) && smp_call_function_single_async(c->linux_cpu, &c->kick_csd))
		atomic_set(&c->kick_inflight, 0);
	rcu_read_unlock();
}
EXPORT_SYMBOL(bh_kick);

/*
 * Polling before sleeping in bh_idle, as KVM's halt polling does. A hosted CPU that sleeps in Linux takes a scheduler
 * wakeup to come back, and in a VM also the hypervisor's wakeup of its halted virtual CPU: tens to hundreds of
 * microseconds. XNU hands work from CPU to CPU all the time (a thread made runnable on another CPU, a TLB shootdown),
 * and with 6 and 8 hosted CPUs, more of them idle at any moment, Chrome scrolled at half the rate of 4 and answered
 * Page Down in 95-134 ms instead of 50 (docs/current-issues.md, Performance). So an idle CPU first spins, for up to its
 * window, watching for what would end its sleep, and for Linux wanting the CPU. The window grows (doubling, up to
 * idle_poll_us) after a sleep that a wakeup ended within idle_poll_us, and halves after a longer one, so a CPU that
 * stays idle soon polls hardly at all; its cost shows in Linux as busy time. 0: never poll, the default: with a 200 us
 * window the 8-CPU scroll came back to 31 a second, but 4 CPUs, the default count, answered Page Down in 80 ms instead
 * of 50 (one run each, T17).
 */
static unsigned int idle_poll_us;
module_param(idle_poll_us, uint, 0644);
MODULE_PARM_DESC(idle_poll_us, "longest poll for a wakeup before an idle foreign CPU sleeps, in microseconds (0: none)");
#define BH_POLL_START_US	10	/* the window after a short sleep, from no window */

static bool bh_idle_ready(struct bh_cpu *c, u64 now, bh_u64 tsc_deadline, const volatile unsigned int *wake)
{
	return READ_ONCE(c->kicked) || READ_ONCE(c->stop) || (wake && *wake) || (tsc_deadline && now >= tsc_deadline);
}

/* Interrupts and preemption on. Whether something ended the poll that should end the idle wait. */
static bool bh_idle_poll(struct bh_cpu *c, bh_u64 tsc_deadline, const volatile unsigned int *wake)
{
	u64 end = rdtsc() + c->poll_cycles;
	bool ready = false;

	WRITE_ONCE(c->polling, 1);
	smp_mb();			/* polling before the look at kicked; bh_kick sets kicked, then looks at polling */
	for (;;) {
		u64 now = rdtsc();

		ready = bh_idle_ready(c, now, tsc_deadline, wake);
		if (ready || now >= end || need_resched())
			break;
		cpu_relax();
	}
	WRITE_ONCE(c->polling, 0);
	return ready;
}

void bh_idle(int cpu, bh_u64 tsc_deadline, const volatile unsigned int *wake)
{
	struct bh_cpu *c;
	u64 max, slept;

	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return;
	c = &cpus[cpu];
	max = (u64)READ_ONCE(idle_poll_us) * tsc_khz / 1000;
	WRITE_ONCE(c->idling, 1);
	preempt_enable();
	local_irq_enable();
	c->poll_cycles = min(c->poll_cycles, max);
	if (c->poll_cycles && bh_idle_poll(c, tsc_deadline, wake))
		goto out;
	slept = rdtsc();
	for (;;) {
		u64 now = rdtsc();
		ktime_t t;

		set_current_state(TASK_INTERRUPTIBLE);
		if (READ_ONCE(c->kicked) || READ_ONCE(c->stop) || (wake && *wake) || (tsc_deadline && now >= tsc_deadline))
			break;
		/*
		 * Bounded wait: never park this CPU indefinitely. The foreign kernel idles through us and, especially
		 * before its timer is wired up, nothing would kick it — it would stall here with interrupts off.
		 * Wake within ~4 ms so it can make progress and check for pending work.
		 */
		if (tsc_deadline && now < tsc_deadline) {
			t = ns_to_ktime(tsc_to_ns(tsc_deadline - now));
			schedule_hrtimeout_range(&t, 20000, HRTIMER_MODE_REL);
		} else if (!tsc_deadline) {
			t = ns_to_ktime(tsc_to_ns(tsc_khz * 4ULL));	/* tsc_khz cycles = 1 ms */
			schedule_hrtimeout_range(&t, 20000, HRTIMER_MODE_REL);
			break;	/* bounded wait elapsed: return to the foreign kernel */
		} else {
			break;	/* deadline passed */
		}
	}
	if (max) {
		/* a wakeup soon after it slept: a poll that long would have caught it; a long sleep: poll less */
		slept = rdtsc() - slept;
		if (slept <= max)
			c->poll_cycles = c->poll_cycles ? min(c->poll_cycles * 2, max) :
				min(max, (u64)BH_POLL_START_US * tsc_khz / 1000);
		else
			c->poll_cycles /= 2;
	}
out:
	__set_current_state(TASK_RUNNING);
	WRITE_ONCE(c->kicked, 0);
	local_irq_disable();
	preempt_disable();
	WRITE_ONCE(c->idling, 0);
}
EXPORT_SYMBOL(bh_idle);

static enum hrtimer_restart bh_timer_fn(struct hrtimer *t)
{
	struct bh_cpu *c = container_of(t, struct bh_cpu, timer);
	int cpu = c - cpus;
	void (*fire)(int) = READ_ONCE(c->fire);

	if (fire)
		fire(cpu);
	bh_kick(cpu);
	return HRTIMER_NORESTART;
}

void bh_timer_set(int cpu, bh_u64 tsc_deadline, void (*fire)(int cpu))
{
	struct bh_cpu *c;
	u64 now;

	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return;
	c = &cpus[cpu];
	now = rdtsc();
	hrtimer_try_to_cancel(&c->timer);
	if (!tsc_deadline)
		return;
	WRITE_ONCE(c->fire, fire);
	hrtimer_start(&c->timer, ns_to_ktime(tsc_deadline > now ? tsc_to_ns(tsc_deadline - now) : 0),
		      HRTIMER_MODE_REL_PINNED_HARD);
}
EXPORT_SYMBOL(bh_timer_set);

int bh_cpu_init(void)
{
	int i;

	/* The Linux-owned interval already provides recall and hotplug. */
	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return -EOPNOTSUPP;
	for (i = 0; i < BH_MAX_CPUS; i++) {
		hrtimer_setup(&cpus[i].timer, bh_timer_fn, CLOCK_MONOTONIC, HRTIMER_MODE_REL_PINNED_HARD);
		INIT_CSD(&cpus[i].kick_csd, bh_kick_ipi, &cpus[i]);
		cpus[i].linux_cpu = -1;		/* bh_cpu_nmi: no CPU of Linux's until bh_cpu_start */
	}
	timer_setup(&bh_watch_timer, bh_watch_tick, TIMER_PINNED);
	timer_setup(&bh_early_timer, bh_early_kick, TIMER_PINNED);
	hrtimer_setup(&bh_early_hrtimer, bh_early_fire, CLOCK_MONOTONIC, HRTIMER_MODE_REL_PINNED_HARD);
	WRITE_ONCE(early_ready, true);
	/* Without it an NMI that finds the CPU in Linux is unknown to Linux, which may panic on one: no recall then. */
	/* named per instance: unregistering removes the first handler of that name, which must be this module's own */
	nmi_registered = !register_nmi_handler(NMI_LOCAL, bh_cpu_nmi, 0, BH_NAME);
	if (!nmi_registered)
		bh_log("could not register an NMI handler: a foreign CPU that does not stop cannot be recalled");
	/* Every AP's thread now, so no CPU_START creates one (boot.sh passes the loader's placement). */
	if (bh_ncpus_param > 1 && bh_first_linux_cpu < nr_cpu_ids) {
		unsigned int i;
		int n = 0;

		for (i = 1; i < BH_MAX_CPUS && i < bh_ncpus_param && i < nr_cpu_ids - bh_first_linux_cpu; i++)
			if (bh_cpu_prepare((int)i, (int)(bh_first_linux_cpu + i)))
				n++;
		if (n)
			bh_logf("cpu: %d AP thread(s) prepared at load (ncpus %u, first Linux CPU %u)", n, bh_ncpus_param,
				bh_first_linux_cpu);
	}
	return 0;
}

void bh_cpu_exit(void)
{
	int i;

	bh_watch_block(true);
	if (nmi_registered)
		unregister_nmi_handler(NMI_LOCAL, BH_NAME);
	nmi_registered = false;
	for (i = 0; i < BH_MAX_CPUS; i++)
		hrtimer_cancel(&cpus[i].timer);
}
