/*
 * Copyright (c) 2000-2011 Apple Inc. All rights reserved.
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
 * @OSF_COPYRIGHT@
 */


#include <beringia_hosted.h>
#include <mach/mach_types.h>

#include <architecture/i386/pio.h>
#include <i386/machine_cpu.h>
#include <i386/cpuid.h>
#include <i386/cpu_threads.h>
#include <i386/mp.h>
#include <i386/machine_routines.h>
#include <i386/pal_routines.h>
#include <i386/proc_reg.h>
#include <i386/misc_protos.h>
#include <i386/lapic.h>
#include <pexpert/pexpert.h>
#include <machine/limits.h>
#include <sys/kdebug.h>
#include <i386/tsc.h>
#include <i386/rtclock_protos.h>
#include <i386/pal_routines.h>
#include <kern/timer_queue.h>

static uint64_t rtc_decrementer_min;
static uint64_t rtc_decrementer_max;

/*	$NetBSD: lapic.c,v 1.94 2026/02/07 01:52:33 riastradh Exp $	*/

/*-
 * Copyright (c) 2000, 2008, 2020 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by RedBack Networks Inc.
 *
 * Author: Bill Sommerfeld
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/* Adapted from NetBSD lapic_calibrate_timer(true), rev 1.94.
 * Use XNU delay and the already established TSC, not polling iteration count.
 * Restore the originally idle timer. Keep the measured LAPIC domain distinct
 * from unresolved global bus metadata. Candidate only, not hardware admission.
 */
#include <kern/clock.h>
#include "serialized_tsc.h"
static uint64_t lapic_timer_to_ns, ns_to_lapic_timer;
static boolean_t
lapic_calibration_tcg_present(void)
{
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
 extern boolean_t xnul_amd_native_rtc_tcg_present(boolean_t *);
 boolean_t present=FALSE;
 if (xnul_amd_native_rtc_tcg_present(&present)) return present;
#endif
 return !memcmp(cpuid_vmm_info()->cpuid_vmm_vendor,"TCGTCGTCGTCG",12);
}
static boolean_t
lapic_calibrate_tsc(void)
{
 uint32_t lvt,div,start,end;
 uint64_t a0,a1,b0,b1,dt,rate,factor;
 if (!lapic_ops || ml_get_interrupts_enabled() ||
     !lapic_calibration_tcg_present() || !tscFreq) return FALSE;
 lvt=LAPIC_READ(LVT_TIMER);div=LAPIC_READ(TIMER_DIVIDE_CONFIG);
 if (!(lvt&LAPIC_LVT_MASKED) || (lvt&(LAPIC_LVT_PERIODIC|LAPIC_LVT_TSC_DEADLINE)) ||
     div!=divide_by_1 || LAPIC_READ(TIMER_INITIAL_COUNT) || LAPIC_READ(TIMER_CURRENT_COUNT)) return FALSE;
 /* NetBSD second pass: masked one-shot divide by one, 75 ms delay (owner choice; NetBSD original 50 ms),
  * TSC-bracketed endpoints. XNU serializing helper already used for TSC discovery. */
 lapic_set_timer(FALSE,one_shot,divide_by_1,0x80000000U);
 (void)LAPIC_READ(TIMER_CURRENT_COUNT);
 a0=xnul_dp120_serialized_tsc();start=LAPIC_READ(TIMER_CURRENT_COUNT);a1=xnul_dp120_serialized_tsc();
 delay(75000);
 b0=xnul_dp120_serialized_tsc();end=LAPIC_READ(TIMER_CURRENT_COUNT);b1=xnul_dp120_serialized_tsc();
 lapic_set_timer(FALSE,one_shot,divide_by_1,0);
 if (LAPIC_READ(LVT_TIMER)!=lvt || LAPIC_READ(TIMER_DIVIDE_CONFIG)!=div ||
     LAPIC_READ(TIMER_INITIAL_COUNT) || LAPIC_READ(TIMER_CURRENT_COUNT) ||
     !end || start<=end || a1<a0 || b0<a1 || b1<b0) return FALSE;
 dt=(b0+(b1-b0)/2)-(a0+(a1-a0)/2);
 if (!dt || (uint64_t)(start-end)>UINT64_MAX/tscFreq) return FALSE;
 rate=(uint64_t)(start-end)*tscFreq/dt;
 if (!rate) return FALSE;
 factor=(1000000000ULL<<32)/rate;
 if (!factor) return FALSE;
 lapic_timer_to_ns=factor;ns_to_lapic_timer=UINT64_MAX/factor;
 return TRUE;
}

static uint64_t
deadline_to_decrementer(
	uint64_t        deadline,
	uint64_t        now)
{
	uint64_t        delta;

	if (deadline <= now) {
		return rtc_decrementer_min;
	} else {
		delta = deadline - now;
		return MIN(MAX(rtc_decrementer_min, delta), rtc_decrementer_max);
	}
}


/*
 * Regular local APIC timer case:
 */
