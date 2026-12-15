// SPDX-License-Identifier: GPL-2.0-only
/* Candidate x86 FKI counter provider. Admission must precede publication of
 * the clock; CPU/world-switch and cross-CPU clock qualification are separate. */
#include "fki.h"
#include "fki_internal.h"
#include "fki_x86_clock.h"
#include <linux/timekeeping.h>
#include <linux/atomic.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/compiler.h>
#include <linux/preempt.h>
#include <linux/irqflags.h>
#include <linux/interrupt.h>
#include <linux/ktime.h>
#include <linux/clocksource.h>
#include <linux/math64.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <asm/tsc.h>

/* FKI counter reads remain lockless. Only Linux-owned private bootstrap
 * and calendar operations take this lock. A legacy root has no release API.
 * A BSP worker owns one generation until its final interval drains.
 */
static unsigned int counter_mode;
static DEFINE_RAW_SPINLOCK(clock_lock);
static struct fki_x86_clock_descriptor raw_clock;
static u64 retired_generation;
static struct {
	struct fki_bsp_clock anchor;
	struct task_struct *owner;
	unsigned int cpu;
	u32 raw_scale;
	u8 source_seq;
	u64 last_cycles, last_raw;
	int failure;
} bsp;

static_assert(sizeof(struct fki_bsp_clock) == 64);
static_assert(offsetof(struct fki_bsp_clock, tsc_base) == sizeof(raw_clock));
static_assert(offsetof(struct fki_bsp_clock, magic) == 48);
static_assert(offsetof(struct fki_bsp_clock, scale) == 56);

/* Sample the BSP epoch at exactly the same cycle as the nanotime base.
 * A legacy bind retains its RAW-only epoch.
 */
static int raw_bind_locked(u64 generation, const struct system_time_snapshot *snap,
			   struct fki_x86_clock_descriptor *out)
{
	if (!generation || !out)
		return -EINVAL;
	if (fki_counter_frequency() != NSEC_PER_SEC)
		return -ENODEV;
	if (generation <= retired_generation ||
	    (raw_clock.generation && raw_clock.generation != generation))
		return -ESTALE;
	if (bsp.failure)
		return bsp.failure;
	if (!raw_clock.generation) {
		raw_clock.version = FKI_CLOCK_DESCRIPTOR_VERSION;
		raw_clock.mode = FKI_CLOCK_HOST_RAW_NS;
		raw_clock.generation = generation;
		raw_clock.raw_epoch_ns = snap ? (u64)snap->monoraw : ktime_get_raw_ns();
	}
	*out = raw_clock;
	return 0;
}

int fki_clock_host_raw_bind(u64 generation, struct fki_x86_clock_descriptor *out)
{
	guard(raw_spinlock_irqsave)(&clock_lock);
	return raw_bind_locked(generation, NULL, out);
}

/* timekeeping.c samples cycles and monoraw under one sequence counter.
 * Only clocksource_tsc has the required identity and 64-bit ordered RDTSC
 * read. In particular, kvm-clock and tsc-early do not qualify. Monterey
 * itself uses LFENCE/RDTSC. Check the actual bound CPU.
 */
static int bsp_snapshot(unsigned int cpu, clockid_t id, struct system_time_snapshot *snap,
			u32 khz)
{
	u64 before, after;

	if (cpu != smp_processor_id())
		return -EXDEV;
	if (fki_counter_frequency() != NSEC_PER_SEC)
		return -ENODEV;
	if (!this_cpu_has(X86_FEATURE_TSC) || !this_cpu_has(X86_FEATURE_CONSTANT_TSC) ||
	    !this_cpu_has(X86_FEATURE_NONSTOP_TSC) || !this_cpu_has(X86_FEATURE_LFENCE_RDTSC) ||
	    !khz || check_tsc_unstable())
		return -EOPNOTSUPP;

	before = rdtsc_ordered();
	ktime_get_snapshot_id(id, snap);
	after = rdtsc_ordered();
	if (!snap->valid || snap->cs_id != CSID_X86_TSC)
		return -EOPNOTSUPP;
	if (!snap->cycles || snap->cycles < before || snap->cycles > after ||
	    snap->monoraw < 0 || khz != READ_ONCE(tsc_khz) || check_tsc_unstable())
		return -ERANGE;
	return 0;
}

