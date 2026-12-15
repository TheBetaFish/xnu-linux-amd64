/*
 * Copyright (c) 2026 Beringia contributors. All rights reserved.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_START@
 *
 * This file contains Original Code and/or Modifications of Original Code
 * as defined in and that are subject to the Apple Public Source License
 * Version 2.0 (the 'License'). You may not use this file except in
 * compliance with the License. The rights granted to you under the License
 * may not be used to create, or enable the creation or redistribution of,
 * unlawful or unlicensed copies of an Apple operating system, or to
 * circumvent, violate, or enable the circumvention or violation of, any
 * terms of an Apple operating system software license agreement.
 *
 * Please obtain a copy of the License at
 * http://www.opensource.apple.com/apsl/ and read it before using this file.
 *
 * The Original Code and all software distributed under the License are
 * distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
 * EXPRESS OR IMPLIED, AND APPLE HEREBY DISCLAIMS ALL SUCH WARRANTIES,
 * INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR NON-INFRINGEMENT.
 * Please see the License for the specific language governing rights and
 * limitations under the License.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_END@
 */
/*
 * BERINGIA: XNU hosted inside Linux (https://github.com/cxgreat2014/Beringia).
 *
 * When the loader sets beringia_hook before entering vstart, this kernel runs as a guest of the Linux host in the
 * same CPU privilege level: it owns its page tables, descriptor tables and MSRs while it runs (the host switches them),
 * but hardware it would normally program (LAPIC, IOAPIC, serial ports, MTRRs, ACPI) belongs to Linux. The hosted paths
 * are all guarded by beringia_hosted(); with beringia_hook == 0 the kernel behaves as stock XNU.
 */
#ifndef _BERINGIA_HOSTED_H_
#define _BERINGIA_HOSTED_H_

#include <stdint.h>
#include <stdbool.h>
#include <beringia/abi.h>

extern uint64_t beringia_hook;
extern struct beringia_shared beringia_shared;

static inline bool
beringia_hosted(void)
{
	return beringia_hook != 0;
}

/* This CPU's host index: the host keeps it in IA32_TSC_AUX while XNU runs (valid before %gs is set up). */
static inline unsigned int
beringia_cpu(void)
{
	uint32_t aux;

	/* XNULINUX: the host trampoline also reads IA32_TSC_AUX with RDTSCP.
	 * EDX:EAX receive the unused timestamp. The low 16 bits of ECX
	 * identify this hosted CPU before its per-CPU segment is available. */
	__asm__ volatile ("rdtscp" : "=c"(aux) : : "rax", "rdx");
	return aux & 0xffffU;
}

long beringia_call(unsigned long nr, unsigned long a1, unsigned long a2);
/* A hosted CPU's every NMI, from idt64_nmi: where (bit 0: user mode) is where the CPU was. */
void beringia_nmi(uint64_t where);
void beringia_console_putc(char c);
void beringia_console_write(const char *s, unsigned long len);
void beringia_random(void *out, unsigned long len);
/* The host's wall clock (UTC). */
void beringia_wallclock(uint64_t *sec, uint64_t *nsec);
void beringia_panic(const char *msg) __attribute__((noreturn));
/* Bring-up: every thread's state, wait event and kernel backtrace on the host console (interrupt context). */
void beringia_dump_threads(void);
/* The host asked for an orderly end of the run (BERINGIA_PENDING_STOP / _ESTOP): set up once from bsd_init, take
 * the request in interrupt context, act on it from a thread call. */
void beringia_shutdown_init(void);
/* Host-call round trips measured (boot-arg beringia_hcstats, off by default): set up from bsd_init, which also reads
 * the lazy timer's boot-arg (beringia_lazytimer=0 turns it off; lapic_set_tsc_deadline_timer). */
void beringia_hcstats_init(void);
extern int beringia_lazy_timer;
void beringia_shutdown_signal(unsigned int pending);
/* End the run from halt_all_cpus: reason 0 halt, 1 reboot. */
void beringia_halt(unsigned int reason) __attribute__((noreturn));
/*
 * Host-to-kext events (ABI 5, beringia_shared.device_events). A hosted kext registers a handler for one bit
 * (BERINGIA_DEVICE_*); handler NULL unregisters (a handler already running on another CPU still finishes, so its
 * refcon must outlive it). Handlers run in interrupt context with interrupts off: they only wake a thread, a thread call
 * or a work loop. Kexts cannot import this non-KPI symbol: they reach it through the platform expert,
 * callPlatformFunction("beringia_device_event_register", false, (void *)bit, handler, refcon, NULL) (BeringiaPlatform).
 * Returns KERN_SUCCESS, KERN_INVALID_ARGUMENT (no such bit, or not hosted) or KERN_NO_SPACE (another handler holds
 * the bit).
 */
typedef void (*beringia_device_event_handler_t)(void *refcon, unsigned int bit);
int beringia_device_event_register(unsigned int bit, beringia_device_event_handler_t handler, void *refcon);
/* Interrupt context: take beringia_shared.device_events and call the handlers of its bits. */
void beringia_device_events_dispatch(void);

#endif /* _BERINGIA_HOSTED_H_ */