static void
rtc_lapic_config_timer(void)
{
	lapic_config_timer(TRUE, one_shot, divide_by_1);
}
static uint64_t
rtc_lapic_set_timer(uint64_t deadline, uint64_t now)
{
	uint64_t count;
	uint64_t set = 0;

	/* BERINGIA: the LAPIC periodic timer is the host's; arm the host's one-shot timer at the same deadline. */
	if (beringia_hosted()) {
		uint64_t tsc = rdtsc64(), dead_tsc = 0;

		if (deadline > 0) {
			count = deadline_to_decrementer(deadline, now);
			set = now + count;
			dead_tsc = tsc + tmrCvt(count, tscFCvtn2t);
		}
		beringia_call(BERINGIA_CALL_SET_TIMER, dead_tsc, 0);
		return set;
	}

	if (deadline > 0) {
		/*
		 * Convert delta to bus ticks
		 * - time now is not relevant
		 */
		count = deadline_to_decrementer(deadline, now);
		set = now + count;
		lapic_set_timer_fast((uint32_t) tmrCvt(count, ns_to_lapic_timer ? ns_to_lapic_timer : busFCvtn2t));
	} else {
		lapic_set_timer(FALSE, one_shot, divide_by_1, 0);
	}

	KERNEL_DEBUG_CONSTANT(
		DECR_SET_APIC_DEADLINE | DBG_FUNC_NONE,
		now, deadline,
		set, LAPIC_READ(TIMER_CURRENT_COUNT),
		0);

	return set;
}

/*
 * TSC-deadline timer case:
 */
static void
rtc_lapic_config_tsc_deadline_timer(void)
{
	lapic_config_tsc_deadline_timer();
}
static uint64_t
rtc_lapic_set_tsc_deadline_timer(uint64_t deadline, uint64_t now)
{
	uint64_t delta;
	uint64_t delta_tsc;
	uint64_t tsc = rdtsc64();
	uint64_t set = 0;

	if (deadline > 0) {
		/*
		 * Convert to TSC
		 */
		delta = deadline_to_decrementer(deadline, now);
		set = now + delta;
		delta_tsc = tmrCvt(delta, tscFCvtn2t);
		lapic_set_tsc_deadline_timer(tsc + delta_tsc);
	} else {
		lapic_set_tsc_deadline_timer(0);
	}

	KERNEL_DEBUG_CONSTANT(
		DECR_SET_TSC_DEADLINE | DBG_FUNC_NONE,
		now, deadline,
		tsc, lapic_get_tsc_deadline_timer(),
		0);

	return set;
}

/*
 * Definitions for timer operations table
 */

rtc_timer_t rtc_timer_lapic = {
	.rtc_config = rtc_lapic_config_timer,
	.rtc_set    = rtc_lapic_set_timer,
};

rtc_timer_t rtc_timer_tsc_deadline = {
	.rtc_config = rtc_lapic_config_tsc_deadline_timer,
	.rtc_set    = rtc_lapic_set_tsc_deadline_timer,
};

rtc_timer_t     *rtc_timer = &rtc_timer_lapic; /* defaults to LAPIC timer */

/*
 * rtc_timer_init() is called at startup on the boot processor only.
 */
void
rtc_timer_init(void)
{
	int     TSC_deadline_timer = 0;

	/* See whether we can use the local apic in TSC-deadline mode */
	#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
 extern boolean_t xnul_amd_boot_tsc_deadline_present(boolean_t *);
 boolean_t deadline=FALSE;
 if(!xnul_amd_boot_tsc_deadline_present(&deadline))
  deadline=!!(cpuid_features() & CPUID_FEATURE_TSCTMR);
 if(deadline) {
#else
 if ((cpuid_features() & CPUID_FEATURE_TSCTMR)) {
#endif
		TSC_deadline_timer = 1;
		PE_parse_boot_argn("TSC_deadline_timer", &TSC_deadline_timer,
		    sizeof(TSC_deadline_timer));
		printf("TSC Deadline Timer supported %s enabled\n",
		    TSC_deadline_timer ? "and" : "but not");
	}

	if (TSC_deadline_timer) {
		rtc_timer = &rtc_timer_tsc_deadline;
		rtc_decrementer_max = UINT64_MAX;       /* effectively none */
		/*
		 * The min could be as low as 1nsec,
		 * but we're being conservative for now and making it the same
		 * as for the local apic timer.
		 */
		rtc_decrementer_min = 1 * NSEC_PER_USEC;  /* 1 usec */
	} else {
		/*
		 * Compute the longest interval using LAPIC timer.
		 */
		if (!busFCvtt2n && !busFCvtn2t && !busFreq) {
			if (!lapic_calibrate_tsc()) {
				panic("LAPIC timer calibration failed");
			}
		}
		rtc_decrementer_max = tmrCvt(0x7fffffffULL, lapic_timer_to_ns ? lapic_timer_to_ns : busFCvtt2n);
		kprintf("maxDec: %lld\n", rtc_decrementer_max);
		rtc_decrementer_min = 1 * NSEC_PER_USEC;  /* 1 usec */
	}

	/* Point LAPIC interrupts to hardclock() */
	lapic_set_timer_func((i386_intr_func_t) rtclock_intr);
}
