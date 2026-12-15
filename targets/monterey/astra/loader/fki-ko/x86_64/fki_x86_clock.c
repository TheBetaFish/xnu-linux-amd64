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
/* FKI counter units are nanoseconds, not a physical TSC frequency. */
static unsigned int counter_mode;
/* Root-only instances currently have no admitted teardown. This epoch is
 * immutable for the complete instance lifetime, including a failed entry. */
static unsigned int raw_clock_state;
static struct fki_x86_clock_descriptor raw_clock;
/* Private Linux-owned preparation; never a native foreign import. */
int fki_clock_host_raw_bind(u64 generation, struct fki_x86_clock_descriptor *out)
{
 struct fki_x86_clock_descriptor value;
 if (!generation || !out)
  return -EINVAL;
 if (fki_counter_frequency() != 1000000000ULL)
  return -ENODEV;
 if (smp_load_acquire(&raw_clock_state) != 2) {
  if (cmpxchg(&raw_clock_state, 0, 1) != 0)
   return -EAGAIN;
  value.version = FKI_CLOCK_DESCRIPTOR_VERSION;
  value.mode = FKI_CLOCK_HOST_RAW_NS;
  value.generation = generation;
  value.raw_epoch_ns = ktime_get_raw_ns();
  raw_clock = value;
  smp_store_release(&raw_clock_state, 2);
 }
 if (raw_clock.generation != generation)
  return -ESTALE;
 *out = raw_clock;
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
 if (!generation || !out) return -EINVAL;
 if (!in_task() || !preemptible() || irqs_disabled()) return -EBUSY;
 if (fki_counter_frequency()!=1000000000ULL ||
     smp_load_acquire(&raw_clock_state)!=2) return -ENODEV;
 if (raw_clock.generation!=generation) return -ESTALE;
 ktime_get_snapshot_id(CLOCK_REALTIME,&snap);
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