int fki_clock_bsp_bind(u64 generation, unsigned int cpu, struct fki_bsp_clock *out)
{
	struct fki_x86_clock_descriptor descriptor;
	struct system_time_snapshot snap = {};
	struct fki_bsp_clock pair = {};
	u32 khz, mult, shift;
	u64 raw_scale, error;
	int rc;

	if (!generation || !out)
		return -EINVAL;
	if (!in_task() || !preemptible() || irqs_disabled())
		return -EBUSY;
	guard(raw_spinlock_irqsave)(&clock_lock);
	if (raw_clock.generation)
		return -EBUSY;
	khz = READ_ONCE(tsc_khz);
	rc = bsp_snapshot(cpu, CLOCK_MONOTONIC_RAW, &snap, khz);
	if (rc)
		return rc;
	pair.tsc_hz = (u64)khz * 1000;
	/* Monterey tsc.h SLOW_TSC_THRESHOLD. Only shift zero is admitted. */
	if (pair.tsc_hz <= 1000067800ULL)
		return -EOPNOTSUPP;
	pair.scale = div64_u64((u64)NSEC_PER_SEC << 32, pair.tsc_hz);
	/* Mirror clocksource_register_khz() for Linux's 64-bit TSC, whose
	 * conversion range is capped at 600 s. Express the RAW multiplier
	 * in Q32 too. Refuse relative scale error above one part per million.
	 */
	clocks_calc_mult_shift(&mult, &shift, khz, NSEC_PER_MSEC, 600 * 1000);
	if (!shift || shift > 32 || !mult)
		return -ERANGE;
	raw_scale = (u64)mult << (32 - shift);
	if (raw_scale > U32_MAX || !pair.scale)
		return -ERANGE;
	error = raw_scale > pair.scale ? raw_scale - pair.scale : pair.scale - raw_scale;
	if (error * 1000000 > raw_scale)
		return -ERANGE;

	rc = raw_bind_locked(generation, &snap, &descriptor);
	if (rc)
		return rc;
	pair.version = descriptor.version;
	pair.mode = descriptor.mode;
	pair.generation = descriptor.generation;
	pair.raw_epoch_ns = descriptor.raw_epoch_ns;
	pair.tsc_base = snap.cycles;
	pair.raw_base_ns = snap.monoraw;
	pair.magic = 0x584e55434c4f434bULL; /* XNUCLOCK */
	bsp.anchor = pair;
	bsp.owner = current;
	bsp.cpu = cpu;
	bsp.source_seq = snap.cs_was_changed_seq;
	bsp.raw_scale = raw_scale;
	bsp.last_cycles = snap.cycles;
	bsp.last_raw = snap.monoraw;
	*out = pair;
	return 0;
}

/* Validate the immutable calibration at every Linux boundary. A change
 * away from TSC and back also changes cs_was_changed_seq. A realtime
 * adjustment alone need not invalidate RAW. Remember the first failure.
 */
static int bsp_observe(clockid_t id, struct system_time_snapshot *snap)
{
	const struct fki_bsp_clock *a = &bsp.anchor;
	u64 ticks, ns, predicted;
	int rc;

	if (bsp.failure)
		return bsp.failure;
	rc = bsp_snapshot(bsp.cpu, id, snap, div_u64(a->tsc_hz, 1000));
	if (!rc && snap->cs_was_changed_seq != bsp.source_seq)
		rc = -ESTALE;
	if (!rc && (snap->cycles < bsp.last_cycles || (u64)snap->monoraw < bsp.last_raw))
		rc = -ERANGE;
	if (!rc) {
		ticks = snap->cycles - a->tsc_base;
		ns = (u64)snap->monoraw - a->raw_base_ns;
		/* Subtraction of two integer RAW samples can contribute one
		 * extra ns from their fractional parts. Use the full product.
		 */
		predicted = mul_u64_u32_shr(ticks, bsp.raw_scale, 32);
		if (ns < predicted || ns - predicted > 1)
			rc = -ERANGE;
	}
	if (rc) {
		bsp.failure = rc;
		return rc;
	}
	bsp.last_cycles = snap->cycles;
	bsp.last_raw = snap->monoraw;
	return 0;
}

