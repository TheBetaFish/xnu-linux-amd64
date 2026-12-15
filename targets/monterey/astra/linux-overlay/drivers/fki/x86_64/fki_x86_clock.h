/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FKI_X86_CLOCK_H
#define FKI_X86_CLOCK_H
/* The HOST_RAW_NS clock provider's own declarations (fki_x86_clock.c),
 * moved unchanged out of fki_x86_exec.h so that the clock builds without the
 * execution provider: in the fki.ko module form and in drivers/fki alike.
 * fki_x86_exec.h includes this header; nothing is declared twice. */
#include <linux/types.h>
/* Private explicit clock domain, fixed for one memory generation. */
#define FKI_CLOCK_DESCRIPTOR_VERSION 2U
#define FKI_CLOCK_HOST_RAW_NS 2U
struct fki_x86_clock_descriptor {
 u32 version, mode;
 u64 generation, raw_epoch_ns;
};
/* Private copied calendar data, not a callable foreign service. */
#define FKI_CALENDAR_VERSION 1U
struct fki_x86_calendar_pair {
 u32 version, mode;
 u64 generation, before_raw_ns, after_raw_ns;
 s64 utc_sec;
 u32 utc_nsec, reserved;
};
int fki_clock_host_calendar_snapshot(u64 generation,
 struct fki_x86_calendar_pair *out);
/* Host-owned bind precedes the foreign interval. */
int fki_clock_host_raw_bind(u64 generation,struct fki_x86_clock_descriptor *out);

/* Monterey's private bootstrap slot, populated in Linux before publish.
 * Little endian. HOST_RAW_NS and the paired TSC frequency have distinct units.
 * The first 24 bytes match the generation-scoped clock descriptor.
 */
struct fki_bsp_clock {
	u32 version, mode;
	u64 generation, raw_epoch_ns;
	u64 tsc_base, raw_base_ns, tsc_hz, magic;
	u32 scale, shift;
};

int fki_clock_bsp_bind(u64 generation, unsigned int cpu, struct fki_bsp_clock *out);
int fki_clock_bsp_check(u64 generation, unsigned int cpu);
/* The same worker releases this generation only after its MM has closed. */
int fki_clock_bsp_unbind(u64 generation);
#endif