int fki_clock_bsp_check(u64 generation, unsigned int cpu)
{
	struct system_time_snapshot snap = {};

	if (!in_task() || !preemptible() || irqs_disabled())
		return -EBUSY;
	guard(raw_spinlock_irqsave)(&clock_lock);
	if (!generation || generation != bsp.anchor.generation)
		return -ESTALE;
	if (bsp.owner != current || bsp.cpu != cpu)
		return -EPERM;
	return bsp_observe(CLOCK_MONOTONIC_RAW, &snap);
}

int fki_clock_bsp_unbind(u64 generation)
{
	guard(raw_spinlock_irqsave)(&clock_lock);
	if (!generation || generation != bsp.anchor.generation)
		return -ESTALE;
	if (bsp.owner != current)
		return -EPERM;
	retired_generation = generation;
	memset(&bsp, 0, sizeof(bsp));
	memset(&raw_clock, 0, sizeof(raw_clock));
	return 0;
}

int fki_x86_clock_admit(void)
{
 /* Linux owns clocksource selection, stability and raw timekeeping. */
 smp_store_release(&counter_mode, FKI_CLOCK_HOST_RAW_NS);
 return 0;
}
void fki_x86_clock_reset(void)
{
 guard(raw_spinlock_irqsave)(&clock_lock);
 /* Do not rebase the retained root instance when native admission closes. */
 smp_store_release(&counter_mode, 0);
}
fki_u64 fki_counter_frequency(void)
{
 return smp_load_acquire(&counter_mode) == FKI_CLOCK_HOST_RAW_NS ?
        1000000000ULL : 0;
}
fki_u64 fki_counter(void)
{
 /* Linux-owned context only. Foreign XNU uses the guarded exec reader. */
 return ktime_get_raw_ns();
}

/* Capture UTC and RAW from one Linux timekeeper/clocksource observation.
 * Caller is ordinary Linux bootstrap context; the output is host-owned.
 * Neither a foreign import nor an authorization to enter another world.
 * Both raw endpoints describe the actual same-cycle snapshot. */
static_assert(sizeof(struct fki_x86_calendar_pair)==48);
static_assert(offsetof(struct fki_x86_calendar_pair,generation)==8);
static_assert(offsetof(struct fki_x86_calendar_pair,utc_sec)==32);
int fki_clock_host_calendar_snapshot(u64 generation,
 struct fki_x86_calendar_pair *out)
{
 struct fki_x86_calendar_pair value = {};
 struct system_time_snapshot snap = {};
 struct timespec64 utc;
 int rc;
 if (!generation || !out) return -EINVAL;
 if (!in_task() || !preemptible() || irqs_disabled()) return -EBUSY;
 guard(raw_spinlock_irqsave)(&clock_lock);
 if (fki_counter_frequency()!=NSEC_PER_SEC || !raw_clock.generation) return -ENODEV;
 if (raw_clock.generation!=generation) return -ESTALE;
 if (bsp.owner) {
  if (bsp.owner != current) return -EPERM;
  rc = bsp_observe(CLOCK_REALTIME, &snap);
  if (rc) return rc;
 } else {
  ktime_get_snapshot_id(CLOCK_REALTIME,&snap);
 }
 if (!snap.valid || snap.monoraw<0 || snap.systime<0 ||
     (u64)snap.monoraw<raw_clock.raw_epoch_ns) return -ERANGE;
 utc=ktime_to_timespec64(snap.systime);
 if (utc.tv_sec<0 || utc.tv_nsec<0 || utc.tv_nsec>=NSEC_PER_SEC)
  return -ERANGE;
 if (fki_counter_frequency()!=1000000000ULL) return -ENODEV;
 value.version=FKI_CALENDAR_VERSION;
 value.mode=FKI_CLOCK_HOST_RAW_NS;
 value.generation=generation;
 value.before_raw_ns=value.after_raw_ns=(u64)snap.monoraw;
 value.utc_sec=utc.tv_sec;
 value.utc_nsec=utc.tv_nsec;
 *out=value;
 return 0;
}
