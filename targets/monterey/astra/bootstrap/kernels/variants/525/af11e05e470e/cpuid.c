#include <sys/errno.h>
/*
 * Copyright (c) 2000-2020 Apple Inc. All rights reserved.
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
#include <vm/vm_page.h>
#include <pexpert/pexpert.h>

#include <i386/cpu_threads.h>
#include <i386/mp.h>
#include <i386/cpu_data.h>
#include <i386/cpuid.h>
#include <i386/machine_routines.h>
#include "machine_plan.h"
#include "clock_plan.h"
#include <i386/tsc.h>
#include <i386/rtclock_protos.h>
#include "perf_plan.h"
#include "mca_plan.h"
#include "banks.h"
#include "mca_lifecycle.h"
#include "tlb_plan.h"
#include "tsc_feature.h"
#include "monitor_plan.h"
#include "patch_report.h"
#include "topology.h"
#include "llc_group.h"
#include "membership.h"
#include "memtype.h"
#include "snapshot.h"
#include "lookup.h"
#include "range_check.h"
#include "effective_type.h"
#include "pat_plan.h"
#include "xstate_plan.h"
#include "enabled.h"
#include "refresh.h"
#include <mach/i386/fp_reg.h>
#include <kern/kpc.h>


int force_tecs_at_idle;
int tecs_mode_supported;

static  boolean_t       cpuid_dbg
#if DEBUG
        = TRUE;
#else
        = FALSE;
#endif
#define DBG(x...)                       \
	do {                            \
	        if (cpuid_dbg)          \
	                kprintf(x);     \
	} while (0)                     \

#define min(a, b) ((a) < (b) ? (a) : (b))
#define quad(hi, lo)     (((uint64_t)(hi)) << 32 | (lo))

/*
 * Leaf 2 cache descriptor encodings.
 */
typedef enum {
	_NULL_,         /* NULL (empty) descriptor */
	CACHE,          /* Cache */
	TLB,            /* TLB */
	STLB,           /* Shared second-level unified TLB */
	PREFETCH        /* Prefetch size */
} cpuid_leaf2_desc_type_t;

typedef enum {
	NA,             /* Not Applicable */
	FULLY,          /* Fully-associative */
	TRACE,          /* Trace Cache (P4 only) */
	INST,           /* Instruction TLB */
	DATA,           /* Data TLB */
	DATA0,          /* Data TLB, 1st level */
	DATA1,          /* Data TLB, 2nd level */
	L1,             /* L1 (unified) cache */
	L1_INST,        /* L1 Instruction cache */
	L1_DATA,        /* L1 Data cache */
	L2,             /* L2 (unified) cache */
	L3,             /* L3 (unified) cache */
	L2_2LINESECTOR, /* L2 (unified) cache with 2 lines per sector */
	L3_2LINESECTOR, /* L3(unified) cache with 2 lines per sector */
	SMALL,          /* Small page TLB */
	LARGE,          /* Large page TLB */
	BOTH            /* Small and Large page TLB */
} cpuid_leaf2_qualifier_t;

typedef struct cpuid_cache_descriptor {
	uint8_t         value;          /* descriptor code */
	uint8_t         type;           /* cpuid_leaf2_desc_type_t */
	uint8_t         level;          /* level of cache/TLB hierachy */
	uint8_t         ways;           /* wayness of cache */
	uint16_t        size;           /* cachesize or TLB pagesize */
	uint16_t        entries;        /* number of TLB entries or linesize */
} cpuid_cache_descriptor_t;

/*
 * These multipliers are used to encode 1*K .. 64*M in a 16 bit size field
 */
#define K       (1)
#define M       (1024)

/*
 * Intel cache descriptor table:
 */
static cpuid_cache_descriptor_t intel_cpuid_leaf2_descriptor_table[] = {
//	-------------------------------------------------------
//	value	type	level		ways	size	entries
//	-------------------------------------------------------
	{ 0x00, _NULL_, NA, NA, NA, NA  },
	{ 0x01, TLB, INST, 4, SMALL, 32  },
	{ 0x02, TLB, INST, FULLY, LARGE, 2   },
	{ 0x03, TLB, DATA, 4, SMALL, 64  },
	{ 0x04, TLB, DATA, 4, LARGE, 8   },
	{ 0x05, TLB, DATA1, 4, LARGE, 32  },
	{ 0x06, CACHE, L1_INST, 4, 8 * K, 32  },
	{ 0x08, CACHE, L1_INST, 4, 16 * K, 32  },
	{ 0x09, CACHE, L1_INST, 4, 32 * K, 64  },
	{ 0x0A, CACHE, L1_DATA, 2, 8 * K, 32  },
	{ 0x0B, TLB, INST, 4, LARGE, 4   },
	{ 0x0C, CACHE, L1_DATA, 4, 16 * K, 32  },
	{ 0x0D, CACHE, L1_DATA, 4, 16 * K, 64  },
	{ 0x0E, CACHE, L1_DATA, 6, 24 * K, 64  },
	{ 0x21, CACHE, L2, 8, 256 * K, 64  },
	{ 0x22, CACHE, L3_2LINESECTOR, 4, 512 * K, 64  },
	{ 0x23, CACHE, L3_2LINESECTOR, 8, 1 * M, 64  },
	{ 0x25, CACHE, L3_2LINESECTOR, 8, 2 * M, 64  },
	{ 0x29, CACHE, L3_2LINESECTOR, 8, 4 * M, 64  },
	{ 0x2C, CACHE, L1_DATA, 8, 32 * K, 64  },
	{ 0x30, CACHE, L1_INST, 8, 32 * K, 64  },
	{ 0x40, CACHE, L2, NA, 0, NA  },
	{ 0x41, CACHE, L2, 4, 128 * K, 32  },
	{ 0x42, CACHE, L2, 4, 256 * K, 32  },
	{ 0x43, CACHE, L2, 4, 512 * K, 32  },
	{ 0x44, CACHE, L2, 4, 1 * M, 32  },
	{ 0x45, CACHE, L2, 4, 2 * M, 32  },
	{ 0x46, CACHE, L3, 4, 4 * M, 64  },
	{ 0x47, CACHE, L3, 8, 8 * M, 64  },
	{ 0x48, CACHE, L2, 12, 3 * M, 64  },
	{ 0x49, CACHE, L2, 16, 4 * M, 64  },
	{ 0x4A, CACHE, L3, 12, 6 * M, 64  },
	{ 0x4B, CACHE, L3, 16, 8 * M, 64  },
	{ 0x4C, CACHE, L3, 12, 12 * M, 64  },
	{ 0x4D, CACHE, L3, 16, 16 * M, 64  },
	{ 0x4E, CACHE, L2, 24, 6 * M, 64  },
	{ 0x4F, TLB, INST, NA, SMALL, 32  },
	{ 0x50, TLB, INST, NA, BOTH, 64  },
	{ 0x51, TLB, INST, NA, BOTH, 128 },
	{ 0x52, TLB, INST, NA, BOTH, 256 },
	{ 0x55, TLB, INST, FULLY, BOTH, 7   },
	{ 0x56, TLB, DATA0, 4, LARGE, 16  },
	{ 0x57, TLB, DATA0, 4, SMALL, 16  },
	{ 0x59, TLB, DATA0, FULLY, SMALL, 16  },
	{ 0x5A, TLB, DATA0, 4, LARGE, 32  },
	{ 0x5B, TLB, DATA, NA, BOTH, 64  },
	{ 0x5C, TLB, DATA, NA, BOTH, 128 },
	{ 0x5D, TLB, DATA, NA, BOTH, 256 },
	{ 0x60, CACHE, L1, 16 * K, 8, 64  },
	{ 0x61, CACHE, L1, 4, 8 * K, 64  },
	{ 0x62, CACHE, L1, 4, 16 * K, 64  },
	{ 0x63, CACHE, L1, 4, 32 * K, 64  },
	{ 0x70, CACHE, TRACE, 8, 12 * K, NA  },
	{ 0x71, CACHE, TRACE, 8, 16 * K, NA  },
	{ 0x72, CACHE, TRACE, 8, 32 * K, NA  },
	{ 0x76, TLB, INST, NA, BOTH, 8   },
	{ 0x78, CACHE, L2, 4, 1 * M, 64  },
	{ 0x79, CACHE, L2_2LINESECTOR, 8, 128 * K, 64  },
	{ 0x7A, CACHE, L2_2LINESECTOR, 8, 256 * K, 64  },
	{ 0x7B, CACHE, L2_2LINESECTOR, 8, 512 * K, 64  },
	{ 0x7C, CACHE, L2_2LINESECTOR, 8, 1 * M, 64  },
	{ 0x7D, CACHE, L2, 8, 2 * M, 64  },
	{ 0x7F, CACHE, L2, 2, 512 * K, 64  },
	{ 0x80, CACHE, L2, 8, 512 * K, 64  },
	{ 0x82, CACHE, L2, 8, 256 * K, 32  },
	{ 0x83, CACHE, L2, 8, 512 * K, 32  },
	{ 0x84, CACHE, L2, 8, 1 * M, 32  },
	{ 0x85, CACHE, L2, 8, 2 * M, 32  },
	{ 0x86, CACHE, L2, 4, 512 * K, 64  },
	{ 0x87, CACHE, L2, 8, 1 * M, 64  },
	{ 0xB0, TLB, INST, 4, SMALL, 128 },
	{ 0xB1, TLB, INST, 4, LARGE, 8   },
	{ 0xB2, TLB, INST, 4, SMALL, 64  },
	{ 0xB3, TLB, DATA, 4, SMALL, 128 },
	{ 0xB4, TLB, DATA1, 4, SMALL, 256 },
	{ 0xB5, TLB, DATA1, 8, SMALL, 64  },
	{ 0xB6, TLB, DATA1, 8, SMALL, 128 },
	{ 0xBA, TLB, DATA1, 4, BOTH, 64  },
	{ 0xC1, STLB, DATA1, 8, SMALL, 1024},
	{ 0xCA, STLB, DATA1, 4, SMALL, 512 },
	{ 0xD0, CACHE, L3, 4, 512 * K, 64  },
	{ 0xD1, CACHE, L3, 4, 1 * M, 64  },
	{ 0xD2, CACHE, L3, 4, 2 * M, 64  },
	{ 0xD3, CACHE, L3, 4, 4 * M, 64  },
	{ 0xD4, CACHE, L3, 4, 8 * M, 64  },
	{ 0xD6, CACHE, L3, 8, 1 * M, 64  },
	{ 0xD7, CACHE, L3, 8, 2 * M, 64  },
	{ 0xD8, CACHE, L3, 8, 4 * M, 64  },
	{ 0xD9, CACHE, L3, 8, 8 * M, 64  },
	{ 0xDA, CACHE, L3, 8, 12 * M, 64  },
	{ 0xDC, CACHE, L3, 12, 1536 * K, 64  },
	{ 0xDD, CACHE, L3, 12, 3 * M, 64  },
	{ 0xDE, CACHE, L3, 12, 6 * M, 64  },
	{ 0xDF, CACHE, L3, 12, 12 * M, 64  },
	{ 0xE0, CACHE, L3, 12, 18 * M, 64  },
	{ 0xE2, CACHE, L3, 16, 2 * M, 64  },
	{ 0xE3, CACHE, L3, 16, 4 * M, 64  },
	{ 0xE4, CACHE, L3, 16, 8 * M, 64  },
	{ 0xE5, CACHE, L3, 16, 16 * M, 64  },
	{ 0xE6, CACHE, L3, 16, 24 * M, 64  },
	{ 0xF0, PREFETCH, NA, NA, 64, NA  },
	{ 0xF1, PREFETCH, NA, NA, 128, NA  },
	{ 0xFF, CACHE, NA, NA, 0, NA  }
};
#define INTEL_LEAF2_DESC_NUM (sizeof(intel_cpuid_leaf2_descriptor_table) / \
	                        sizeof(cpuid_cache_descriptor_t))

boolean_t cpuid_tsx_disabled = false;   /* true if XNU disabled TSX */
boolean_t cpuid_tsx_supported = false;

static void do_cwas(i386_cpu_info_t *cpuinfo, boolean_t on_slave);
static cwa_classifier_e cpuid_wa_required_for(const i386_cpu_info_t *, cpu_wa_e);

static void cpuid_do_precpuid_was(void);

static void cpuid_vmm_detect_pv_interface(i386_vmm_info_t *info_p, const char *signature,
    bool (*)(i386_vmm_info_t*, const uint32_t, const uint32_t));
static bool cpuid_vmm_detect_applepv_features(i386_vmm_info_t *info_p, const uint32_t base, const uint32_t max_leaf);

static inline cpuid_cache_descriptor_t *
cpuid_leaf2_find(uint8_t value)
{
	unsigned int    i;

	for (i = 0; i < INTEL_LEAF2_DESC_NUM; i++) {
		if (intel_cpuid_leaf2_descriptor_table[i].value == value) {
			return &intel_cpuid_leaf2_descriptor_table[i];
		}
	}
	return NULL;
}

/*
 * CPU identification routines.
 */

static i386_cpu_info_t  cpuid_cpu_info;
static i386_cpu_info_t  *cpuid_cpu_infop = NULL;

static void
cpuid_fn(uint32_t selector, uint32_t *result)
{
	do_cpuid(selector, result);
	DBG("cpuid_fn(0x%08x) eax:0x%08x ebx:0x%08x ecx:0x%08x edx:0x%08x\n",
	    selector, result[0], result[1], result[2], result[3]);
}

static const char *cache_type_str[LCACHE_MAX] = {
	"Lnone", "L1I", "L1D", "L2U", "L3U"
};

static void
do_cwas(i386_cpu_info_t *cpuinfo, boolean_t on_slave)
{
	extern int force_thread_policy_tecs;
	cwa_classifier_e wa_reqd;

	/*
	 * Workaround for reclaiming perf counter 3 due to TSX memory ordering erratum.
	 * This workaround does not support being forcibly set (since an MSR must be
	 * enumerated, lest we #GP when forced to access it.)
	 *
	 * Note that if disabling TSX is supported, disablement is prefered over forcing
	 * TSX transactions to abort.
	 */
	if (cpuid_wa_required_for(cpuinfo, CPU_INTEL_TSXDA) == CWA_ON) {
		/* This must be executed on all logical processors */
		wrmsr64(MSR_IA32_TSX_CTRL, MSR_IA32_TSXCTRL_TSX_CPU_CLEAR | MSR_IA32_TSXCTRL_RTM_DISABLE);
	} else if (cpuid_wa_required_for(cpuinfo, CPU_INTEL_TSXFA) == CWA_ON) {
		/* This must be executed on all logical processors */
		wrmsr64(MSR_IA32_TSX_FORCE_ABORT,
		    rdmsr64(MSR_IA32_TSX_FORCE_ABORT) | MSR_IA32_TSXFA_RTM_FORCE_ABORT);
	}

	if (((wa_reqd = cpuid_wa_required_for(cpuinfo, CPU_INTEL_SRBDS)) & CWA_ON) != 0 &&
	    ((wa_reqd & CWA_FORCE_ON) == CWA_ON ||
	    (cpuinfo->cpuid_leaf7_extfeatures & CPUID_LEAF7_EXTFEATURE_SRBDS_CTRL) != 0)) {
		/* This must be executed on all logical processors */
		uint64_t mcuoptctrl = rdmsr64(MSR_IA32_MCU_OPT_CTRL);
		mcuoptctrl |= MSR_IA32_MCUOPTCTRL_RNGDS_MITG_DIS;
		wrmsr64(MSR_IA32_MCU_OPT_CTRL, mcuoptctrl);
	}

	if (on_slave) {
		return;
	}

	switch (cpuid_wa_required_for(cpuinfo, CPU_INTEL_SEGCHK)) {
	case CWA_FORCE_ON:
		force_thread_policy_tecs = 1;

		/* If hyperthreaded, enable idle workaround */
		if (cpuinfo->thread_count > cpuinfo->core_count) {
			force_tecs_at_idle = 1;
		}

		OS_FALLTHROUGH;
	case CWA_ON:
		tecs_mode_supported = 1;
		break;

	case CWA_FORCE_OFF:
	case CWA_OFF:
		tecs_mode_supported = 0;
		force_tecs_at_idle = 0;
		force_thread_policy_tecs = 0;
		break;

	default:
		break;
	}
}

/* Local CPU vendor, independent of publication and lazy readers.
 * Internal cross-unit contract: 1 Intel, 2 AMD, 0 unsupported. */
unsigned xnul_current_cpu_vendor(void);
__attribute__((noinline)) unsigned
xnul_current_cpu_vendor(void)
{
 uint32_t v[4];
 do_cpuid(0,v);
 if (v[ebx]==0x756e6547 && v[edx]==0x49656e69 && v[ecx]==0x6c65746e)
  return 1;
 if (v[ebx]==0x68747541 && v[edx]==0x69746e65 && v[ecx]==0x444d4163)
  return 2;
 return 0;
}
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
uint32_t xnul_dp343_amd_dispatch_count;
#endif
void
cpuid_do_was(void)
{
 unsigned vendor=xnul_current_cpu_vendor();
 if (vendor==1) {
  do_cwas(cpuid_info(), TRUE);
  return;
 }
 if (vendor!=2) panic("Unsupported CPU workaround vendor");
 /* AMD mitigation application is not qualified. No Intel MSR
  * dispatch, no public CPU construction, no protection attestation. */
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 xnul_dp343_amd_dispatch_count++;
#endif
}

/* this function is Intel-specific */
static void
cpuid_set_cache_info( i386_cpu_info_t * info_p )
{
	uint32_t        cpuid_result[4];
	uint32_t        reg[4];
	uint32_t        index;
	uint32_t        linesizes[LCACHE_MAX];
	unsigned int    i;
	unsigned int    j;
	boolean_t       cpuid_deterministic_supported = FALSE;

	DBG("cpuid_set_cache_info(%p)\n", info_p);

	bzero( linesizes, sizeof(linesizes));

	/* Get processor cache descriptor info using leaf 2.  We don't use
	 * this internally, but must publish it for KEXTs.
	 */
	cpuid_fn(2, cpuid_result);
	for (j = 0; j < 4; j++) {
		if ((cpuid_result[j] >> 31) == 1) {     /* bit31 is validity */
			continue;
		}
		((uint32_t *)(void *)info_p->cache_info)[j] = cpuid_result[j];
	}
	/* first byte gives number of cpuid calls to get all descriptors */
	for (i = 1; i < info_p->cache_info[0]; i++) {
		if (i * 16 > sizeof(info_p->cache_info)) {
			break;
		}
		cpuid_fn(2, cpuid_result);
		for (j = 0; j < 4; j++) {
			if ((cpuid_result[j] >> 31) == 1) {
				continue;
			}
			((uint32_t *)(void *)info_p->cache_info)[4 * i + j] =
			    cpuid_result[j];
		}
	}

	/*
	 * Get cache info using leaf 4, the "deterministic cache parameters."
	 * Most processors Mac OS X supports implement this flavor of CPUID.
	 * Loop over each cache on the processor.
	 */
	cpuid_fn(0, cpuid_result);
	if (cpuid_result[eax] >= 4) {
		cpuid_deterministic_supported = TRUE;
	}

	for (index = 0; cpuid_deterministic_supported; index++) {
		cache_type_t    type = Lnone;
		uint32_t        cache_type;
		uint32_t        cache_level;
		uint32_t        cache_sharing;
		uint32_t        cache_linesize;
		uint32_t        cache_sets;
		uint32_t        cache_associativity;
		uint32_t        cache_size;
		uint32_t        cache_partitions;
		uint32_t        colors;

		reg[eax] = 4;           /* cpuid request 4 */
		reg[ecx] = index;       /* index starting at 0 */
		cpuid(reg);
		DBG("cpuid(4) index=%d eax=0x%x\n", index, reg[eax]);
		cache_type = bitfield32(reg[eax], 4, 0);
		if (cache_type == 0) {
			break;          /* no more caches */
		}
		cache_level             = bitfield32(reg[eax], 7, 5);
		cache_sharing           = bitfield32(reg[eax], 25, 14) + 1;
		info_p->cpuid_cores_per_package
		        = bitfield32(reg[eax], 31, 26) + 1;
		cache_linesize          = bitfield32(reg[ebx], 11, 0) + 1;
		cache_partitions        = bitfield32(reg[ebx], 21, 12) + 1;
		cache_associativity     = bitfield32(reg[ebx], 31, 22) + 1;
		cache_sets              = bitfield32(reg[ecx], 31, 0) + 1;

		/* Map type/levels returned by CPUID into cache_type_t */
		switch (cache_level) {
		case 1:
			type = cache_type == 1 ? L1D :
			    cache_type == 2 ? L1I :
			    Lnone;
			break;
		case 2:
			type = cache_type == 3 ? L2U :
			    Lnone;
			break;
		case 3:
			type = cache_type == 3 ? L3U :
			    Lnone;
			break;
		default:
			type = Lnone;
		}

		/* The total size of a cache is:
		 *	( linesize * sets * associativity * partitions )
		 */
		if (type != Lnone) {
			cache_size = cache_linesize * cache_sets *
			    cache_associativity * cache_partitions;
			info_p->cache_size[type] = cache_size;
			info_p->cache_sharing[type] = cache_sharing;
			info_p->cache_partitions[type] = cache_partitions;
			linesizes[type] = cache_linesize;

			DBG(" cache_size[%s]      : %d\n",
			    cache_type_str[type], cache_size);
			DBG(" cache_sharing[%s]   : %d\n",
			    cache_type_str[type], cache_sharing);
			DBG(" cache_partitions[%s]: %d\n",
			    cache_type_str[type], cache_partitions);

			/*
			 * Overwrite associativity determined via
			 * CPUID.0x80000006 -- this leaf is more
			 * accurate
			 */
			if (type == L2U) {
				info_p->cpuid_cache_L2_associativity = cache_associativity;
			}
			/*
			 * Adjust #sets to account for the N CBos
			 * This is because addresses are hashed across CBos
			 */
			if (type == L3U && info_p->core_count) {
				cache_sets = cache_sets / info_p->core_count;
			}

			/* Compute the number of page colors for this cache,
			 * which is:
			 *	( linesize * sets ) / page_size
			 *
			 * To help visualize this, consider two views of a
			 * physical address.  To the cache, it is composed
			 * of a line offset, a set selector, and a tag.
			 * To VM, it is composed of a page offset, a page
			 * color, and other bits in the pageframe number:
			 *
			 *           +-----------------+---------+--------+
			 *  cache:   |       tag       |   set   | offset |
			 *           +-----------------+---------+--------+
			 *
			 *           +-----------------+-------+----------+
			 *  VM:      |    don't care   | color | pg offset|
			 *           +-----------------+-------+----------+
			 *
			 * The color is those bits in (set+offset) not covered
			 * by the page offset.
			 */
			colors = (cache_linesize * cache_sets) >> 12;

			if (colors > vm_cache_geometry_colors) {
				vm_cache_geometry_colors = colors;
			}
		}
	}
	DBG(" vm_cache_geometry_colors: %d\n", vm_cache_geometry_colors);

	/*
	 * If deterministic cache parameters are not available, use
	 * something else
	 */
	if (info_p->cpuid_cores_per_package == 0) {
		info_p->cpuid_cores_per_package = 1;

		/* cpuid define in 1024 quantities */
		info_p->cache_size[L2U] = info_p->cpuid_cache_size * 1024;
		info_p->cache_sharing[L2U] = 1;
		info_p->cache_partitions[L2U] = 1;

		linesizes[L2U] = info_p->cpuid_cache_linesize;

		DBG(" cache_size[L2U]      : %d\n",
		    info_p->cache_size[L2U]);
		DBG(" cache_sharing[L2U]   : 1\n");
		DBG(" cache_partitions[L2U]: 1\n");
		DBG(" linesizes[L2U]       : %d\n",
		    info_p->cpuid_cache_linesize);
	}

	/*
	 * What linesize to publish?  We use the L2 linesize if any,
	 * else the L1D.
	 */
	if (linesizes[L2U]) {
		info_p->cache_linesize = linesizes[L2U];
	} else if (linesizes[L1D]) {
		info_p->cache_linesize = linesizes[L1D];
	} else {
		panic("no linesize");
	}
	DBG(" cache_linesize    : %d\n", info_p->cache_linesize);

	/*
	 * Extract and publish TLB information from Leaf 2 descriptors.
	 */
	DBG(" %ld leaf2 descriptors:\n", sizeof(info_p->cache_info));
	for (i = 1; i < sizeof(info_p->cache_info); i++) {
		cpuid_cache_descriptor_t        *descp;
		int                             id;
		int                             level;
		int                             page;

		DBG(" 0x%02x", info_p->cache_info[i]);
		descp = cpuid_leaf2_find(info_p->cache_info[i]);
		if (descp == NULL) {
			continue;
		}

		switch (descp->type) {
		case TLB:
			page = (descp->size == SMALL) ? TLB_SMALL : TLB_LARGE;
			/* determine I or D: */
			switch (descp->level) {
			case INST:
				id = TLB_INST;
				break;
			case DATA:
			case DATA0:
			case DATA1:
				id = TLB_DATA;
				break;
			default:
				continue;
			}
			/* determine level: */
			switch (descp->level) {
			case DATA1:
				level = 1;
				break;
			default:
				level = 0;
			}
			info_p->cpuid_tlb[id][page][level] = descp->entries;
			break;
		case STLB:
			info_p->cpuid_stlb = descp->entries;
		}
	}
	DBG("\n");
}

static void
cpuid_set_generic_info(i386_cpu_info_t *info_p)
{
	uint32_t        reg[4];
	char            str[128], *p;

	DBG("cpuid_set_generic_info(%p)\n", info_p);

	/* do cpuid 0 to get vendor */
	cpuid_fn(0, reg);
	info_p->cpuid_max_basic = reg[eax];
	bcopy((char *)&reg[ebx], &info_p->cpuid_vendor[0], 4); /* ug */
	bcopy((char *)&reg[ecx], &info_p->cpuid_vendor[8], 4);
	bcopy((char *)&reg[edx], &info_p->cpuid_vendor[4], 4);
	info_p->cpuid_vendor[12] = 0;

	/* get extended cpuid results */
	cpuid_fn(0x80000000, reg);
	info_p->cpuid_max_ext = reg[eax];

	/* check to see if we can get brand string */
	if (info_p->cpuid_max_ext >= 0x80000004) {
		/*
		 * The brand string 48 bytes (max), guaranteed to
		 * be NUL terminated.
		 */
		cpuid_fn(0x80000002, reg);
		bcopy((char *)reg, &str[0], 16);
		cpuid_fn(0x80000003, reg);
		bcopy((char *)reg, &str[16], 16);
		cpuid_fn(0x80000004, reg);
		bcopy((char *)reg, &str[32], 16);
		for (p = str; *p != '\0'; p++) {
			if (*p != ' ') {
				break;
			}
		}
		strlcpy(info_p->cpuid_brand_string,
		    p, sizeof(info_p->cpuid_brand_string));

		if (!strncmp(info_p->cpuid_brand_string, CPUID_STRING_UNKNOWN,
		    min(sizeof(info_p->cpuid_brand_string),
		    strlen(CPUID_STRING_UNKNOWN) + 1))) {
			/*
			 * This string means we have a firmware-programmable brand string,
			 * and the firmware couldn't figure out what sort of CPU we have.
			 */
			info_p->cpuid_brand_string[0] = '\0';
		}
	}

	/* Get cache and addressing info. */
	if (info_p->cpuid_max_ext >= 0x80000006) {
		uint32_t assoc;
		cpuid_fn(0x80000006, reg);
		info_p->cpuid_cache_linesize   = bitfield32(reg[ecx], 7, 0);
		assoc = bitfield32(reg[ecx], 15, 12);
		/*
		 * L2 associativity is encoded, though in an insufficiently
		 * descriptive fashion, e.g. 24-way is mapped to 16-way.
		 * Represent a fully associative cache as 0xFFFF.
		 * Overwritten by associativity as determined via CPUID.4
		 * if available.
		 */
		if (assoc == 6) {
			assoc = 8;
		} else if (assoc == 8) {
			assoc = 16;
		} else if (assoc == 0xF) {
			assoc = 0xFFFF;
		}
		info_p->cpuid_cache_L2_associativity = assoc;
		info_p->cpuid_cache_size       = bitfield32(reg[ecx], 31, 16);
		cpuid_fn(0x80000008, reg);
		info_p->cpuid_address_bits_physical =
		    bitfield32(reg[eax], 7, 0);
		info_p->cpuid_address_bits_virtual =
		    bitfield32(reg[eax], 15, 8);
	}

	/*
	 * Get processor signature and decode
	 * and bracket this with the approved procedure for reading the
	 * the microcode version number a.k.a. signature a.k.a. BIOS ID
	 */
	wrmsr64(MSR_IA32_BIOS_SIGN_ID, 0);
	cpuid_fn(1, reg);
	info_p->cpuid_microcode_version =
	    (uint32_t) (rdmsr64(MSR_IA32_BIOS_SIGN_ID) >> 32);
	info_p->cpuid_signature = reg[eax];
	info_p->cpuid_stepping  = bitfield32(reg[eax], 3, 0);
	info_p->cpuid_model     = bitfield32(reg[eax], 7, 4);
	info_p->cpuid_family    = bitfield32(reg[eax], 11, 8);
	info_p->cpuid_type      = bitfield32(reg[eax], 13, 12);
	info_p->cpuid_extmodel  = bitfield32(reg[eax], 19, 16);
	info_p->cpuid_extfamily = bitfield32(reg[eax], 27, 20);
	info_p->cpuid_brand     = bitfield32(reg[ebx], 7, 0);
	info_p->cpuid_features  = quad(reg[ecx], reg[edx]);

	/* Get "processor flag"; necessary for microcode update matching */
	info_p->cpuid_processor_flag = (rdmsr64(MSR_IA32_PLATFORM_ID) >> 50) & 0x7;

	/* Fold extensions into family/model */
	if (info_p->cpuid_family == 0x0f) {
		info_p->cpuid_family += info_p->cpuid_extfamily;
	}
	if (info_p->cpuid_family == 0x0f || info_p->cpuid_family == 0x06) {
		info_p->cpuid_model += (info_p->cpuid_extmodel << 4);
	}

	if (info_p->cpuid_features & CPUID_FEATURE_HTT) {
		info_p->cpuid_logical_per_package =
		    bitfield32(reg[ebx], 23, 16);
	} else {
		info_p->cpuid_logical_per_package = 1;
	}

	if (info_p->cpuid_max_ext >= 0x80000001) {
		cpuid_fn(0x80000001, reg);
		info_p->cpuid_extfeatures =
		    quad(reg[ecx], reg[edx]);
	}

	DBG(" max_basic           : %d\n", info_p->cpuid_max_basic);
	DBG(" max_ext             : 0x%08x\n", info_p->cpuid_max_ext);
	DBG(" vendor              : %s\n", info_p->cpuid_vendor);
	DBG(" brand_string        : %s\n", info_p->cpuid_brand_string);
	DBG(" signature           : 0x%08x\n", info_p->cpuid_signature);
	DBG(" stepping            : %d\n", info_p->cpuid_stepping);
	DBG(" model               : %d\n", info_p->cpuid_model);
	DBG(" family              : %d\n", info_p->cpuid_family);
	DBG(" type                : %d\n", info_p->cpuid_type);
	DBG(" extmodel            : %d\n", info_p->cpuid_extmodel);
	DBG(" extfamily           : %d\n", info_p->cpuid_extfamily);
	DBG(" brand               : %d\n", info_p->cpuid_brand);
	DBG(" features            : 0x%016llx\n", info_p->cpuid_features);
	DBG(" extfeatures         : 0x%016llx\n", info_p->cpuid_extfeatures);
	DBG(" logical_per_package : %d\n", info_p->cpuid_logical_per_package);
	DBG(" microcode_version   : 0x%08x\n", info_p->cpuid_microcode_version);

	/* Fold in the Invariant TSC feature bit, if present */
	if (info_p->cpuid_max_ext >= 0x80000007) {
		cpuid_fn(0x80000007, reg);
		info_p->cpuid_extfeatures |=
		    reg[edx] & (uint32_t)CPUID_EXTFEATURE_TSCI;
		DBG(" extfeatures         : 0x%016llx\n",
		    info_p->cpuid_extfeatures);
	}

	if (info_p->cpuid_max_basic >= 0x5) {
		cpuid_mwait_leaf_t      *cmp = &info_p->cpuid_mwait_leaf;

		/*
		 * Extract the Monitor/Mwait Leaf info:
		 */
		cpuid_fn(5, reg);
		cmp->linesize_min = reg[eax];
		cmp->linesize_max = reg[ebx];
		cmp->extensions   = reg[ecx];
		cmp->sub_Cstates  = reg[edx];
		info_p->cpuid_mwait_leafp = cmp;

		DBG(" Monitor/Mwait Leaf:\n");
		DBG("  linesize_min : %d\n", cmp->linesize_min);
		DBG("  linesize_max : %d\n", cmp->linesize_max);
		DBG("  extensions   : %d\n", cmp->extensions);
		DBG("  sub_Cstates  : 0x%08x\n", cmp->sub_Cstates);
	}

	if (info_p->cpuid_max_basic >= 0x6) {
		cpuid_thermal_leaf_t    *ctp = &info_p->cpuid_thermal_leaf;

		/*
		 * The thermal and Power Leaf:
		 */
		cpuid_fn(6, reg);
		ctp->sensor               = bitfield32(reg[eax], 0, 0);
		ctp->dynamic_acceleration = bitfield32(reg[eax], 1, 1);
		ctp->invariant_APIC_timer = bitfield32(reg[eax], 2, 2);
		ctp->core_power_limits    = bitfield32(reg[eax], 4, 4);
		ctp->fine_grain_clock_mod = bitfield32(reg[eax], 5, 5);
		ctp->package_thermal_intr = bitfield32(reg[eax], 6, 6);
		ctp->thresholds           = bitfield32(reg[ebx], 3, 0);
		ctp->ACNT_MCNT            = bitfield32(reg[ecx], 0, 0);
		ctp->hardware_feedback    = bitfield32(reg[ecx], 1, 1);
		ctp->energy_policy        = bitfield32(reg[ecx], 3, 3);
		info_p->cpuid_thermal_leafp = ctp;

		DBG(" Thermal/Power Leaf:\n");
		DBG("  sensor               : %d\n", ctp->sensor);
		DBG("  dynamic_acceleration : %d\n", ctp->dynamic_acceleration);
		DBG("  invariant_APIC_timer : %d\n", ctp->invariant_APIC_timer);
		DBG("  core_power_limits    : %d\n", ctp->core_power_limits);
		DBG("  fine_grain_clock_mod : %d\n", ctp->fine_grain_clock_mod);
		DBG("  package_thermal_intr : %d\n", ctp->package_thermal_intr);
		DBG("  thresholds           : %d\n", ctp->thresholds);
		DBG("  ACNT_MCNT            : %d\n", ctp->ACNT_MCNT);
		DBG("  ACNT2                : %d\n", ctp->hardware_feedback);
		DBG("  energy_policy        : %d\n", ctp->energy_policy);
	}

	if (info_p->cpuid_max_basic >= 0xa) {
		cpuid_arch_perf_leaf_t  *capp = &info_p->cpuid_arch_perf_leaf;

		/*
		 * Architectural Performance Monitoring Leaf:
		 */
		cpuid_fn(0xa, reg);
		capp->version       = bitfield32(reg[eax], 7, 0);
		capp->number        = bitfield32(reg[eax], 15, 8);
		capp->width         = bitfield32(reg[eax], 23, 16);
		capp->events_number = bitfield32(reg[eax], 31, 24);
		capp->events        = reg[ebx];
		capp->fixed_number  = bitfield32(reg[edx], 4, 0);
		capp->fixed_width   = bitfield32(reg[edx], 12, 5);
		info_p->cpuid_arch_perf_leafp = capp;

		DBG(" Architectural Performance Monitoring Leaf:\n");
		DBG("  version       : %d\n", capp->version);
		DBG("  number        : %d\n", capp->number);
		DBG("  width         : %d\n", capp->width);
		DBG("  events_number : %d\n", capp->events_number);
		DBG("  events        : %d\n", capp->events);
		DBG("  fixed_number  : %d\n", capp->fixed_number);
		DBG("  fixed_width   : %d\n", capp->fixed_width);
	}

	if (info_p->cpuid_max_basic >= 0xd) {
		cpuid_xsave_leaf_t      *xsp;
		/*
		 * XSAVE Features:
		 */
		xsp = &info_p->cpuid_xsave_leaf[0];
		info_p->cpuid_xsave_leafp = xsp;
		xsp->extended_state[eax] = 0xd;
		xsp->extended_state[ecx] = 0;
		cpuid(xsp->extended_state);
		DBG(" XSAVE Main leaf:\n");
		DBG("  EAX           : 0x%x\n", xsp->extended_state[eax]);
		DBG("  EBX           : 0x%x\n", xsp->extended_state[ebx]);
		DBG("  ECX           : 0x%x\n", xsp->extended_state[ecx]);
		DBG("  EDX           : 0x%x\n", xsp->extended_state[edx]);

		xsp = &info_p->cpuid_xsave_leaf[1];
		xsp->extended_state[eax] = 0xd;
		xsp->extended_state[ecx] = 1;
		cpuid(xsp->extended_state);
		DBG(" XSAVE Sub-leaf1:\n");
		DBG("  EAX           : 0x%x\n", xsp->extended_state[eax]);
		DBG("  EBX           : 0x%x\n", xsp->extended_state[ebx]);
		DBG("  ECX           : 0x%x\n", xsp->extended_state[ecx]);
		DBG("  EDX           : 0x%x\n", xsp->extended_state[edx]);
	}

	if (info_p->cpuid_model >= CPUID_MODEL_IVYBRIDGE) {
		/*
		 * Leaf7 Features:
		 */
		cpuid_fn(0x7, reg);
		info_p->cpuid_leaf7_features = quad(reg[ecx], reg[ebx]);
		info_p->cpuid_leaf7_extfeatures = reg[edx];

		cpuid_tsx_supported = (reg[ebx] & (CPUID_LEAF7_FEATURE_HLE | CPUID_LEAF7_FEATURE_RTM)) != 0;

		DBG(" Feature Leaf7:\n");
		DBG("  EBX           : 0x%x\n", reg[ebx]);
		DBG("  ECX           : 0x%x\n", reg[ecx]);
		DBG("  EDX           : 0x%x\n", reg[edx]);
	}

	if (info_p->cpuid_max_basic >= 0x15) {
		/*
		 * TCS/CCC frequency leaf:
		 */
		cpuid_fn(0x15, reg);
		info_p->cpuid_tsc_leaf.denominator = reg[eax];
		info_p->cpuid_tsc_leaf.numerator   = reg[ebx];

		DBG(" TSC/CCC Information Leaf:\n");
		DBG("  numerator     : 0x%x\n", reg[ebx]);
		DBG("  denominator   : 0x%x\n", reg[eax]);
	}

	return;
}

static uint32_t
cpuid_set_cpufamily(i386_cpu_info_t *info_p)
{
	uint32_t cpufamily = CPUFAMILY_UNKNOWN;

	switch (info_p->cpuid_family) {
	case 6:
		switch (info_p->cpuid_model) {
		case 23:
			cpufamily = CPUFAMILY_INTEL_PENRYN;
			break;
		case CPUID_MODEL_NEHALEM:
		case CPUID_MODEL_FIELDS:
		case CPUID_MODEL_DALES:
		case CPUID_MODEL_NEHALEM_EX:
			cpufamily = CPUFAMILY_INTEL_NEHALEM;
			break;
		case CPUID_MODEL_DALES_32NM:
		case CPUID_MODEL_WESTMERE:
		case CPUID_MODEL_WESTMERE_EX:
			cpufamily = CPUFAMILY_INTEL_WESTMERE;
			break;
		case CPUID_MODEL_SANDYBRIDGE:
		case CPUID_MODEL_JAKETOWN:
			cpufamily = CPUFAMILY_INTEL_SANDYBRIDGE;
			break;
		case CPUID_MODEL_IVYBRIDGE:
		case CPUID_MODEL_IVYBRIDGE_EP:
			cpufamily = CPUFAMILY_INTEL_IVYBRIDGE;
			break;
		case CPUID_MODEL_HASWELL:
		case CPUID_MODEL_HASWELL_EP:
		case CPUID_MODEL_HASWELL_ULT:
		case CPUID_MODEL_CRYSTALWELL:
			cpufamily = CPUFAMILY_INTEL_HASWELL;
			break;
		case CPUID_MODEL_BROADWELL:
		case CPUID_MODEL_BRYSTALWELL:
			cpufamily = CPUFAMILY_INTEL_BROADWELL;
			break;
		case CPUID_MODEL_SKYLAKE:
		case CPUID_MODEL_SKYLAKE_DT:
		case CPUID_MODEL_SKYLAKE_W:
			cpufamily = CPUFAMILY_INTEL_SKYLAKE;
			break;
		case CPUID_MODEL_KABYLAKE:
		case CPUID_MODEL_KABYLAKE_DT:
			cpufamily = CPUFAMILY_INTEL_KABYLAKE;
			break;
		case CPUID_MODEL_ICELAKE:
		case CPUID_MODEL_ICELAKE_H:
		case CPUID_MODEL_ICELAKE_DT:
			cpufamily = CPUFAMILY_INTEL_ICELAKE;
			break;
		}
		break;
	}

	info_p->cpuid_cpufamily = cpufamily;
	DBG("cpuid_set_cpufamily(%p) returning 0x%x\n", info_p, cpufamily);
	return cpufamily;
}
/*
 * Must be invoked either when executing single threaded, or with
 * independent synchronization.
 */
/* AMD early discovery is deliberately pre-admission. No Intel-only MSR
 * protocol, family alias, mitigation override or hosted permission. */
extern enum xnul_plan_status xnul_amd_cache_project(i386_cpu_info_t *,
    const struct xnul_cpu *, enum xnul_geometry_mode);
static struct xnul_cpu xnul_amd_cpu;
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
extern enum xnul_clock_status xnul_legacy_clock_preview(struct xnul_clock_plan *);
struct xnul_clock_plan xnul_amd_clock_preview;
struct xnul_perf_plan xnul_amd_perf_preview;
struct xnul_mca_plan xnul_amd_mca_preview;
struct xnul_mca_snapshot xnul_amd_mca_snapshot;
struct xnul_mca_lifecycle xnul_amd_mca_life;
struct xnul_patch_report xnul_amd_patch_preview;
struct xnul_apic_topology xnul_amd_apic_preview;
extern enum xnul_llc_status xnul_amd_llc_preview(const i386_cpu_info_t *,struct xnul_llc_group *,uint32_t *);
struct xnul_llc_group xnul_amd_llc_geometry;
uint32_t xnul_amd_llc_depth;
struct xnul_membership xnul_amd_membership_preview;
struct xnul_mem_caps xnul_amd_mem_preview;
struct xnul_mem_snapshot xnul_amd_mem_snapshot;
uint32_t xnul_amd_mtrr_lookup_live[14];
struct xnul_pat_plan xnul_amd_pat_plan;
uint64_t xnul_amd_pat_bits[6];
uint64_t xnul_amd_pat_reread;
extern boolean_t xnul_mtrr_width_mask(uint32_t, uint64_t *);
extern boolean_t xnul_mtrr_range_within(uint64_t, uint64_t, uint64_t);
struct xnul_xstate_plan xnul_amd_xstate_preview;
struct xnul_xstate_enabled xnul_amd_enabled_preview;
uint32_t xnul_amd_xcr_reads;
#if defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
extern int xnul_fpu_tcg_activate_avx(uint64_t, uint64_t *);
extern int xnul_fpu_tcg_roundtrip(void);
uint64_t xnul_amd_fpu_hw[8];
uint32_t xnul_amd_early_xcr_reads;
uint32_t xnul_amd_clock_before_zero;
extern uint64_t mach_absolute_time(void);
struct xnul_xstate_plan xnul_amd_live_xstate, xnul_amd_live_refresh;
struct xnul_xstate_enabled xnul_amd_live_enabled;
#endif

static int
xnul_tcg_xcr_read(void *ctx, uint64_t *out)
{
 (void)ctx;
 uint32_t a,b;
 xnul_amd_xcr_reads++;
 __asm__ volatile("xgetbv" : "=a"(a),"=d"(b) : "c"(0));
 *out=((uint64_t)b<<32)|a;
 return 1;
}

/* This callback is confined to the explicit isolated TCG fixture build. */
static int
xnul_tcg_mem_read(void *ctx, uint32_t reg, uint64_t *value)
{
 (void)ctx;
 *value = rdmsr64(reg);
 return 1;
}

#endif

static int
xnul_cpuid_read(void *ctx, uint32_t leaf, uint32_t sub, struct xnul_regs *out)
{
 (void)ctx;
 uint32_t r[4] = {leaf, 0, sub, 0};
 cpuid(r);
 out->a = r[eax]; out->b = r[ebx]; out->c = r[ecx]; out->d = r[edx];
 return 1;
}

static __attribute__((noinline)) void
xnul_amd_discover_cpu(i386_cpu_info_t *info, struct xnul_mem_caps *mem_out,
    struct xnul_xstate_plan *xs_out, struct xnul_tsc_feature *tf_out)
{
 /* Construct only an unpublished record, not an in-place public refresh. */
 if (cpuid_cpu_infop)
  panic("AMD discovery requires unpublished metadata");
 bzero(info,sizeof(*info));
 enum xnul_geometry_mode mode = XNUL_NATIVE_ONLY;
 enum xnul_discovery_status xnul_amd_discovery_status;
 enum xnul_plan_status xnul_amd_projection_status;
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
 /* Compiled only into the isolated diagnostic executable; never admission. */
 mode = XNUL_EXPLICIT_TCG_FIXTURE;
 xnul_amd_discovery_status = xnul_discover_tcg_cache(xnul_cpuid_read, NULL, &xnul_amd_cpu);
#else
 xnul_amd_discovery_status = xnul_discover(xnul_cpuid_read, NULL, &xnul_amd_cpu);
#endif
 if (xnul_amd_discovery_status != XNUL_OK &&
     !(mode == XNUL_EXPLICIT_TCG_FIXTURE && xnul_amd_discovery_status == XNUL_PARTIAL))
  panic("AMD discovery rejected: %d", xnul_amd_discovery_status);
 xnul_amd_projection_status = xnul_amd_cache_project(info, &xnul_amd_cpu, mode);
 if (xnul_amd_projection_status != XNUL_PLAN_OK)
  panic("AMD cache projection rejected: %d", xnul_amd_projection_status);
 /* Identity and raw feature snapshot. Unknown microcode stays unpublished. */
 uint32_t r[4];
 cpuid_fn(0, r); info->cpuid_max_basic = r[eax];
 bcopy(&r[ebx], &info->cpuid_vendor[0], 4);
 bcopy(&r[edx], &info->cpuid_vendor[4], 4);
 bcopy(&r[ecx], &info->cpuid_vendor[8], 4);
 info->cpuid_vendor[12] = 0;
 cpuid_fn(0x80000000, r); info->cpuid_max_ext = r[eax];
 cpuid_fn(1, r); info->cpuid_signature = r[eax];
 info->cpuid_features = quad(r[ecx], r[edx]);
 info->cpuid_extmodel = bitfield32(r[eax], 19, 16);
 info->cpuid_extfamily = bitfield32(r[eax], 27, 20);
 info->cpuid_type = bitfield32(r[eax], 13, 12);
 info->cpuid_brand = bitfield32(r[ebx], 7, 0);
 info->cpuid_cpu_type = CPU_TYPE_X86;
 /* The pinned Darwin loader grades ARCH1 hosts for generic x86_64.
  * Do not advertise x86_64h before extended-state runtime qualification. */
 info->cpuid_cpu_subtype = CPU_SUBTYPE_X86_ARCH1;
 info->cpuid_cpufamily = CPUFAMILY_UNKNOWN;
 info->cpuid_model_string = "";
 struct xnul_mem_caps mem;
 if (xnul_mem_probe(xnul_cpuid_read, NULL, XNUL_MEM_STANDALONE, &mem) != XNUL_MEM_OK)
  panic("AMD address capability rejected");
 info->cpuid_address_bits_physical = mem.phys_bits;
 info->cpuid_address_bits_virtual = mem.linear_bits;
 _Static_assert(sizeof(struct x86_avx_thread_state)==832, "XNU AVX layout");
 struct xnul_xstate_plan xs;
 if (xnul_xstate_probe(xnul_cpuid_read, NULL, 0, &xs) != XNUL_XSTATE_OK)
  panic("AMD extended state layout rejected");
 if (xs.xsave) {
  bcopy(xs.leaf0, info->cpuid_xsave_leaf[0].extended_state, sizeof(xs.leaf0));
  bcopy(xs.leaf1, info->cpuid_xsave_leaf[1].extended_state, sizeof(xs.leaf1));
  info->cpuid_xsave_leafp = &info->cpuid_xsave_leaf[0];
 }

 if (info->cpuid_max_ext >= 0x80000004) {
  char brand[49];
  for (unsigned i=0; i<3; ++i) {
   cpuid_fn(0x80000002+i, r);
   bcopy(r, brand+16*i, 16);
  }
  brand[48]=0;
  const char *start=brand;
  while (*start==' ') ++start;
  strlcpy(info->cpuid_brand_string, start, sizeof(info->cpuid_brand_string));
 }

 struct xnul_tlb_plan tlb;
 _Static_assert(sizeof(info->cpuid_tlb)==sizeof(tlb.entries),"TLB layout");
 _Static_assert(TLB_INST==0 && TLB_DATA==1 && TLB_SMALL==0 && TLB_LARGE==1,"TLB axes");
 _Static_assert(__builtin_offsetof(i386_cpu_info_t, cpuid_tlb)==0x16c,"TLB ABI");
 if (xnul_amd_tlb_probe(xnul_cpuid_read, NULL, &tlb)!=XNUL_OK)
  panic("AMD TLB capability preview rejected");
 bcopy(tlb.entries,info->cpuid_tlb,sizeof(tlb.entries));
 struct xnul_tsc_feature tf;
 _Static_assert(CPUID_EXTFEATURE_TSCI==(1ULL<<8),"TSCI ABI");
 _Static_assert(__builtin_offsetof(i386_cpu_info_t,cpuid_extfeatures)==0x60,"extfeature ABI");
 if (xnul_amd_tsc_feature(xnul_cpuid_read,NULL,&tf)!=XNUL_OK)
  panic("AMD TSC feature discovery rejected");
 info->cpuid_extfeatures=tf.projected;
 if (tf_out) *tf_out=tf;
 struct xnul_monitor_plan monitor;
 _Static_assert(__builtin_offsetof(i386_cpu_info_t,cpuid_mwait_leaf)==0x100,"monitor ABI");
 _Static_assert(__builtin_offsetof(i386_cpu_info_t,cpuid_mwait_leafp)==0x1a8,"monitor pointer ABI");
 if (xnul_monitor_probe(xnul_cpuid_read,NULL,0,&monitor)!=XNUL_MONITOR_OK)
  panic("AMD monitor capability discovery rejected");
 if (monitor.line_valid) {
  info->cpuid_mwait_leaf.linesize_min=monitor.min_line;
  info->cpuid_mwait_leaf.linesize_max=monitor.max_line;
  info->cpuid_mwait_leaf.extensions=monitor.raw[2]&3u;
  /* Intel-specific C-state enumeration is not projected for AMD. */
  info->cpuid_mwait_leaf.sub_Cstates=0;
  info->cpuid_mwait_leafp=&info->cpuid_mwait_leaf;
 }
 if (info->cpuid_max_basic >= 7) {
  cpuid_fn(7, r); info->cpuid_leaf7_features = quad(r[ecx], r[ebx]);
  info->cpuid_leaf7_extfeatures = r[edx];
 }
 *mem_out=mem;
 *xs_out=xs;
}

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
/* Called only after the exact existing native Milan TCG UP PM gate.
 * Private local snapshot; never publish cpuid_cpu_infop or activate xstate. */
void xnul_amd_native_discover_cpu(void);
__attribute__((noinline)) void
xnul_amd_native_discover_cpu(void)
{
 i386_cpu_info_t info={0};
 struct xnul_mem_caps mem;
 struct xnul_xstate_plan xs;
 if (cpuid_cpu_infop || real_ncpus!=1 || cpu_number()!=0 ||
     ml_get_interrupts_enabled())
  panic("AMD native discovery context rejected");
 xnul_amd_discover_cpu(&info,&mem,&xs,NULL);
 if (cpuid_cpu_infop)
  panic("AMD native discovery unexpectedly published");
}
#endif

static void
xnul_amd_prepare(i386_cpu_info_t *info, boolean_t private_identity)
{
 struct xnul_mem_caps mem;
 struct xnul_xstate_plan xs;
 uint32_t r[4];
 xnul_amd_discover_cpu(info,&mem,&xs,NULL);
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
 /* Read only the explicit TCG model register. QEMU's configured
  * patch revision is not a physical microcode or mitigation result. */
 _Static_assert(__builtin_offsetof(i386_cpu_info_t,cpuid_microcode_version)==0x168,"microcode ABI");
 uint64_t virtual_patch;
 if (!xnul_tcg_mem_read(NULL,0x8b,&virtual_patch) ||
     xnul_amd_patch_report(virtual_patch,XNUL_PATCH_TCG_MODEL,&xnul_amd_patch_preview)!=XNUL_PATCH_OK)
  panic("AMD virtual patch metadata rejected");
 if (xnul_apic_topology_probe(xnul_cpuid_read,NULL,&xnul_amd_apic_preview)!=XNUL_OK)
  panic("AMD APIC identity preview rejected");
 /* Verify consistency with the homogeneous package plan, not AP startup. */
 if (xnul_amd_apic_preview.logical_per_package!=info->cpuid_logical_per_package ||
     xnul_amd_apic_preview.threads_per_core*info->cpuid_cores_per_package!=info->cpuid_logical_per_package)
  panic("AMD APIC topology mismatch");
 if (xnul_amd_llc_preview(info,&xnul_amd_llc_geometry,&xnul_amd_llc_depth)!=XNUL_LLC_OK)
  panic("AMD cache group preview rejected");
 /* The current diagnostic fixture has exactly one active CPU.
  * Its observed membership is self only, not an SMP observation. */
 if (info->thread_count!=1 || info->core_count!=1)
  panic("AMD membership preview requires UP fixture");
 struct xnul_observed_cpu observed={
  .topo=xnul_amd_apic_preview, .logical_index=0,
  .addressable_slots=xnul_amd_llc_geometry.threads_per_group,
  .observed_members=1
 };
 if (xnul_validate_membership(&observed,1,&xnul_amd_membership_preview)!=XNUL_OK)
  panic("AMD membership preview rejected");
 _Static_assert(__builtin_offsetof(i386_cpu_info_t,cpuid_cpu_type)==0xf8,"type ABI");
 _Static_assert(__builtin_offsetof(i386_cpu_info_t,cpuid_cpu_subtype)==0xfc,"subtype ABI");
 _Static_assert(__builtin_offsetof(i386_cpu_info_t,cpuid_cpufamily)==0x1a0,"family ABI");
 if (xnul_legacy_clock_preview(&xnul_amd_clock_preview) != XNUL_CLOCK_OK)
  panic("AMD clock preview rejected");
 if (xnul_perf_probe(xnul_cpuid_read, NULL, XNUL_PERF_STANDALONE, &xnul_amd_perf_preview) != XNUL_PERF_OK)
  panic("AMD performance capability preview rejected");
 /* Initialize existing optional facilities without publishing CPU info. */
 i386_lbr_init(info, true);
 kpc_arch_init();
 if (xnul_mca_probe(xnul_cpuid_read, NULL, XNUL_MCA_STANDALONE, &xnul_amd_mca_preview) != XNUL_MCA_OK)
  panic("AMD MCA capability preview rejected");
 if (xnul_mca_tcg_snapshot(&xnul_amd_mca_preview, xnul_tcg_mem_read, NULL, &xnul_amd_mca_snapshot) != XNUL_MCA_OK)
  panic("AMD virtual MCA snapshot rejected");
 /* Explicit TCG-only read-only readiness preview. No exception activation. */
 const struct xnul_mca_requirements life_req={0,0,0};
 const unsigned mce_enabled=(get_cr4() & CR4_MCE)!=0;
 if(xnul_mca_lifecycle(&xnul_amd_mca_preview,&xnul_amd_mca_snapshot,&life_req,mce_enabled,&xnul_amd_mca_life)!=XNUL_MCA_LIFE_OK)
  panic("AMD MCA lifecycle preview rejected");
 xnul_amd_mem_preview=mem;
 if (xnul_mem_snapshot(&mem, xnul_tcg_mem_read, NULL, &xnul_amd_mem_snapshot) != XNUL_MEM_OK)
  panic("AMD memory snapshot rejected");
 /* Only the explicit UP TCG legacy layout is qualified for this preview.
  * No PAT/MTRR programming, mapping or alias ownership changes. */
 const uint64_t addresses[14]={0,0x7ffff,0x80000,0x9ffff,0xa0000,0xbffff,
  0xc0000,0xfffff,0x100000,0x7fffffff,0x80000000,0xffffffff,
  0x100000000ULL,(1ULL<<40)-1};
 for(unsigned i=0;i<14;i++){
  enum xnul_mem_type t=99;
  if(xnul_mtrr_lookup(&mem,&xnul_amd_mem_snapshot,addresses[i],1,&t)!=XNUL_LOOKUP_OK)
   panic("AMD live legacy MTRR lookup rejected");
  xnul_amd_mtrr_lookup_live[i]=t;
 }
 /* Read-only plan for the pinned pmap slot layout, not actual programming. */
 if (xnul_pat_plan(&mem,xnul_amd_mem_snapshot.pat,&xnul_amd_pat_plan)!=XNUL_MEM_OK)
  panic("AMD PAT slot plan rejected");
 const unsigned shifts[3]={12,21,30};
 for(unsigned i=0;i<3;i++){
  if(xnul_pat_bits(xnul_amd_pat_plan.guarded_index,shifts[i],&xnul_amd_pat_bits[2*i])!=XNUL_MEM_OK ||
     xnul_pat_bits(xnul_amd_pat_plan.wc_index,shifts[i],&xnul_amd_pat_bits[2*i+1])!=XNUL_MEM_OK)
   panic("AMD PAT index rejected");
 }
 if (!xnul_tcg_mem_read(NULL,0x277,&xnul_amd_pat_reread) ||
     xnul_amd_pat_reread!=xnul_amd_mem_snapshot.pat)
  panic("AMD PAT state changed during preview");
 /* Snapshot-only page classification; neither mapping nor PAT activation. */
 struct xnul_pat_view observed_pat,planned_pat;
 if(xnul_pat_decode(xnul_amd_pat_plan.before,&observed_pat)!=XNUL_MEM_OK||
    xnul_pat_decode(xnul_amd_pat_plan.after,&planned_pat)!=XNUL_MEM_OK)
  panic("AMD PAT view rejected");
 uint64_t mask = 0;
 if (!xnul_mtrr_width_mask(mem.phys_bits, &mask))
  panic("AMD MTRR width rejected");
 xnul_amd_xstate_preview=xs;
 if (xnul_xstate_enabled(xnul_cpuid_read,xnul_tcg_xcr_read,NULL,0,&xnul_amd_enabled_preview)!=XNUL_XSTATE_OK)
  panic("AMD enabled xstate observation rejected");
 if (xnul_amd_enabled_preview.osxsave!=xs.osxsave)
  panic("AMD xstate observation changed during discovery");
#if defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 /* This is a live hardware initialization test, not CPU publication.
  * All initial discovery assertions above remain in force. */
 xnul_amd_early_xcr_reads=xnul_amd_xcr_reads;
 if (info->core_count!=1 || info->thread_count!=1 || xs.osxsave ||
     !xs.xsave || !xs.avx || !xs.has_ymm || xs.leaf0[1]!=576 ||
     xs.standard_avx_size!=832 || xnul_amd_early_xcr_reads!=0)
  panic("AMD FPU diagnostic preconditions rejected");
 if (!xnul_fpu_tcg_activate_avx(info->cpuid_features,xnul_amd_fpu_hw))
  panic("AMD FPU diagnostic activation rejected");
 if (xnul_xstate_probe(xnul_cpuid_read,NULL,0,&xnul_amd_live_xstate)!=XNUL_XSTATE_OK ||
     xnul_xstate_enabled(xnul_cpuid_read,xnul_tcg_xcr_read,NULL,0,&xnul_amd_live_enabled)!=XNUL_XSTATE_OK ||
     xnul_xstate_refresh_avx(&xs,&xnul_amd_live_xstate,&xnul_amd_live_enabled,&xnul_amd_live_refresh)!=XNUL_XSTATE_OK)
  panic("AMD live XSAVE metadata rejected");
 if (!xnul_fpu_tcg_roundtrip())
  panic("AMD AVX save/restore diagnostic rejected");
 /* Retain the early diagnostic record, but prepare the private CPU ABI
  * snapshot using the verified current hardware state. Do not publish. */
 cpuid_fn(1,r);
 uint64_t live_features=quad(r[ecx],r[edx]);
 if(r[eax]!=info->cpuid_signature ||
    live_features!=(info->cpuid_features|CPUID_FEATURE_OSXSAVE) ||
    !xnul_amd_live_refresh.osxsave || xnul_amd_live_refresh.host_owned ||
    info->cpuid_xsave_leafp!=&info->cpuid_xsave_leaf[0])
  panic("AMD private CPU xstate publication metadata mismatch");
 info->cpuid_features=live_features;
 bcopy(xnul_amd_live_refresh.leaf0,info->cpuid_xsave_leaf[0].extended_state,sizeof(xnul_amd_live_refresh.leaf0));
 bcopy(xnul_amd_live_refresh.leaf1,info->cpuid_xsave_leaf[1].extended_state,sizeof(xnul_amd_live_refresh.leaf1));

 /* Standalone guest clock activation using the measured legacy handoff.
  * No LAPIC interrupt/timer routing or hosted clock ownership changes. */
 xnul_amd_clock_before_zero=!(tscFreq|busFreq|tsc_at_boot|tscFCvtt2n|
     tscFCvtn2t|busFCvtt2n|busFCvtn2t|tscGranularity|bus2tsc);
 if (xnul_amd_clock_before_zero) {
  tsc_init();
  rtclock_early_init();
 } else {
  /* The normal i386_init path now reaches CPUID after clock setup.
   * Validate every published conversion against the same measured packet;
   * never initialize the live nanotime state twice. */
  const struct xnul_clock_plan *p=&xnul_amd_clock_preview;
  if (tscFreq!=p->tsc_hz || busFreq!=p->apic_hz ||
      tsc_at_boot!=p->initial_tsc || tscFCvtt2n!=p->tsc_to_ns ||
      tscFCvtn2t!=p->ns_to_tsc || busFCvtt2n!=p->apic_to_ns ||
      busFCvtn2t!=p->ns_to_apic || tscGranularity!=p->granularity ||
      bus2tsc!=p->apic_to_tsc)
   panic("AMD initialized clock contract mismatch");
 }

#endif





#endif
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 if (private_identity) {
  if (info->cpuid_cpu_type!=CPU_TYPE_X86 || info->cpuid_cpu_subtype!=CPU_SUBTYPE_X86_ARCH1 ||
      info->core_count!=1 || info->thread_count!=1 || xnul_amd_clock_before_zero ||
      !(get_cr4()&CR4_MCE) || cpuid_cpu_infop)
   panic("AMD private boot CPU identity rejected");
  return;
 }
#else
 (void)private_identity;
#endif
 /* Do not publish this snapshot or proceed to unqualified machine paths. */
 panic("AMD machine qualification pending: family=%u model=%u origin=%u",
     info->cpuid_family, info->cpuid_model, xnul_amd_cpu.geometry_origin);
}

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
static boolean_t xnul_amd_boot_identity_ready;
static volatile unsigned xnul_amd_native_identity_ready;
/* Independent native discovery inputs not represented unchanged in
 * the canonical record: raw extended bits and pre-activation leaf1. */
static struct {
 uint64_t raw_ext, leaf1;
 struct xnul_mem_caps mem;
} xnul_amd_native_mem_caps;
#include "topology_input.h"
/* Private pointer-free topology from the completed native identity discovery. */
static struct xnul_apic_topology xnul_amd_native_apic;
/* Retained native pre-activation discovery; refresh checked locally. */
static struct xnul_xstate_plan xnul_amd_native_xstate_before;
/* The canonical XNU CPU record is constructed on the bootstrap CPU.
 * State 1 owns the captured record, 2 admits validated pre-FPU reads,
 * 3 owns refresh, 4 marks the validated final layout.
 * Public pointers remain unpublished until the original validated boundary.
 * A reader never sees an in-progress refresh through this accessor. */
static uint32_t xnul_dp339_generation;
static __attribute__((noinline)) const i386_cpu_info_t *
xnul_dp339_read(void)
{
 uint32_t state=__atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE);
 if (state==2 || state==4) return &cpuid_cpu_info;
 return NULL;
}
static __attribute__((noinline)) void
xnul_dp339_capture(const i386_cpu_info_t *src)
{
 uint32_t expected=0;
 if (cpuid_cpu_infop || src->cpuid_mwait_leafp || src->cpuid_thermal_leafp ||
     src->cpuid_arch_perf_leafp || src->cpuid_xsave_leafp!=&src->cpuid_xsave_leaf[0] ||
     src->cpuid_xsave_leaf[0].extended_state[ebx]!=576 ||
     (src->cpuid_features&CPUID_FEATURE_OSXSAVE) ||
     !__atomic_compare_exchange_n(&xnul_dp339_generation,&expected,1,FALSE,
        __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
  panic("AMD private FPU capture context");
 cpuid_cpu_info=*src;
 cpuid_cpu_info.cpuid_xsave_leafp=&cpuid_cpu_info.cpuid_xsave_leaf[0];
}
static __attribute__((noinline)) const i386_cpu_info_t *
xnul_dp339_fpu_record(unsigned phase,uint64_t features,uint64_t leaf7,
    const struct xnul_xstate_plan *now)
{
 const i386_cpu_info_t *src=&cpuid_cpu_info;
 uint32_t expected=phase?2:1;
 /* Caller has already validated the native context and AVX transition. */
 if (__atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE)!=expected || cpuid_cpu_infop ||
     src->cpuid_xsave_leafp!=&src->cpuid_xsave_leaf[0] ||
     src->cpuid_leaf7_features!=leaf7 ||
     features!=(src->cpuid_features|(phase?CPUID_FEATURE_OSXSAVE:0)) ||
     memcmp(src->cpuid_xsave_leaf[0].extended_state,
        xnul_amd_native_xstate_before.leaf0,sizeof(now->leaf0)) ||
     memcmp(src->cpuid_xsave_leaf[1].extended_state,
        xnul_amd_native_xstate_before.leaf1,sizeof(now->leaf1)))
  panic("AMD private FPU generation mismatch");
 if (phase) {
  if (now->leaf0[1]!=sizeof(struct x86_avx_thread_state) ||
      !__atomic_compare_exchange_n(&xnul_dp339_generation,&expected,3,FALSE,
        __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
   panic("AMD private FPU successor context");
  cpuid_cpu_info.cpuid_features=features;
  bcopy(now->leaf0,cpuid_cpu_info.cpuid_xsave_leaf[0].extended_state,sizeof(now->leaf0));
  bcopy(now->leaf1,cpuid_cpu_info.cpuid_xsave_leaf[1].extended_state,sizeof(now->leaf1));
 }
 if (src->cpuid_features!=features ||
     memcmp(src->cpuid_xsave_leaf[0].extended_state,now->leaf0,sizeof(now->leaf0)) ||
     memcmp(src->cpuid_xsave_leaf[1].extended_state,now->leaf1,sizeof(now->leaf1)))
  panic("AMD private FPU generation read mismatch");
 if (phase) __atomic_store_n(&xnul_dp339_generation,4,__ATOMIC_RELEASE);
 else if (!__atomic_compare_exchange_n(&xnul_dp339_generation,&expected,2,FALSE,
     __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
  panic("AMD FPU preactivation ownership rejected");
 return src;
}

static boolean_t
xnul_amd_up_cache_input_valid(const i386_cpu_info_t *info)
{
 for (unsigned i=0;i<LCACHE_MAX;i++)
  if (info->cache_size[i] && (info->cache_sharing[i]!=1 || !info->cache_partitions[i]))
   return FALSE;
 return TRUE;
}
static boolean_t
xnul_amd_native_topology_check(const i386_cpu_info_t *info,
    struct xnul_apic_topology *apic)
{
 struct xnul_llc_group llc;
 struct xnul_membership membership;
 struct xnul_observed_cpu observed;
 uint32_t depth;
 if (info->core_count!=1 || info->thread_count!=1 ||
     info->cpuid_cores_per_package!=1 || info->cpuid_logical_per_package!=1 ||
     !info->cache_linesize ||
     xnul_apic_topology_probe(xnul_cpuid_read,NULL,apic)!=XNUL_OK ||
     apic->logical_per_package!=info->cpuid_logical_per_package ||
     apic->threads_per_core*info->cpuid_cores_per_package!=info->cpuid_logical_per_package ||
     xnul_amd_llc_preview(info,&llc,&depth)!=XNUL_LLC_OK)
  return FALSE;
 if (!xnul_amd_up_cache_input_valid(info)) return FALSE;
 observed=(struct xnul_observed_cpu){.topo=*apic,.logical_index=0,
   .addressable_slots=llc.threads_per_group,.observed_members=1};
 return xnul_validate_membership(&observed,1,&membership)==XNUL_OK &&
     membership.members==1 && membership.active_count==1 && membership.addressable_slots==1;
}


extern unsigned xnul_native_early_clock_is_active(void);
/* This bounded pre-SMP diagnostic owns only CPU type/subtype, not the
 * legacy prepared snapshot, xstate activation or public CPU admission. */
static __attribute__((noinline)) boolean_t
xnul_amd_native_boot_identity(cpu_type_t *type,cpu_subtype_t *subtype)
{
 extern boolean_t smp_initialized;
 i386_cpu_info_t info={0};
 struct xnul_mem_caps mem;
 struct xnul_xstate_plan xs;
 struct xnul_tsc_feature tf;
 cpu_data_t *cdp=current_cpu_datap();
 if (xnul_native_early_clock_is_active()!=1 || smp_initialized ||
     !cdp || cdp->cpu_running || type!=&cdp->cpu_type ||
     subtype!=&cdp->cpu_subtype || cpuid_cpu_infop ||
     xnul_amd_boot_identity_ready || xnul_amd_native_identity_ready ||
     real_ncpus!=1 || cpu_number()!=0 || ml_get_interrupts_enabled() ||
     !(get_cr4()&CR4_MCE))
  panic("AMD native pre-SMP identity context rejected");
 xnul_amd_discover_cpu(&info,&mem,&xs,&tf);
 if (info.cpuid_cpu_type!=CPU_TYPE_X86 ||
     info.cpuid_cpu_subtype!=CPU_SUBTYPE_X86_ARCH1 ||
     info.core_count!=1 || info.thread_count!=1 || xs.osxsave ||
     cpuid_cpu_infop || xnul_amd_boot_identity_ready || smp_initialized)
  panic("AMD native pre-SMP identity discovery rejected");
 if (info.cpuid_extfeatures!=tf.projected ||
     mem.max_ext!=info.cpuid_max_ext || mem.phys_bits!=info.cpuid_address_bits_physical ||
     mem.linear_bits!=info.cpuid_address_bits_virtual ||
     info.cpuid_leaf7_extfeatures>0xffffffffULL)
  panic("AMD native memory capability discovery mismatch");
 if (!xnul_amd_native_topology_check(&info,&xnul_amd_native_apic))
  panic("AMD native UP topology discovery rejected");
 xnul_amd_native_xstate_before=xs;
 xnul_dp339_capture(&info);
 xnul_amd_native_mem_caps.raw_ext=tf.raw_ext;
 xnul_amd_native_mem_caps.leaf1=info.cpuid_features;
 xnul_amd_native_mem_caps.mem=mem;
 *type=info.cpuid_cpu_type;*subtype=info.cpuid_cpu_subtype;
 xnul_amd_native_identity_ready=1;
 return TRUE;
}
boolean_t xnul_amd_boot_cpu_identity(cpu_type_t *,cpu_subtype_t *);
boolean_t
xnul_amd_boot_cpu_identity(cpu_type_t *type,cpu_subtype_t *subtype)
{
 uint32_t r[4];cpuid_fn(0,r);
 if(r[ebx]!=0x68747541u||r[edx]!=0x69746e65u||r[ecx]!=0x444d4163u)return FALSE;
 cpuid_fn(1,r);
 if((r[eax]&0x0fff0ff0u)!=0x00a00f10u||!(r[ecx]&(1u<<31))||
    real_ncpus!=1||cpu_number()!=0||ml_get_interrupts_enabled()||
    cpuid_cpu_infop||xnul_amd_boot_identity_ready||!(get_cr4()&CR4_MCE))
  panic("AMD private boot CPU context rejected");
 if (xnul_native_early_clock_is_active())
  return xnul_amd_native_boot_identity(type,subtype);
 xnul_amd_prepare(&cpuid_cpu_info,TRUE);
 *type=cpuid_cpu_info.cpuid_cpu_type;*subtype=cpuid_cpu_info.cpuid_cpu_subtype;
 xnul_amd_boot_identity_ready=TRUE;
 return TRUE;
}
boolean_t xnul_amd_native_nx_capability(boolean_t *);
__attribute__((noinline)) boolean_t
xnul_amd_native_nx_capability(boolean_t *supported)
{
 extern boolean_t smp_initialized;
 uint32_t r[4];
 boolean_t raw,saved,projected,nxe;
 if (!xnul_native_early_clock_is_active()) {
  if (xnul_amd_native_identity_ready) panic("AMD native NX inconsistent route");
  return FALSE;
 }
 cpuid_fn(0,r);
 if (!supported || xnul_native_early_clock_is_active()!=1 ||
     !xnul_amd_native_identity_ready || xnul_amd_boot_identity_ready ||
     cpuid_cpu_infop || smp_initialized || real_ncpus!=1 || cpu_number()!=0 ||
     !current_cpu_datap()->cpu_running || ml_get_interrupts_enabled() ||
     !(get_cr4()&CR4_MCE) || r[ebx]!=0x68747541u ||
     r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u ||
     r[eax]!=cpuid_cpu_info.cpuid_max_basic)
  panic("AMD native NX context rejected");
 cpuid_fn(1,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     (r[eax]&0x0fff0ff0u)!=0x00a00f10u || !(r[ecx]&(1u<<31)))
  panic("AMD native NX identity mismatch");
 cpuid_fn(0x80000000,r);
 if (r[eax]<0x80000001u || r[eax]!=cpuid_cpu_info.cpuid_max_ext)
  panic("AMD native NX leaf unavailable");
 cpuid_fn(0x80000001,r);
 raw=!!(r[edx]&(1u<<20));
 saved=!!(xnul_amd_native_mem_caps.raw_ext&(1ULL<<20));
 projected=!!(cpuid_cpu_info.cpuid_extfeatures&CPUID_EXTFEATURE_XD);
 nxe=!!(rdmsr64(MSR_IA32_EFER)&MSR_IA32_EFER_NXE);
 if (!raw || raw!=saved || raw!=projected || !nxe)
  panic("AMD native NX capability or enabled state rejected");
 *supported=projected;
 return TRUE;
}
/* Validate live pre-VM capabilities at the actual pmap consumer. */
static boolean_t
xnul_amd_native_pmap_features(uint64_t *basic,uint64_t *leaf)
{
 extern boolean_t smp_initialized;
 uint32_t r[4];
 struct xnul_regs leaf7;
 uint64_t live1,live7,mask7;
 cpu_data_t *cdp;
 if (!xnul_native_early_clock_is_active()) {
  if (xnul_amd_native_identity_ready) panic("AMD native pmap inconsistent route");
  return FALSE;
 }
 cdp=current_cpu_datap();
 cpuid_fn(0,r);
 if (xnul_native_early_clock_is_active()!=1 ||
     !xnul_amd_native_identity_ready || xnul_amd_boot_identity_ready ||
     cpuid_cpu_infop || smp_initialized || real_ncpus!=1 || cpu_number()!=0 ||
     !cdp || !cdp->cpu_running || ml_get_interrupts_enabled() ||
     !(get_cr4()&CR4_MCE) || r[ebx]!=0x68747541u ||
     r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u ||
     r[eax]<7 || r[eax]!=cpuid_cpu_info.cpuid_max_basic)
  panic("AMD native pmap preflight context rejected");
 cpuid_fn(1,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     (r[eax]&0x0fff0ff0u)!=0x00a00f10u || !(r[ecx]&(1u<<31)))
  panic("AMD native pmap identity mismatch");
 live1=quad(r[ecx],r[edx]);
 if (!xnul_cpuid_read(NULL,7,0,&leaf7))
  panic("AMD native pmap leaf unavailable");
 live7=quad(leaf7.c,leaf7.b);
 mask7=CPUID_LEAF7_FEATURE_INVPCID|CPUID_LEAF7_FEATURE_SMEP|CPUID_LEAF7_FEATURE_SMAP;
 if (((live1^xnul_amd_native_mem_caps.leaf1)&CPUID_FEATURE_PCID) ||
     ((live7^cpuid_cpu_info.cpuid_leaf7_features)&mask7))
  panic("AMD native pmap capability mismatch");
 *basic=live1;
 *leaf=live7;
 return TRUE;
}
boolean_t xnul_amd_boot_nx_capability(boolean_t *);
uint32_t xnul_amd_boot_nx_report[3];
boolean_t
xnul_amd_boot_nx_capability(boolean_t *supported)
{
 uint32_t r[4];cpuid_fn(0,r);
 if(r[ebx]!=0x68747541u||r[edx]!=0x69746e65u||r[ecx]!=0x444d4163u)return FALSE;
 if(!supported||!xnul_amd_boot_identity_ready||cpuid_cpu_infop||
    real_ncpus!=1||cpu_number()!=0||!current_cpu_datap()->cpu_running||
    ml_get_interrupts_enabled()||!(get_cr4()&CR4_MCE))
  panic("AMD private NX boot context rejected");
 cpuid_fn(0x80000000,r);
 if(r[eax]<0x80000001u)panic("AMD NX capability leaf unavailable");
 cpuid_fn(0x80000001,r);
 boolean_t raw=!!(r[edx]&(1u<<20));
 boolean_t prepared=!!(cpuid_cpu_info.cpuid_extfeatures&CPUID_EXTFEATURE_XD);
 if(raw!=prepared)panic("AMD private NX capability mismatch");
 *supported=raw;
 xnul_amd_boot_nx_report[0]=1;xnul_amd_boot_nx_report[1]=raw;xnul_amd_boot_nx_report[2]=prepared;
 return TRUE;
}
boolean_t xnul_amd_boot_pmap_feature(unsigned int,boolean_t *);
uint32_t xnul_amd_boot_pmap_report[4];
boolean_t
xnul_amd_boot_pmap_feature(unsigned int selector,boolean_t *supported)
{
 uint32_t r[4];
 if (xnul_native_early_clock_is_active()) {
  boolean_t nx=FALSE;
  uint64_t live1,live7;
  extern int nx_enabled;
  if (!supported || selector>3 ||
      !xnul_amd_native_nx_capability(&nx) || !nx || !nx_enabled ||
      !xnul_amd_native_pmap_features(&live1,&live7))
   panic("AMD native pmap consumer context rejected");
  switch (selector) {
  case 0: *supported=!!(live1&CPUID_FEATURE_PCID); break;
  case 1: *supported=!!(live7&CPUID_LEAF7_FEATURE_INVPCID); break;
  case 2: *supported=!!(live7&CPUID_LEAF7_FEATURE_SMEP); break;
  case 3: *supported=!!(live7&CPUID_LEAF7_FEATURE_SMAP); break;
  default: panic("AMD native pmap selector rejected");
  }
  return TRUE;
 }
 cpuid_fn(0,r);
 if(r[ebx]!=0x68747541u||r[edx]!=0x69746e65u||r[ecx]!=0x444d4163u)return FALSE;
 if(!supported||selector>3||!xnul_amd_boot_identity_ready||cpuid_cpu_infop||
    real_ncpus!=1||cpu_number()!=0||!current_cpu_datap()->cpu_running||
    ml_get_interrupts_enabled()||!(get_cr4()&CR4_MCE))
  panic("AMD private pmap feature context rejected");
 if(r[eax]<7)panic("AMD private pmap leaf unavailable");
 uint64_t mask,prepared,raw;
 if(selector==0){
  cpuid_fn(1,r);mask=CPUID_FEATURE_PCID;
  prepared=cpuid_cpu_info.cpuid_features;raw=quad(r[ecx],r[edx]);
 }else{
  cpuid_fn(7,r);
  mask=selector==1?CPUID_LEAF7_FEATURE_INVPCID:selector==2?CPUID_LEAF7_FEATURE_SMEP:CPUID_LEAF7_FEATURE_SMAP;
  prepared=cpuid_cpu_info.cpuid_leaf7_features;raw=quad(r[ecx],r[ebx]);
 }
 if((raw&mask)!=(prepared&mask))panic("AMD private pmap capability mismatch");
 *supported=!!(raw&mask);
 xnul_amd_boot_pmap_report[selector]=1u+(unsigned)*supported;
 return TRUE;
}
static boolean_t xnul_amd_native_late_zone_rdrand(boolean_t *);
static boolean_t
xnul_amd_boot_zone_rdrand(boolean_t *supported)
{
 uint32_t r[4];cpuid_fn(0,r);
 /* Native discovery commits a private measured identity and raw CPUID
  * snapshot, not the legacy prepared CPU record. Keep the diagnostic
  * route fail-closed and recheck the hardware at this consumer. */
 unsigned native_active=xnul_native_early_clock_is_active();
 if (native_active || xnul_amd_native_identity_ready) {
  extern boolean_t smp_initialized;
  if (smp_initialized) return xnul_amd_native_late_zone_rdrand(supported);
  cpu_data_t *cdp=current_cpu_datap();
  if (!supported || native_active!=1 || xnul_amd_native_identity_ready!=1 ||
      xnul_amd_boot_identity_ready || cpuid_cpu_infop || smp_initialized ||
      real_ncpus!=1 || cpu_number()!=0 || !cdp || !cdp->cpu_running ||
      ml_get_interrupts_enabled() || !(get_cr4()&CR4_MCE) ||
      r[ebx]!=0x68747541u || r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u ||
      r[eax]<1 || r[eax]!=cpuid_cpu_info.cpuid_max_basic)
   panic("AMD native zone entropy context rejected");
  cpuid_fn(1,r);
  if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
      (r[eax]&0x0fff0ff0u)!=0x00a00f10u || !(r[ecx]&(1u<<31)))
   panic("AMD native zone entropy identity mismatch");
  uint64_t live1=quad(r[ecx],r[edx]);
  boolean_t raw=!!(r[ecx]&(1u<<30));
  if (!raw || !(xnul_amd_native_mem_caps.leaf1&CPUID_FEATURE_RDRAND) ||
      live1!=xnul_amd_native_mem_caps.leaf1)
   panic("AMD native zone hardware entropy unavailable or inconsistent");
  *supported=raw;
  return TRUE;
 }
 if(r[ebx]!=0x68747541u||r[edx]!=0x69746e65u||r[ecx]!=0x444d4163u)return FALSE;
 if(!supported||!xnul_amd_boot_identity_ready||cpuid_cpu_infop||
    real_ncpus!=1||cpu_number()!=0||!current_cpu_datap()->cpu_running||
    ml_get_interrupts_enabled()||!(get_cr4()&CR4_MCE))
  panic("AMD private zone entropy context rejected");
 cpuid_fn(1,r);
 boolean_t raw=!!(r[ecx]&(1u<<30));
 boolean_t prepared=!!(cpuid_cpu_info.cpuid_features&CPUID_FEATURE_RDRAND);
 if(!raw||raw!=prepared)panic("AMD qualified zone hardware entropy unavailable");
 *supported=raw;
 return TRUE;
}
#endif

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
/* AMD architectural enumeration is distinct from an applied mitigation.
 * Missing extended leaves carry no negative capability assertion. */
struct xnul_dp332_policy {
 uint32_t signature, maxext, valid, ext8, ext21, advertised, applied;
};

/* Canonical CPU and VMM records remain unpublished until validation
 * completes. Keep the independent AMD capability policy and publication
 * state; readers never wait on an interrupted bootstrap writer. */
static struct xnul_dp332_policy xnul_amd_policy;
static uint32_t xnul_dp333_state;
static inline boolean_t
xnul_amd_public_ready(void)
{
 return __atomic_load_n(&xnul_dp333_state,__ATOMIC_ACQUIRE)==3;
}
static void xnul_amd_public_refresh(void);
static void xnul_amd_native_fpu_refresh(void);
static boolean_t xnul_amd_fpu_getter_ready(void);
static __attribute__((noinline)) boolean_t
xnul_dp333_claim(uint32_t *state)
{
 uint32_t empty=0;
 return __atomic_compare_exchange_n(state,&empty,1,FALSE,
     __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
static boolean_t
xnul_amd_policy_ready(void)
{
 uint32_t state=__atomic_load_n(&xnul_dp333_state,__ATOMIC_ACQUIRE);
 return state==2 || state==3;
}

static __attribute__((noinline)) void
xnul_dp332_decode(struct xnul_dp332_policy *p, uint32_t sig,
    uint32_t maxext, uint32_t ext8, uint32_t ext21)
{
 *p=(struct xnul_dp332_policy){.signature=sig,.maxext=maxext};
 if (maxext>=0x80000008u) {
  p->valid|=1; p->ext8=ext8;
  p->advertised=((ext8>>12)&1u)|(((ext8>>14)&3u)<<1);
 }
 if (maxext>=0x80000021u) {
  p->valid|=2; p->ext21=ext21;
  p->advertised|=((ext21>>27)&15u)<<3;
 }
 /* applied=0: no mitigation attestation, not a vulnerability verdict. */
}
static __attribute__((noinline)) void
xnul_dp332_collect(struct xnul_dp332_policy *p)
{
 uint32_t r[4],sig,maxext,ext8=0,ext21=0;
 do_cpuid(1,r);sig=r[eax];
 do_cpuid(0x80000000,r);maxext=r[eax];
 if (maxext>=0x80000008u) {do_cpuid(0x80000008,r);ext8=r[ebx];}
 if (maxext>=0x80000021u) {do_cpuid(0x80000021,r);ext21=r[eax];}
 xnul_dp332_decode(p,sig,maxext,ext8,ext21);
}
#endif

static __attribute__((noinline)) void
xnul_cpuid_rebuild(boolean_t explicit_refresh __unused)
{
	i386_cpu_info_t         *info_p = &cpuid_cpu_info;
	boolean_t               enable_x86_64h = TRUE;

	/* Dispatch before Intel-only pre-CPUID workarounds and MSRs. */
	uint32_t vendor[4];
	cpuid_fn(0, vendor);
	if (vendor[ebx] == 0x68747541 && vendor[edx] == 0x69746e65 &&
	    vendor[ecx] == 0x444d4163) {
		#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
        /* The native private route has not admitted public metadata.
         * Do not start the legacy destructive preview on a shared record. */
        if (xnul_amd_native_identity_ready || xnul_native_early_clock_is_active()) {
            if (xnul_amd_public_ready()) {
                if (explicit_refresh) xnul_amd_public_refresh();
                return;
            }
            /* The original init_fpu CPUID refresh runs before general
             * publication. Reuse the already validated FPU transition. */
            if (explicit_refresh &&
                __atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE)==2) {
                xnul_amd_native_fpu_refresh();
                return;
            }
            panic("AMD native public CPU admission remains unqualified");
        }
        if (xnul_amd_boot_identity_ready)
            panic("AMD admission remains unqualified after boot CPU identity");
#endif
        xnul_amd_prepare(info_p,FALSE);
		panic("AMD admission remains unqualified");
	}
	if (vendor[ebx] != 0x756e6547 || vendor[edx] != 0x49656e69 ||
	    vendor[ecx] != 0x6c65746e) {
		panic("Unsupported CPU vendor");
	}

	/* Perform pre-cpuid workarounds (since their effects impact values returned via cpuid) */
	cpuid_do_precpuid_was();

	cpuid_set_generic_info(info_p);

	/* verify we are running on a supported CPU */
	if ((strncmp(CPUID_VID_INTEL, info_p->cpuid_vendor,
	    min(strlen(CPUID_STRING_UNKNOWN) + 1,
	    sizeof(info_p->cpuid_vendor)))) ||
	    (cpuid_set_cpufamily(info_p) == CPUFAMILY_UNKNOWN)) {
		panic("Unsupported CPU");
	}

	info_p->cpuid_cpu_type = CPU_TYPE_X86;

	if (!PE_parse_boot_argn("-enable_x86_64h", &enable_x86_64h, sizeof(enable_x86_64h))) {
		boolean_t               disable_x86_64h = FALSE;

		if (PE_parse_boot_argn("-disable_x86_64h", &disable_x86_64h, sizeof(disable_x86_64h))) {
			enable_x86_64h = FALSE;
		}
	}

	if (enable_x86_64h &&
	    ((info_p->cpuid_features & CPUID_X86_64_H_FEATURE_SUBSET) == CPUID_X86_64_H_FEATURE_SUBSET) &&
	    ((info_p->cpuid_extfeatures & CPUID_X86_64_H_EXTFEATURE_SUBSET) == CPUID_X86_64_H_EXTFEATURE_SUBSET) &&
	    ((info_p->cpuid_leaf7_features & CPUID_X86_64_H_LEAF7_FEATURE_SUBSET) == CPUID_X86_64_H_LEAF7_FEATURE_SUBSET)) {
		info_p->cpuid_cpu_subtype = CPU_SUBTYPE_X86_64_H;
	} else {
		info_p->cpuid_cpu_subtype = CPU_SUBTYPE_X86_ARCH1;
	}
	/* cpuid_set_cache_info must be invoked after set_generic_info */

	/*
	 * Find the number of enabled cores and threads
	 * (which determines whether SMT/Hyperthreading is active).
	 */

	/*
	 * Not all VMMs emulate MSR_CORE_THREAD_COUNT (0x35).
	 */
	if (0 != (info_p->cpuid_features & CPUID_FEATURE_VMM) &&
	    PE_parse_boot_argn("-nomsr35h", NULL, 0)) {
		info_p->core_count = 1;
		info_p->thread_count = 1;
		cpuid_set_cache_info(info_p);
	} else {
		switch (info_p->cpuid_cpufamily) {
		case CPUFAMILY_INTEL_PENRYN:
			cpuid_set_cache_info(info_p);
			info_p->core_count   = info_p->cpuid_cores_per_package;
			info_p->thread_count = info_p->cpuid_logical_per_package;
			break;
		case CPUFAMILY_INTEL_WESTMERE: {
			/*
			 * This should be the same as Nehalem but an A0 silicon bug returns
			 * invalid data in the top 12 bits. Hence, we use only bits [19..16]
			 * rather than [31..16] for core count - which actually can't exceed 8.
			 */
			uint64_t msr = rdmsr64(MSR_CORE_THREAD_COUNT);
			if (0 == msr) {
				/* Provide a non-zero default for some VMMs */
				msr = (1 << 16) | 1;
			}
			info_p->core_count   = bitfield32((uint32_t)msr, 19, 16);
			info_p->thread_count = bitfield32((uint32_t)msr, 15, 0);
			cpuid_set_cache_info(info_p);
			break;
		}
		default: {
			uint64_t msr = rdmsr64(MSR_CORE_THREAD_COUNT);
			if (0 == msr) {
				/* Provide a non-zero default for some VMMs */
				msr = (1 << 16) | 1;
			}
			info_p->core_count   = bitfield32((uint32_t)msr, 31, 16);
			info_p->thread_count = bitfield32((uint32_t)msr, 15, 0);
			cpuid_set_cache_info(info_p);
			break;
		}
		}
	}

	DBG("cpuid_set_info():\n");
	DBG("  core_count   : %d\n", info_p->core_count);
	DBG("  thread_count : %d\n", info_p->thread_count);
	DBG("       cpu_type: 0x%08x\n", info_p->cpuid_cpu_type);
	DBG("    cpu_subtype: 0x%08x\n", info_p->cpuid_cpu_subtype);

	info_p->cpuid_model_string = ""; /* deprecated */

	/* Init CPU LBRs */
	i386_lbr_init(info_p, true);

	do_cwas(info_p, FALSE);
}

/* Explicit refresh callers retain their ABI. Lazy construction is
 * a separate call path, not a refresh of already published metadata. */
void
cpuid_set_info(void)
{
 xnul_cpuid_rebuild(TRUE);
}

static struct table {
	uint64_t        mask;
	const char      *name;
} feature_map[] = {
	{CPUID_FEATURE_FPU, "FPU"},
	{CPUID_FEATURE_VME, "VME"},
	{CPUID_FEATURE_DE, "DE"},
	{CPUID_FEATURE_PSE, "PSE"},
	{CPUID_FEATURE_TSC, "TSC"},
	{CPUID_FEATURE_MSR, "MSR"},
	{CPUID_FEATURE_PAE, "PAE"},
	{CPUID_FEATURE_MCE, "MCE"},
	{CPUID_FEATURE_CX8, "CX8"},
	{CPUID_FEATURE_APIC, "APIC"},
	{CPUID_FEATURE_SEP, "SEP"},
	{CPUID_FEATURE_MTRR, "MTRR"},
	{CPUID_FEATURE_PGE, "PGE"},
	{CPUID_FEATURE_MCA, "MCA"},
	{CPUID_FEATURE_CMOV, "CMOV"},
	{CPUID_FEATURE_PAT, "PAT"},
	{CPUID_FEATURE_PSE36, "PSE36"},
	{CPUID_FEATURE_PSN, "PSN"},
	{CPUID_FEATURE_CLFSH, "CLFSH"},
	{CPUID_FEATURE_DS, "DS"},
	{CPUID_FEATURE_ACPI, "ACPI"},
	{CPUID_FEATURE_MMX, "MMX"},
	{CPUID_FEATURE_FXSR, "FXSR"},
	{CPUID_FEATURE_SSE, "SSE"},
	{CPUID_FEATURE_SSE2, "SSE2"},
	{CPUID_FEATURE_SS, "SS"},
	{CPUID_FEATURE_HTT, "HTT"},
	{CPUID_FEATURE_TM, "TM"},
	{CPUID_FEATURE_PBE, "PBE"},
	{CPUID_FEATURE_SSE3, "SSE3"},
	{CPUID_FEATURE_PCLMULQDQ, "PCLMULQDQ"},
	{CPUID_FEATURE_DTES64, "DTES64"},
	{CPUID_FEATURE_MONITOR, "MON"},
	{CPUID_FEATURE_DSCPL, "DSCPL"},
	{CPUID_FEATURE_VMX, "VMX"},
	{CPUID_FEATURE_SMX, "SMX"},
	{CPUID_FEATURE_EST, "EST"},
	{CPUID_FEATURE_TM2, "TM2"},
	{CPUID_FEATURE_SSSE3, "SSSE3"},
	{CPUID_FEATURE_CID, "CID"},
	{CPUID_FEATURE_FMA, "FMA"},
	{CPUID_FEATURE_CX16, "CX16"},
	{CPUID_FEATURE_xTPR, "TPR"},
	{CPUID_FEATURE_PDCM, "PDCM"},
	{CPUID_FEATURE_SSE4_1, "SSE4.1"},
	{CPUID_FEATURE_SSE4_2, "SSE4.2"},
	{CPUID_FEATURE_x2APIC, "x2APIC"},
	{CPUID_FEATURE_MOVBE, "MOVBE"},
	{CPUID_FEATURE_POPCNT, "POPCNT"},
	{CPUID_FEATURE_AES, "AES"},
	{CPUID_FEATURE_VMM, "VMM"},
	{CPUID_FEATURE_PCID, "PCID"},
	{CPUID_FEATURE_XSAVE, "XSAVE"},
	{CPUID_FEATURE_OSXSAVE, "OSXSAVE"},
	{CPUID_FEATURE_SEGLIM64, "SEGLIM64"},
	{CPUID_FEATURE_TSCTMR, "TSCTMR"},
	{CPUID_FEATURE_AVX1_0, "AVX1.0"},
	{CPUID_FEATURE_RDRAND, "RDRAND"},
	{CPUID_FEATURE_F16C, "F16C"},
	{0, 0}
},
    extfeature_map[] = {
	{CPUID_EXTFEATURE_SYSCALL, "SYSCALL"},
	{CPUID_EXTFEATURE_XD, "XD"},
	{CPUID_EXTFEATURE_1GBPAGE, "1GBPAGE"},
	{CPUID_EXTFEATURE_EM64T, "EM64T"},
	{CPUID_EXTFEATURE_LAHF, "LAHF"},
	{CPUID_EXTFEATURE_LZCNT, "LZCNT"},
	{CPUID_EXTFEATURE_PREFETCHW, "PREFETCHW"},
	{CPUID_EXTFEATURE_RDTSCP, "RDTSCP"},
	{CPUID_EXTFEATURE_TSCI, "TSCI"},
	{0, 0}
},
    leaf7_feature_map[] = {
	{CPUID_LEAF7_FEATURE_RDWRFSGS, "RDWRFSGS"},
	{CPUID_LEAF7_FEATURE_TSCOFF, "TSC_THREAD_OFFSET"},
	{CPUID_LEAF7_FEATURE_SGX, "SGX"},
	{CPUID_LEAF7_FEATURE_BMI1, "BMI1"},
	{CPUID_LEAF7_FEATURE_HLE, "HLE"},
	{CPUID_LEAF7_FEATURE_AVX2, "AVX2"},
	{CPUID_LEAF7_FEATURE_FDPEO, "FDPEO"},
	{CPUID_LEAF7_FEATURE_SMEP, "SMEP"},
	{CPUID_LEAF7_FEATURE_BMI2, "BMI2"},
	{CPUID_LEAF7_FEATURE_ERMS, "ERMS"},
	{CPUID_LEAF7_FEATURE_INVPCID, "INVPCID"},
	{CPUID_LEAF7_FEATURE_RTM, "RTM"},
	{CPUID_LEAF7_FEATURE_PQM, "PQM"},
	{CPUID_LEAF7_FEATURE_FPU_CSDS, "FPU_CSDS"},
	{CPUID_LEAF7_FEATURE_MPX, "MPX"},
	{CPUID_LEAF7_FEATURE_PQE, "PQE"},
	{CPUID_LEAF7_FEATURE_AVX512F, "AVX512F"},
	{CPUID_LEAF7_FEATURE_AVX512DQ, "AVX512DQ"},
	{CPUID_LEAF7_FEATURE_RDSEED, "RDSEED"},
	{CPUID_LEAF7_FEATURE_ADX, "ADX"},
	{CPUID_LEAF7_FEATURE_SMAP, "SMAP"},
	{CPUID_LEAF7_FEATURE_AVX512IFMA, "AVX512IFMA"},
	{CPUID_LEAF7_FEATURE_CLFSOPT, "CLFSOPT"},
	{CPUID_LEAF7_FEATURE_CLWB, "CLWB"},
	{CPUID_LEAF7_FEATURE_IPT, "IPT"},
	{CPUID_LEAF7_FEATURE_AVX512CD, "AVX512CD"},
	{CPUID_LEAF7_FEATURE_SHA, "SHA"},
	{CPUID_LEAF7_FEATURE_AVX512BW, "AVX512BW"},
	{CPUID_LEAF7_FEATURE_AVX512VL, "AVX512VL"},
	{CPUID_LEAF7_FEATURE_PREFETCHWT1, "PREFETCHWT1"},
	{CPUID_LEAF7_FEATURE_AVX512VBMI, "AVX512VBMI"},
	{CPUID_LEAF7_FEATURE_UMIP, "UMIP"},
	{CPUID_LEAF7_FEATURE_PKU, "PKU"},
	{CPUID_LEAF7_FEATURE_OSPKE, "OSPKE"},
	{CPUID_LEAF7_FEATURE_WAITPKG, "WAITPKG"},
	{CPUID_LEAF7_FEATURE_GFNI, "GFNI"},
	{CPUID_LEAF7_FEATURE_VAES, "VAES"},
	{CPUID_LEAF7_FEATURE_VPCLMULQDQ, "VPCLMULQDQ"},
	{CPUID_LEAF7_FEATURE_AVX512VNNI, "AVX512VNNI"},
	{CPUID_LEAF7_FEATURE_AVX512BITALG, "AVX512BITALG"},
	{CPUID_LEAF7_FEATURE_AVX512VPCDQ, "AVX512VPOPCNTDQ"},
	{CPUID_LEAF7_FEATURE_RDPID, "RDPID"},
	{CPUID_LEAF7_FEATURE_CLDEMOTE, "CLDEMOTE"},
	{CPUID_LEAF7_FEATURE_MOVDIRI, "MOVDIRI"},
	{CPUID_LEAF7_FEATURE_MOVDIRI64B, "MOVDIRI64B"},
	{CPUID_LEAF7_FEATURE_SGXLC, "SGXLC"},
	{0, 0}
},
    leaf7_extfeature_map[] = {
	{ CPUID_LEAF7_EXTFEATURE_AVX5124VNNIW, "AVX5124VNNIW" },
	{ CPUID_LEAF7_EXTFEATURE_AVX5124FMAPS, "AVX5124FMAPS" },
	{ CPUID_LEAF7_EXTFEATURE_FSREPMOV, "FSREPMOV" },
	{ CPUID_LEAF7_EXTFEATURE_MDCLEAR, "MDCLEAR" },
	{ CPUID_LEAF7_EXTFEATURE_TSXFA, "TSXFA" },
	{ CPUID_LEAF7_EXTFEATURE_IBRS, "IBRS" },
	{ CPUID_LEAF7_EXTFEATURE_STIBP, "STIBP" },
	{ CPUID_LEAF7_EXTFEATURE_L1DF, "L1DF" },
	{ CPUID_LEAF7_EXTFEATURE_ACAPMSR, "ACAPMSR" },
	{ CPUID_LEAF7_EXTFEATURE_CCAPMSR, "CCAPMSR" },
	{ CPUID_LEAF7_EXTFEATURE_SSBD, "SSBD" },
	{0, 0}
};

static char *
cpuid_get_names(struct table *map, uint64_t bits, char *buf, unsigned buf_len)
{
	size_t  len = 0;
	char    *p = buf;
	int     i;

	for (i = 0; map[i].mask != 0; i++) {
		if ((bits & map[i].mask) == 0) {
			continue;
		}
		if (len && ((size_t) (p - buf) < (buf_len - 1))) {
			*p++ = ' ';
		}
		len = min(strlen(map[i].name), (size_t)((buf_len - 1) - (p - buf)));
		if (len == 0) {
			break;
		}
		bcopy(map[i].name, p, len);
		p += len;
	}
	*p = '\0';
	return buf;
}

i386_cpu_info_t *
cpuid_info(void)
{
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 if (xnul_amd_public_ready() || xnul_amd_fpu_getter_ready()) return &cpuid_cpu_info;
 if (xnul_amd_native_identity_ready || xnul_native_early_clock_is_active())
  panic("AMD public CPU metadata not ready");
#endif
	/* Set-up the cpuid_info stucture lazily */
	if (cpuid_cpu_infop == NULL) {
		PE_parse_boot_argn("-cpuid", &cpuid_dbg, sizeof(cpuid_dbg));
		xnul_cpuid_rebuild(FALSE);
		cpuid_cpu_infop = &cpuid_cpu_info;
	}
	return cpuid_cpu_infop;
}

char *
cpuid_get_feature_names(uint64_t features, char *buf, unsigned buf_len)
{
	return cpuid_get_names(feature_map, features, buf, buf_len);
}

char *
cpuid_get_extfeature_names(uint64_t extfeatures, char *buf, unsigned buf_len)
{
	return cpuid_get_names(extfeature_map, extfeatures, buf, buf_len);
}

char *
cpuid_get_leaf7_feature_names(uint64_t features, char *buf, unsigned buf_len)
{
	return cpuid_get_names(leaf7_feature_map, features, buf, buf_len);
}

char *
cpuid_get_leaf7_extfeature_names(uint64_t features, char *buf, unsigned buf_len)
{
	return cpuid_get_names(leaf7_extfeature_map, features, buf, buf_len);
}

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
/* Report the qualified private observation, not an admitted CPU capability set. */
static boolean_t
xnul_amd_private_display(void)
{
 if (xnul_amd_public_ready()) return FALSE;
 uint32_t r[4];cpuid_fn(0,r);
 if(r[ebx]!=0x68747541u||r[edx]!=0x69746e65u||r[ecx]!=0x444d4163u)return FALSE;
 char fpu_arg[20]={0};
 if(!xnul_amd_boot_identity_ready||cpuid_cpu_infop||
    real_ncpus!=1||cpu_number()!=0||!current_cpu_datap()->cpu_running||
    ml_get_interrupts_enabled()||!(get_cr4()&CR4_MCE)||
    PE_parse_boot_argn("_fpu",fpu_arg,sizeof(fpu_arg)))
  panic("AMD private display context rejected");
 return TRUE;
}
/* Validate live native pre-SMP CPU identity independently of reporting. */
static boolean_t
xnul_amd_native_pre_smp_cpu_valid(void)
{
 if (xnul_amd_public_ready()) return FALSE;
 unsigned active=xnul_native_early_clock_is_active();
 if (!active && !xnul_amd_native_identity_ready) return FALSE;
 extern boolean_t smp_initialized;
 uint32_t r[4];
 char fpu_arg[20]={0}, raw_brand[49]={0}, brand[48]={0};
 const char *start=raw_brand;
 struct xnul_tsc_feature tf;
 cpu_data_t *cdp=current_cpu_datap();
 cpuid_fn(0,r);
 if (active!=1 || xnul_amd_native_identity_ready!=1 ||
     xnul_amd_boot_identity_ready || cpuid_cpu_infop || smp_initialized ||
     real_ncpus!=1 || cpu_number()!=0 || !cdp || !cdp->cpu_running ||
     ml_get_interrupts_enabled() || !(get_cr4()&CR4_MCE) ||
     PE_parse_boot_argn("_fpu",fpu_arg,sizeof(fpu_arg)) ||
     r[ebx]!=0x68747541u || r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u ||
     r[eax]<7 || r[eax]!=cpuid_cpu_info.cpuid_max_basic)
  panic("AMD native private display context rejected");
 cpuid_fn(1,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     (r[eax]&0x0fff0ff0u)!=0x00a00f10u || !(r[ecx]&(1u<<31)) ||
     quad(r[ecx],r[edx])!=xnul_amd_native_mem_caps.leaf1)
  panic("AMD native private display identity mismatch");
 cpuid_fn(7,r);
 if (quad(r[ecx],r[ebx])!=cpuid_cpu_info.cpuid_leaf7_features ||
     r[edx]!=cpuid_cpu_info.cpuid_leaf7_extfeatures)
  panic("AMD native private display leaf7 mismatch");
 cpuid_fn(0x80000000,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_max_ext ||
     xnul_amd_tsc_feature(xnul_cpuid_read,NULL,&tf)!=XNUL_OK ||
     tf.raw_ext!=xnul_amd_native_mem_caps.raw_ext ||
     tf.projected!=cpuid_cpu_info.cpuid_extfeatures)
  panic("AMD native private display extended features mismatch");
 if (cpuid_cpu_info.cpuid_max_ext>=0x80000004u) {
  for (unsigned i=0;i<3;i++) {
   cpuid_fn(0x80000002u+i,r);
   bcopy(r,raw_brand+16*i,16);
  }
  while (*start==' ') ++start;
  strlcpy(brand,start,sizeof(brand));
 }
 if (memcmp(brand,cpuid_cpu_info.cpuid_brand_string,sizeof(brand)))
  panic("AMD native private display brand mismatch");
 return TRUE;
}
uint32_t xnul_amd_display_report[3];
/* Private read-only capability for the original native LAPIC probe.
 * A non-native context uses the unmodified legacy/Intel route. */
boolean_t xnul_amd_native_boot_apic_present(boolean_t *);
boolean_t
xnul_amd_native_boot_apic_present(boolean_t *present)
{
 uint32_t r[4];
 if (!xnul_amd_native_pre_smp_cpu_valid()) return FALSE;
 if (!present)
  panic("AMD native LAPIC probe context rejected");
 cpuid_fn(1,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     quad(r[ecx],r[edx])!=xnul_amd_native_mem_caps.leaf1)
  panic("AMD native LAPIC probe identity changed");
 if (!(r[edx]&(1u<<9)))
  panic("AMD native LAPIC probe capability absent");
 *present=!!(r[edx]&(1u<<9));
 return TRUE;
}

/* Narrow native xAPIC-only boot mode contract. No controller writes. */
boolean_t xnul_amd_native_boot_xapic_mode(uint64_t);
boolean_t
xnul_amd_native_boot_xapic_mode(uint64_t apic_base)
{
 boolean_t present;
 if (!xnul_amd_native_boot_apic_present(&present)) return FALSE;
 if (!present || (xnul_amd_native_mem_caps.leaf1 & CPUID_FEATURE_x2APIC) ||
     apic_base!=0xfee00900ULL)
  panic("AMD native xAPIC boot mode unqualified");
 return TRUE;
}
/* A read-only architectural capability query, not general CPU admission. */
boolean_t xnul_amd_boot_apic_present(boolean_t *);
boolean_t
xnul_amd_boot_apic_present(boolean_t *present)
{
 uint32_t r[4];cpuid_fn(0,r);
 if(r[ebx]!=0x68747541u||r[edx]!=0x69746e65u||r[ecx]!=0x444d4163u)return FALSE;
 if(!present||!xnul_amd_boot_identity_ready||cpuid_cpu_infop||
    real_ncpus!=1||cpu_number()!=0||!current_cpu_datap()->cpu_running||
    ml_get_interrupts_enabled()||!(get_cr4()&CR4_MCE)||
    xnul_amd_display_report[0]!=1||xnul_amd_display_report[1]!=1||
    xnul_amd_display_report[2]!=1)
  panic("AMD private APIC query context rejected");
 cpuid_fn(1,r);
 boolean_t raw=!!(r[edx]&(1u<<9));
 if(raw!=!!(cpuid_cpu_info.cpuid_features&CPUID_FEATURE_APIC))
  panic("AMD private APIC capability changed");
 *present=raw;
 return TRUE;
}
/* The boot mode decision consumes only the live architectural x2APIC bit. */
/* The original intcpumax default consumes the observed HTT bit. */
boolean_t xnul_amd_boot_htt_present(boolean_t *);
boolean_t
xnul_amd_boot_htt_present(boolean_t *present)
{
 boolean_t apic;
 /* Native discovery owns its separate, live-validated feature snapshot. */
 if (xnul_amd_native_boot_apic_present(&apic)) {
  if (!apic || !present) panic("AMD native HTT context rejected");
  *present=!!(xnul_amd_native_mem_caps.leaf1 & CPUID_FEATURE_HTT);
  return TRUE;
 }
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 if(!apic||!present)panic("AMD private HTT context rejected");
 uint32_t r[4];cpuid_fn(1,r);
 boolean_t raw=!!(r[edx]&(1u<<28));
 if(raw!=!!(cpuid_cpu_info.cpuid_features&CPUID_FEATURE_HTT))
  panic("AMD private HTT capability changed");
 *present=raw;
 return TRUE;
}

#include "topology_input.h"
uint32_t xnul_amd_topology_queries;
boolean_t
xnul_amd_boot_topology_input(struct xnul_topology_input *out)
{
 boolean_t apic;
 if (xnul_amd_native_boot_apic_present(&apic)) {
  struct xnul_cpu live;
  i386_cpu_info_t info={0};
  struct xnul_topology_input projected,canonical;
  struct xnul_apic_topology live_apic;
  enum xnul_discovery_status status;
  uint32_t r[4];
  if (!apic || !out) panic("AMD native UP topology context rejected");
  status=xnul_discover_tcg_cache(xnul_cpuid_read,NULL,&live);
  if ((status!=XNUL_OK && status!=XNUL_PARTIAL) ||
      xnul_amd_cache_project(&info,&live,XNUL_EXPLICIT_TCG_FIXTURE)!=XNUL_PLAN_OK)
   panic("AMD native UP topology projection rejected");
  cpuid_fn(0,r);
  bcopy(&r[ebx],&info.cpuid_vendor[0],4);
  bcopy(&r[edx],&info.cpuid_vendor[4],4);
  bcopy(&r[ecx],&info.cpuid_vendor[8],4);
  xnul_topology_copy(&projected,&info);
  xnul_topology_copy(&canonical,&cpuid_cpu_info);
  if (!xnul_amd_native_topology_check(&info,&live_apic) ||
      memcmp(&projected,&canonical,sizeof(projected)) ||
      memcmp(&live_apic,&xnul_amd_native_apic,sizeof(live_apic)))
   panic("AMD native UP topology input changed");
  *out=projected;
  return TRUE;
 }
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 const i386_cpu_info_t *info=&cpuid_cpu_info;
 struct xnul_apic_topology live;
 struct xnul_llc_group llc;
 uint32_t depth;
 if(!apic||!out||info->core_count!=1||info->thread_count!=1||
    info->cpuid_cores_per_package!=1||info->cpuid_logical_per_package!=1||
    xnul_apic_topology_probe(xnul_cpuid_read,NULL,&live)!=XNUL_OK||
    memcmp(&live,&xnul_amd_apic_preview,sizeof(live))||
    xnul_amd_llc_preview(info,&llc,&depth)!=XNUL_LLC_OK||
    memcmp(&llc,&xnul_amd_llc_geometry,sizeof(llc))||
    depth!=xnul_amd_llc_depth||
    xnul_amd_membership_preview.members!=1||
    xnul_amd_membership_preview.active_count!=1||
    xnul_amd_membership_preview.addressable_slots!=1||
    !info->cache_linesize)
  panic("AMD private UP topology input rejected");
 if (!xnul_amd_up_cache_input_valid(info))
  panic("AMD private UP cache input rejected");
 xnul_topology_copy(out,info);
 xnul_amd_topology_queries++;
 return TRUE;
}

/* Report the actual VMM bit for the existing SMP clock policy only. */
boolean_t xnul_amd_boot_vmm_present(boolean_t *);
boolean_t
xnul_amd_boot_vmm_present(boolean_t *present)
{
 boolean_t apic;
 /* Use the separately committed and live-validated native capability. */
 if (xnul_amd_native_boot_apic_present(&apic)) {
  if (!apic || !present)
   panic("AMD native SMP VMM context rejected");
  *present=!!(xnul_amd_native_mem_caps.leaf1 & CPUID_FEATURE_VMM);
  return TRUE;
 }
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 if(!apic||!present||xnul_amd_topology_queries!=4)
  panic("AMD private SMP VMM context rejected");
 uint32_t r[4];cpuid_fn(1,r);
 boolean_t raw=!!(r[ecx]&(1u<<31));
 if(raw!=!!(cpuid_cpu_info.cpuid_features&CPUID_FEATURE_VMM))
  panic("AMD private VMM capability changed");
 *present=raw;
 return TRUE;
}

/* Observe the already activated UP xstate; do not publish CPU identity. */
struct xnul_fpu_input {
 uint64_t features,leaf7;
 cpuid_xsave_leaf_t xs0;
};
boolean_t xnul_amd_boot_fpu_input(struct xnul_fpu_input *);
uint32_t xnul_amd_fpu_input_queries;
/* Only the existing validated pre-activation BSP phase. Do not publish
 * either global ABI pointer or admit other early execution contexts. */
static boolean_t
xnul_amd_fpu_getter_ready(void)
{
 return xnul_amd_native_identity_ready==1 &&
     xnul_native_early_clock_is_active()==1 &&
     __atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE)==2 &&
     !cpuid_cpu_infop &&
     real_ncpus==1 && cpu_number()==0 && !ml_get_interrupts_enabled() &&
     !(get_cr0()&(CR0_EM|CR0_TS)) && (get_cr0()&CR0_NE) &&
     !(get_cr4()&CR4_OSXSAVE);
}
/* Only the normal boot CPU FPU consumer, before and after its own activation. */
static boolean_t
xnul_amd_native_fpu_validate(unsigned phase)
{
 unsigned active=xnul_native_early_clock_is_active();
 extern boolean_t smp_initialized;
 struct xnul_xstate_plan now={0},refreshed={0};
 struct xnul_xstate_enabled enabled={0};
 struct xnul_tsc_feature tf;
 cpu_data_t *cdp;
 uint32_t r[4];
 char fpu_arg[20]={0};
 uint64_t cr4,features,leaf7;
 const uint64_t required=CPUID_FEATURE_FPU|CPUID_FEATURE_FXSR|
  CPUID_FEATURE_SSE|CPUID_FEATURE_SSE2|CPUID_FEATURE_XSAVE|CPUID_FEATURE_AVX1_0|CPUID_FEATURE_APIC;
 if (!active && !xnul_amd_native_identity_ready) return FALSE;
 cdp=current_cpu_datap();
 cr4=get_cr4();
 if (active!=1 || xnul_amd_native_identity_ready!=1 ||
     xnul_amd_boot_identity_ready || cpuid_cpu_infop || !smp_initialized ||
     real_ncpus!=1 || cpu_number()!=0 || !cdp || !cdp->cpu_running ||
     ml_get_interrupts_enabled() || !(cr4&CR4_MCE) ||
     (get_cr0()&(CR0_EM|CR0_TS)) || !(get_cr0()&CR0_NE) ||
     phase>1 || __atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE)!=(phase?2:1) ||
     PE_parse_boot_argn("_fpu",fpu_arg,sizeof(fpu_arg)))
  panic("AMD native normal FPU context rejected");
 cpuid_fn(0,r);
 if (r[ebx]!=0x68747541u || r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u ||
     r[eax]!=cpuid_cpu_info.cpuid_max_basic)
  panic("AMD native FPU vendor changed");
 cpuid_fn(1,r);
 features=quad(r[ecx],r[edx]);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     (features&required)!=required ||
     features!=(xnul_amd_native_mem_caps.leaf1|(phase?CPUID_FEATURE_OSXSAVE:0)) ||
     !!(cr4&CR4_OSXSAVE)!=phase)
  panic("AMD native FPU feature transition rejected");
 cpuid_fn(7,r);
 leaf7=quad(r[ecx],r[ebx]);
 if (leaf7!=cpuid_cpu_info.cpuid_leaf7_features ||
     r[edx]!=cpuid_cpu_info.cpuid_leaf7_extfeatures ||
     (leaf7&CPUID_LEAF7_FEATURE_AVX512F))
  panic("AMD native FPU leaf7 changed");
 cpuid_fn(0x80000000,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_max_ext ||
     xnul_amd_tsc_feature(xnul_cpuid_read,NULL,&tf)!=XNUL_OK ||
     tf.raw_ext!=xnul_amd_native_mem_caps.raw_ext ||
     tf.projected!=cpuid_cpu_info.cpuid_extfeatures ||
     xnul_xstate_probe(xnul_cpuid_read,NULL,0,&now)!=XNUL_XSTATE_OK)
  panic("AMD native FPU discovery changed");
 if (!phase) {
  if (memcmp(&now,&xnul_amd_native_xstate_before,sizeof(now)) ||
      now.osxsave || !now.xsave || !now.avx || !now.has_ymm ||
      now.host_owned || now.leaf0[1]!=576 ||
      (now.leaf0[0]&0xe0u) || now.standard_avx_size!=sizeof(struct x86_avx_thread_state))
   panic("AMD native FPU pre-activation layout rejected");
 } else {
  if ((cr4&(CR4_OSFXS|CR4_OSXMM))!=(CR4_OSFXS|CR4_OSXMM) ||
      xnul_xstate_enabled(xnul_cpuid_read,xnul_tcg_xcr_read,NULL,0,&enabled)!=XNUL_XSTATE_OK ||
      xnul_xstate_refresh_avx(&xnul_amd_native_xstate_before,&now,&enabled,&refreshed)!=XNUL_XSTATE_OK ||
      memcmp(&refreshed,&now,sizeof(now)))
   panic("AMD native FPU post-activation layout rejected");
  now=refreshed;
 }
 (void)xnul_dp339_fpu_record(phase,features,leaf7,&now);
 return TRUE;
}
static void
xnul_amd_native_fpu_refresh(void)
{
 if (!xnul_amd_native_fpu_validate(1) ||
     cpuid_cpu_info.cpuid_xsave_leafp!=&cpuid_cpu_info.cpuid_xsave_leaf[0] ||
     cpuid_cpu_info.cpuid_xsave_leaf[0].extended_state[ebx]!=sizeof(struct x86_avx_thread_state))
  panic("AMD FPU CPUID refresh rejected");
}
boolean_t
xnul_amd_boot_fpu_input(struct xnul_fpu_input *out)
{
 boolean_t apic;
 /* Native metadata is already canonical. TRUE selects the legacy snapshot only. */
 if (xnul_amd_native_fpu_validate(0)) return FALSE;
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 extern boolean_t smp_initialized;
 struct xnul_xstate_plan now={0},refreshed={0};
 struct xnul_xstate_enabled enabled={0};
 uint32_t r[4];
 cpuid_fn(1,r);
 uint64_t features=quad(r[ecx],r[edx]);
 if(!out||!apic||!smp_initialized||xnul_amd_topology_queries!=4||
    features!=cpuid_cpu_info.cpuid_features||
    r[eax]!=cpuid_cpu_info.cpuid_signature||
    !(features&CPUID_FEATURE_OSXSAVE)||
    xnul_xstate_probe(xnul_cpuid_read,NULL,0,&now)!=XNUL_XSTATE_OK||
    xnul_xstate_enabled(xnul_cpuid_read,xnul_tcg_xcr_read,NULL,0,&enabled)!=XNUL_XSTATE_OK||
    xnul_xstate_refresh_avx(&xnul_amd_xstate_preview,&now,&enabled,&refreshed)!=XNUL_XSTATE_OK||
    memcmp(&refreshed,&xnul_amd_live_refresh,sizeof(refreshed))||
    enabled.xcr0!=7||enabled.standard_size!=832||
    !enabled.xnu_avx_layout_match||enabled.host_owned||
    memcmp(refreshed.leaf0,cpuid_cpu_info.cpuid_xsave_leaf[0].extended_state,sizeof(refreshed.leaf0))||
    memcmp(refreshed.leaf1,cpuid_cpu_info.cpuid_xsave_leaf[1].extended_state,sizeof(refreshed.leaf1)))
  panic("AMD private FPU input rejected");
 cpuid_fn(7,r);
 uint64_t leaf7=quad(r[ecx],r[ebx]);
 if(leaf7!=cpuid_cpu_info.cpuid_leaf7_features||
    (leaf7&CPUID_LEAF7_FEATURE_AVX512F))
  panic("AMD private FPU leaf7 rejected");
 out->features=features;
 out->leaf7=leaf7;
 bcopy(refreshed.leaf0,out->xs0.extended_state,sizeof(refreshed.leaf0));
 xnul_amd_fpu_input_queries++;
 return TRUE;
}

/* Validate the boot CPU's existing memory type observations. Read only. */
#include "mtrr_input.h"
uint32_t xnul_amd_mtrr_input_queries;
static struct xnul_mem_snapshot xnul_amd_native_mem_before;
/* Native normal boot CPU only, after original FPU and clock configuration.
 * Read the current memory-type registers; do not import the legacy snapshot. */
static boolean_t
xnul_amd_native_mem_read(uint32_t *width,struct xnul_mem_snapshot *out,boolean_t later)
{
 unsigned active=xnul_native_early_clock_is_active();
 extern boolean_t smp_initialized,is_clock_configured;
 extern uint32_t xnul_amd_mtrr_input_verified;
 struct xnul_mem_caps caps={0};
 struct xnul_mem_snapshot now={0};
 struct xnul_tsc_feature tf;
 cpu_data_t *cdp;
 uint32_t r[4];
 uint64_t cr4;
 if (!active && !xnul_amd_native_identity_ready) return FALSE;
 cdp=current_cpu_datap();
 cr4=get_cr4();
 if (!width || !out || active!=1 || xnul_amd_native_identity_ready!=1 ||
     xnul_amd_boot_identity_ready || cpuid_cpu_infop || !smp_initialized ||
     !is_clock_configured || real_ncpus!=1 || cpu_number()!=0 ||
     !cdp || !cdp->cpu_running || ml_get_interrupts_enabled() ||
     (cr4&(CR4_MCE|CR4_OSXSAVE|CR4_OSFXS|CR4_OSXMM))!=
      (CR4_MCE|CR4_OSXSAVE|CR4_OSFXS|CR4_OSXMM) ||
     (get_cr0()&(CR0_CD|CR0_NW)) ||
     __atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE)!=4 ||
     xnul_amd_mtrr_input_verified!=(later?1u:0u))
  panic("AMD native MTRR context rejected");
 cpuid_fn(0,r);
 if (r[ebx]!=0x68747541u || r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u ||
     r[eax]!=cpuid_cpu_info.cpuid_max_basic)
  panic("AMD native MTRR vendor changed");
 cpuid_fn(1,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     quad(r[ecx],r[edx])!=(xnul_amd_native_mem_caps.leaf1|CPUID_FEATURE_OSXSAVE))
  panic("AMD native MTRR feature transition rejected");
 cpuid_fn(7,r);
 if (quad(r[ecx],r[ebx])!=cpuid_cpu_info.cpuid_leaf7_features ||
     r[edx]!=cpuid_cpu_info.cpuid_leaf7_extfeatures)
  panic("AMD native MTRR leaf7 changed");
 cpuid_fn(0x80000000,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_max_ext ||
     xnul_amd_tsc_feature(xnul_cpuid_read,NULL,&tf)!=XNUL_OK ||
     tf.raw_ext!=xnul_amd_native_mem_caps.raw_ext ||
     tf.projected!=cpuid_cpu_info.cpuid_extfeatures ||
     xnul_mem_probe(xnul_cpuid_read,NULL,XNUL_MEM_STANDALONE,&caps)!=XNUL_MEM_OK ||
     memcmp(&caps,&xnul_amd_native_mem_caps.mem,sizeof(caps)) ||
     !caps.mtrr || !caps.pat ||
     xnul_mem_snapshot(&caps,xnul_tcg_mem_read,NULL,&now)!=XNUL_MEM_OK)
  panic("AMD native MTRR observation rejected");
 *width=caps.phys_bits;
 *out=now;
 if (!later) xnul_amd_native_mem_before=now;
 return TRUE;
}
boolean_t
xnul_amd_boot_mtrr_input(uint32_t *width,struct xnul_mem_snapshot *out)
{
 boolean_t apic;
 if (xnul_amd_native_mem_read(width,out,FALSE)) return TRUE;
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 extern boolean_t is_clock_configured;
 struct xnul_mem_caps caps={0};
 struct xnul_mem_snapshot now={0};
 if(!width||!out||!apic||!is_clock_configured||xnul_amd_fpu_input_queries!=2||
    xnul_mem_probe(xnul_cpuid_read,NULL,XNUL_MEM_STANDALONE,&caps)!=XNUL_MEM_OK||
    memcmp(&caps,&xnul_amd_mem_preview,sizeof(caps))||
    !caps.mtrr||!caps.pat||caps.phys_bits!=cpuid_cpu_info.cpuid_address_bits_physical||
    xnul_mem_snapshot(&caps,xnul_tcg_mem_read,NULL,&now)!=XNUL_MEM_OK||
    memcmp(&now,&xnul_amd_mem_snapshot,sizeof(now)))
  panic("AMD private MTRR input rejected");
 *width=caps.phys_bits;
 *out=now;
 xnul_amd_mtrr_input_queries++;
 return TRUE;
}

/* The legacy standalone guest may use the already validated PAT plan.
 * Hosted ownership and the global CPU admission policy are unchanged. */
#include "pat_input.h"
uint32_t xnul_amd_pat_init_queries;
uint32_t xnul_amd_pat_init_verified;
/* Same-boot native PAT plan, with original XNU owning the update. */
static boolean_t
xnul_amd_native_pat_plan(struct xnul_pat_plan *out)
{
 uint32_t width=0;
 struct xnul_mem_snapshot now={0};
 struct xnul_pat_plan plan={0};
 if (!xnul_native_early_clock_is_active() && !xnul_amd_native_identity_ready)
  return FALSE;
 if (!out || xnul_amd_pat_init_verified ||
     !xnul_amd_native_mem_read(&width,&now,TRUE) ||
     memcmp(&now,&xnul_amd_native_mem_before,sizeof(now)) ||
     xnul_pat_plan(&xnul_amd_native_mem_caps.mem,now.pat,&plan)!=XNUL_MEM_OK)
  panic("AMD native PAT plan rejected");
 *out=plan;
 return TRUE;
}
static boolean_t
xnul_amd_native_pat_verify(const struct xnul_pat_plan *plan)
{
 uint32_t width=0;
 struct xnul_mem_snapshot now={0},expected;
 struct xnul_pat_plan checked={0};
 if (!xnul_native_early_clock_is_active() && !xnul_amd_native_identity_ready)
  return FALSE;
 if (!plan || xnul_amd_pat_init_verified ||
     !xnul_amd_native_mem_read(&width,&now,TRUE) ||
     xnul_pat_plan(&xnul_amd_native_mem_caps.mem,xnul_amd_native_mem_before.pat,&checked)!=XNUL_MEM_OK ||
     memcmp(plan,&checked,sizeof(checked)))
  panic("AMD native PAT verification rejected");
 expected=xnul_amd_native_mem_before;
 expected.pat=checked.after;
 if (memcmp(&now,&expected,sizeof(now)))
  panic("AMD native PAT readback mismatch");
 xnul_amd_pat_init_verified=1;
 return TRUE;
}
boolean_t
xnul_amd_boot_pat_plan(struct xnul_pat_plan *out)
{
 boolean_t apic;
 if (xnul_amd_native_pat_plan(out)) return TRUE;
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 extern uint32_t xnul_amd_mtrr_input_verified;
 uint32_t width=0;
 struct xnul_mem_snapshot now={0};
 struct xnul_pat_plan plan={0};
 if(!out||!apic||xnul_amd_mtrr_input_verified!=1||
    xnul_amd_mtrr_input_queries!=1||xnul_amd_pat_init_queries||
    !xnul_amd_boot_mtrr_input(&width,&now)||
    xnul_pat_plan(&xnul_amd_mem_preview,now.pat,&plan)!=XNUL_MEM_OK||
    memcmp(&plan,&xnul_amd_pat_plan,sizeof(plan)))
  panic("AMD private PAT plan rejected");
 *out=plan;
 xnul_amd_pat_init_queries++;
 return TRUE;
}
void
xnul_amd_boot_pat_verify(const struct xnul_pat_plan *plan)
{
 boolean_t apic;
 struct xnul_mem_caps caps={0};
 struct xnul_mem_snapshot now={0},expected=xnul_amd_mem_snapshot;
 if (xnul_amd_native_pat_verify(plan)) return;
 if(!plan||!xnul_amd_boot_apic_present(&apic)||!apic||
    xnul_amd_pat_init_queries!=1||xnul_amd_pat_init_verified||
    memcmp(plan,&xnul_amd_pat_plan,sizeof(*plan))||
    xnul_mem_probe(xnul_cpuid_read,NULL,XNUL_MEM_STANDALONE,&caps)!=XNUL_MEM_OK||
    memcmp(&caps,&xnul_amd_mem_preview,sizeof(caps))||
    xnul_mem_snapshot(&caps,xnul_tcg_mem_read,NULL,&now)!=XNUL_MEM_OK)
  panic("AMD private PAT verification rejected");
 expected.pat=plan->after;
 if(memcmp(&now,&expected,sizeof(now)))
  panic("AMD private PAT readback mismatch");
 xnul_amd_pat_init_verified=1;
}

/* Read-only capability for the original standalone boot timer policy. */
/* Separate post-PAT allocator capability, restricted to original init_thread. */
#include <kern/startup.h>
extern boolean_t xnul_initial_bootstrap_thread(void);
static boolean_t
xnul_amd_native_post_fpu_features(uint64_t *features)
{
 if (xnul_amd_public_ready()) return FALSE;
 unsigned active=xnul_native_early_clock_is_active();
 extern boolean_t smp_initialized,is_clock_configured;
 extern uint32_t xnul_amd_mtrr_input_verified;
 uint32_t r[4];
 cpu_data_t *cdp;
 uint64_t cr4;
 if (!active && !xnul_amd_native_identity_ready) return FALSE;
 cdp=current_cpu_datap();cr4=get_cr4();
 if (!features || active!=1 || xnul_amd_native_identity_ready!=1 ||
     xnul_amd_boot_identity_ready || cpuid_cpu_infop || !smp_initialized ||
     !is_clock_configured || real_ncpus!=1 || cpu_number()!=0 ||
     !cdp || !cdp->cpu_running || ml_get_interrupts_enabled() ||
     (cr4&(CR4_MCE|CR4_OSXSAVE|CR4_OSFXS|CR4_OSXMM))!=
      (CR4_MCE|CR4_OSXSAVE|CR4_OSFXS|CR4_OSXMM) ||
     (get_cr0()&(CR0_CD|CR0_NW)) ||
     __atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE)!=4 ||
     xnul_amd_mtrr_input_verified!=1 ||
     xnul_amd_pat_init_verified!=1)
  panic("AMD post-FPU capability context rejected");
 cpuid_fn(0,r);
 if (r[eax]<1 || r[eax]!=cpuid_cpu_info.cpuid_max_basic ||
     r[ebx]!=0x68747541u || r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u)
  panic("AMD post-FPU vendor changed");
 cpuid_fn(1,r);
 *features=quad(r[ecx],r[edx]);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     *features!=(xnul_amd_native_mem_caps.leaf1|CPUID_FEATURE_OSXSAVE))
  panic("AMD post-FPU capability changed");
 return TRUE;
}

static boolean_t
xnul_amd_native_rdrand(uint64_t features,boolean_t *supported)
{
 if (!supported || !(features&CPUID_FEATURE_RDRAND) ||
     !(xnul_amd_native_mem_caps.leaf1&CPUID_FEATURE_RDRAND))
  panic("AMD native hardware entropy unavailable");
 *supported=!!(features&CPUID_FEATURE_RDRAND);
 return TRUE;
}

static __attribute__((noinline)) boolean_t
xnul_amd_native_late_zone_rdrand(boolean_t *supported)
{
 extern boolean_t xnul_zone_boot_entropy_complete;
 uint64_t features;
 if (!supported || !xnul_initial_bootstrap_thread() ||
     startup_phase!=STARTUP_SUB_MACH_IPC ||
     !xnul_zone_boot_entropy_complete ||
     !xnul_amd_native_post_fpu_features(&features) ||
     (cpuid_cpu_info.cpuid_signature&0x0fff0ff0u)!=0x00a00f10u ||
     !(features&CPUID_FEATURE_VMM))
  panic("AMD native late zone entropy context rejected");
 return xnul_amd_native_rdrand(features,supported);
}

uint32_t xnul_amd_rtc_input_queries;
/* Native diagnostic RTC capability after verified original PAT update. */
static boolean_t
xnul_amd_native_rtc_input(boolean_t *present)
{
 uint32_t width=0,r[4];
 struct xnul_mem_snapshot now={0},expected;
 struct xnul_pat_plan plan={0};
 if (!xnul_native_early_clock_is_active() && !xnul_amd_native_identity_ready)
  return FALSE;
 if (!present || xnul_amd_pat_init_verified!=1 ||
     !xnul_amd_native_mem_read(&width,&now,TRUE) ||
     xnul_pat_plan(&xnul_amd_native_mem_caps.mem,xnul_amd_native_mem_before.pat,&plan)!=XNUL_MEM_OK)
  panic("AMD native RTC input context rejected");
 expected=xnul_amd_native_mem_before;
 expected.pat=plan.after;
 if (memcmp(&now,&expected,sizeof(now)))
  panic("AMD native RTC memory state changed");
 cpuid_fn(1,r);
 if (r[eax]!=cpuid_cpu_info.cpuid_signature ||
     quad(r[ecx],r[edx])!=(xnul_amd_native_mem_caps.leaf1|CPUID_FEATURE_OSXSAVE) ||
     !(r[edx]&(1u<<9)))
  panic("AMD native RTC capability changed");
 *present=!!(r[ecx]&(1u<<24));
 return TRUE;
}
/* RTC additionally requires the scoped LAPIC/TCG timer capabilities. */
extern boolean_t xnul_native_tcg_identity(void);
static boolean_t
xnul_amd_native_late_tcg(boolean_t *present,uint64_t *features)
{
 uint64_t live;
 if (!xnul_amd_native_post_fpu_features(&live)) return FALSE;
 if (!present || !(live&CPUID_FEATURE_APIC) || (live&CPUID_FEATURE_TSCTMR))
  panic("AMD native deferred LAPIC capability changed");
 *present=xnul_native_tcg_identity();
 if (features) *features=live;
 return TRUE;
}
boolean_t xnul_amd_native_rtc_tcg_present(boolean_t *);
__attribute__((noinline)) boolean_t
xnul_amd_native_rtc_tcg_present(boolean_t *present)
{
 return xnul_amd_native_late_tcg(present,NULL);
}

/* Original lock timeout setup records virtualization in virtualized.
 * Read-only VMM capability queries must not be a prerequisite for consumers. */
static boolean_t
xnul_amd_native_clock_configured(void)
{
 extern uint32_t hz_tick_interval;
 extern uint64_t sched_one_second_interval;
 return hz_tick_interval==10000000U && sched_one_second_interval==1000000000ULL;
}
boolean_t xnul_amd_boot_tsc_deadline_present(boolean_t *);
boolean_t
xnul_amd_boot_tsc_deadline_present(boolean_t *present)
{
 boolean_t apic;
 if (xnul_amd_native_rtc_input(present)) return TRUE;
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 extern boolean_t is_clock_configured;
 if(!apic||!present||xnul_amd_pat_init_verified!=1||
    !is_clock_configured||xnul_amd_rtc_input_queries)
  panic("AMD private RTC timer context rejected");
 uint32_t r[4];cpuid_fn(1,r);
 boolean_t raw=!!(r[ecx]&(1u<<24));
 if(raw!=!!(cpuid_cpu_info.cpuid_features&CPUID_FEATURE_TSCTMR))
  panic("AMD private RTC timer capability changed");
 *present=raw;
 xnul_amd_rtc_input_queries++;
 return TRUE;
}

boolean_t xnul_amd_boot_x2apic_present(boolean_t *);
boolean_t
xnul_amd_boot_x2apic_present(boolean_t *present)
{
 boolean_t apic;
 if(!xnul_amd_boot_apic_present(&apic))return FALSE;
 if(!apic||!present)panic("AMD private x2APIC context rejected");
 uint32_t r[4];cpuid_fn(1,r);
 boolean_t raw=!!(r[ecx]&(1u<<21));
 if(raw!=!!(cpuid_cpu_info.cpuid_features&CPUID_FEATURE_x2APIC))
  panic("AMD private x2APIC capability changed");
 *present=raw;
 return TRUE;
}


#endif

void
cpuid_feature_display(
	const char      *header)
{
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 if(xnul_amd_native_pre_smp_cpu_valid()){
  kprintf("%s: private basic=%016llx leaf7=%016llx leaf7edx=%016llx\n",header,(unsigned long long)xnul_amd_native_mem_caps.leaf1,(unsigned long long)cpuid_cpu_info.cpuid_leaf7_features,(unsigned long long)cpuid_cpu_info.cpuid_leaf7_extfeatures);
  return;
 }
 if(xnul_amd_private_display()){
  kprintf("%s: private basic=%016llx leaf7=%016llx leaf7edx=%016llx\n",header,(unsigned long long)cpuid_cpu_info.cpuid_features,(unsigned long long)cpuid_cpu_info.cpuid_leaf7_features,(unsigned long long)cpuid_cpu_info.cpuid_leaf7_extfeatures);
  xnul_amd_display_report[1]++;
  return;
 }
#endif

	char    buf[320];

	kprintf("%s: %s", header,
	    cpuid_get_feature_names(cpuid_features(), buf, sizeof(buf)));
	if (cpuid_leaf7_features()) {
		kprintf(" %s", cpuid_get_leaf7_feature_names(
			    cpuid_leaf7_features(), buf, sizeof(buf)));
	}
	if (cpuid_leaf7_extfeatures()) {
		kprintf(" %s", cpuid_get_leaf7_extfeature_names(
			    cpuid_leaf7_extfeatures(), buf, sizeof(buf)));
	}
	kprintf("\n");
	if (cpuid_features() & CPUID_FEATURE_HTT) {
#define s_if_plural(n)  ((n > 1) ? "s" : "")
		kprintf("  HTT: %d core%s per package;"
		    " %d logical cpu%s per package\n",
		    cpuid_cpu_infop->cpuid_cores_per_package,
		    s_if_plural(cpuid_cpu_infop->cpuid_cores_per_package),
		    cpuid_cpu_infop->cpuid_logical_per_package,
		    s_if_plural(cpuid_cpu_infop->cpuid_logical_per_package));
	}
}

void
cpuid_extfeature_display(
	const char      *header)
{
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 if(xnul_amd_native_pre_smp_cpu_valid()){
  kprintf("%s: private projected=%016llx\n",header,(unsigned long long)cpuid_cpu_info.cpuid_extfeatures);
  return;
 }
 if(xnul_amd_private_display()){
  kprintf("%s: private projected=%016llx\n",header,(unsigned long long)cpuid_cpu_info.cpuid_extfeatures);
  xnul_amd_display_report[2]++;
  return;
 }
#endif

	char    buf[256];

	kprintf("%s: %s\n", header,
	    cpuid_get_extfeature_names(cpuid_extfeatures(),
	    buf, sizeof(buf)));
}

void
cpuid_cpu_display(
	const char      *header)
{
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 if(xnul_amd_native_pre_smp_cpu_valid()){
  kprintf("%s: %s (private observation)\n",header,cpuid_cpu_info.cpuid_brand_string);
  return;
 }
 if(xnul_amd_private_display()){
  kprintf("%s: %s (private observation)\n",header,cpuid_cpu_info.cpuid_brand_string);
  xnul_amd_display_report[0]++;
  return;
 }
#endif

	if (cpuid_cpu_infop->cpuid_brand_string[0] != '\0') {
		kprintf("%s: %s\n", header, cpuid_cpu_infop->cpuid_brand_string);
	}
}

unsigned int
cpuid_family(void)
{
	return cpuid_info()->cpuid_family;
}

uint32_t
cpuid_cpufamily(void)
{
	return cpuid_info()->cpuid_cpufamily;
}

cpu_type_t
cpuid_cputype(void)
{
	return cpuid_info()->cpuid_cpu_type;
}

cpu_subtype_t
cpuid_cpusubtype(void)
{
	return cpuid_info()->cpuid_cpu_subtype;
}

uint64_t
cpuid_features(void)
{
	static int checked = 0;
	char    fpu_arg[20] = { 0 };

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 /* The scoped native initializer already rejected _fpu overrides. */
 if (xnul_amd_public_ready() || xnul_amd_fpu_getter_ready()) return cpuid_info()->cpuid_features;
#endif
	(void) cpuid_info();
	if (!checked) {
		/* check for boot-time fpu limitations */
		if (PE_parse_boot_argn("_fpu", &fpu_arg[0], sizeof(fpu_arg))) {
			printf("limiting fpu features to: %s\n", fpu_arg);
			if (!strncmp("387", fpu_arg, sizeof("387")) || !strncmp("mmx", fpu_arg, sizeof("mmx"))) {
				printf("no sse or sse2\n");
				cpuid_cpu_infop->cpuid_features &= ~(CPUID_FEATURE_SSE | CPUID_FEATURE_SSE2 | CPUID_FEATURE_FXSR);
			} else if (!strncmp("sse", fpu_arg, sizeof("sse"))) {
				printf("no sse2\n");
				cpuid_cpu_infop->cpuid_features &= ~(CPUID_FEATURE_SSE2);
			}
		}
		checked = 1;
	}
	return cpuid_cpu_infop->cpuid_features;
}

uint64_t
cpuid_extfeatures(void)
{
	return cpuid_info()->cpuid_extfeatures;
}

uint64_t
cpuid_leaf7_features(void)
{
	return cpuid_info()->cpuid_leaf7_features;
}

uint64_t
cpuid_leaf7_extfeatures(void)
{
	return cpuid_info()->cpuid_leaf7_extfeatures;
}

const char *
cpuid_vmm_family_string(void)
{
	switch (cpuid_vmm_info()->cpuid_vmm_family) {
	case CPUID_VMM_FAMILY_NONE:
		return "None";

	case CPUID_VMM_FAMILY_VMWARE:
		return "VMWare";

	case CPUID_VMM_FAMILY_PARALLELS:
		return "Parallels";

	case CPUID_VMM_FAMILY_HYVE:
		return "xHyve";

	case CPUID_VMM_FAMILY_HVF:
		return "HVF";

	case CPUID_VMM_FAMILY_KVM:
		return "KVM";

	case CPUID_VMM_FAMILY_UNKNOWN:
	/*FALLTHROUGH*/
	default:
		return "Unknown VMM";
	}
}

static i386_vmm_info_t  *_cpuid_vmm_infop = NULL;
static i386_vmm_info_t  _cpuid_vmm_info;

static __attribute__((noinline)) void
cpuid_init_vmm_info(i386_vmm_info_t *info_p, const i386_cpu_info_t *private_cpu)
{
	uint32_t        reg[4], maxbasic_regs[4];
	uint32_t        max_vmm_leaf;

	bzero(info_p, sizeof(*info_p));

	if (!(private_cpu ? ((private_cpu->cpuid_features & CPUID_FEATURE_VMM) != 0) : cpuid_vmm_present())) {
		return;
	}

	DBG("cpuid_init_vmm_info(%p)\n", info_p);

	/*
	 * Get the highest basic leaf value, then save the cpuid details for that leaf
	 * for comparison with the [ostensible] VMM leaf.
	 */
	cpuid_fn(0, reg);
	cpuid_fn(reg[eax], maxbasic_regs);

	/* do cpuid 0x40000000 to get VMM vendor */
	cpuid_fn(0x40000000, reg);

	/*
	 * If leaf 0x40000000 is non-existent, cpuid will return the values as
	 * if the highest basic leaf was requested, so compare to those values
	 * we just retrieved to see if no vmm is present.
	 */
	if (bcmp(reg, maxbasic_regs, sizeof(reg)) == 0) {
		info_p->cpuid_vmm_family = CPUID_VMM_FAMILY_NONE;
		DBG(" vmm_vendor          : NONE\n");
		return;
	}

	max_vmm_leaf = reg[eax];
	bcopy((char *)&reg[ebx], &info_p->cpuid_vmm_vendor[0], 4);
	bcopy((char *)&reg[ecx], &info_p->cpuid_vmm_vendor[4], 4);
	bcopy((char *)&reg[edx], &info_p->cpuid_vmm_vendor[8], 4);
	info_p->cpuid_vmm_vendor[12] = '\0';

	if (0 == strcmp(info_p->cpuid_vmm_vendor, CPUID_VMM_ID_VMWARE)) {
		/* VMware identification string: kb.vmware.com/kb/1009458 */
		info_p->cpuid_vmm_family = CPUID_VMM_FAMILY_VMWARE;
	} else if (0 == bcmp(info_p->cpuid_vmm_vendor, CPUID_VMM_ID_PARALLELS, 12)) {
		/* Parallels identification string */
		info_p->cpuid_vmm_family = CPUID_VMM_FAMILY_PARALLELS;
	} else if (0 == bcmp(info_p->cpuid_vmm_vendor, CPUID_VMM_ID_HYVE, 12)) {
		/* bhyve/xhyve identification string */
		info_p->cpuid_vmm_family = CPUID_VMM_FAMILY_HYVE;
	} else if (0 == bcmp(info_p->cpuid_vmm_vendor, CPUID_VMM_ID_HVF, 12)) {
		/* HVF identification string */
		info_p->cpuid_vmm_family = CPUID_VMM_FAMILY_HVF;
	} else if (0 == bcmp(info_p->cpuid_vmm_vendor, CPUID_VMM_ID_KVM, 12)) {
		/* KVM identification string */
		info_p->cpuid_vmm_family = CPUID_VMM_FAMILY_KVM;
	} else {
		info_p->cpuid_vmm_family = CPUID_VMM_FAMILY_UNKNOWN;
	}

	/* VMM generic leaves: https://lkml.org/lkml/2008/10/1/246 */
	if (max_vmm_leaf >= 0x40000010) {
		cpuid_fn(0x40000010, reg);

		info_p->cpuid_vmm_tsc_frequency = reg[eax];
		info_p->cpuid_vmm_bus_frequency = reg[ebx];
	}

	cpuid_vmm_detect_pv_interface(info_p, APPLEPV_SIGNATURE, &cpuid_vmm_detect_applepv_features);

	DBG(" vmm_vendor          : %s\n", info_p->cpuid_vmm_vendor);
	DBG(" vmm_family          : %u\n", info_p->cpuid_vmm_family);
	DBG(" vmm_bus_frequency   : %u\n", info_p->cpuid_vmm_bus_frequency);
	DBG(" vmm_tsc_frequency   : %u\n", info_p->cpuid_vmm_tsc_frequency);
}

boolean_t
cpuid_vmm_present(void)
{
	return (cpuid_features() & CPUID_FEATURE_VMM) ? TRUE : FALSE;
}

i386_vmm_info_t *
cpuid_vmm_info(void)
{
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 if (xnul_amd_public_ready()) return &_cpuid_vmm_info;
 if (xnul_amd_native_identity_ready || xnul_native_early_clock_is_active())
  panic("AMD public VMM metadata not ready");
#endif
	if (_cpuid_vmm_infop == NULL) {
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
        if (!cpuid_cpu_infop && (xnul_amd_native_identity_ready || xnul_native_early_clock_is_active()))
            panic("AMD native public VMM admission remains unqualified");
#endif
		cpuid_init_vmm_info(&_cpuid_vmm_info, NULL);
		_cpuid_vmm_infop = &_cpuid_vmm_info;
	}
	return _cpuid_vmm_infop;
}

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
static void
xnul_amd_public_refresh(void)
{
 uint32_t r[4],lo,hi;
 struct xnul_xstate_plan xs;
 i386_vmm_info_t vmm;
 struct xnul_dp332_policy policy;
 const i386_cpu_info_t *info=&cpuid_cpu_info;
 if (!xnul_amd_public_ready() || real_ncpus!=1 || cpu_number()!=0 ||
     cpuid_cpu_infop!=info || _cpuid_vmm_infop!=&_cpuid_vmm_info)
  panic("AMD public refresh context unsupported");
 cpuid_fn(0,r);
 if (r[eax]!=info->cpuid_max_basic || r[ebx]!=0x68747541u ||
     r[edx]!=0x69746e65u || r[ecx]!=0x444d4163u)
  panic("AMD public refresh identity changed");
 cpuid_fn(1,r);
 if (r[eax]!=info->cpuid_signature || quad(r[ecx],r[edx])!=info->cpuid_features ||
     !(get_cr4()&CR4_OSXSAVE))
  panic("AMD public refresh feature transition unsupported");
 __asm__ volatile("xgetbv" : "=a"(lo),"=d"(hi) : "c"(0));
 if (lo!=7 || hi || xnul_xstate_probe(xnul_cpuid_read,NULL,0,&xs)!=XNUL_XSTATE_OK ||
     memcmp(xs.leaf0,info->cpuid_xsave_leaf[0].extended_state,sizeof(xs.leaf0)) ||
     memcmp(xs.leaf1,info->cpuid_xsave_leaf[1].extended_state,sizeof(xs.leaf1)))
  panic("AMD public refresh xstate transition unsupported");
 cpuid_fn(7,r);
 if (quad(r[ecx],r[ebx])!=info->cpuid_leaf7_features ||
     r[edx]!=info->cpuid_leaf7_extfeatures)
  panic("AMD public refresh extended feature transition unsupported");
 xnul_dp332_collect(&policy);
 cpuid_init_vmm_info(&vmm,info);
 if (memcmp(&policy,&xnul_amd_policy,sizeof(policy)) ||
     memcmp(&vmm,&_cpuid_vmm_info,sizeof(vmm)))
  panic("AMD public refresh policy or VMM transition unsupported");
 /* Stable canonical address and content; no Intel workaround or MSR. */
}
#endif

uint32_t
cpuid_vmm_family(void)
{
	return cpuid_vmm_info()->cpuid_vmm_family;
}

uint64_t
cpuid_vmm_get_applepv_features(void)
{
	return cpuid_vmm_info()->cpuid_vmm_applepv_features;
}

static __attribute__((noinline)) cwa_classifier_e
cpuid_wa_required_for(const i386_cpu_info_t *info_p, cpu_wa_e wa)
{
	static uint64_t bootarg_cpu_wa_enables = 0;
	static uint64_t bootarg_cpu_wa_disables = 0;
	static int bootargs_overrides_processed = 0;
	uint32_t        reg[4];

	if (!bootargs_overrides_processed) {
		if (!PE_parse_boot_argn("cwae", &bootarg_cpu_wa_enables, sizeof(bootarg_cpu_wa_enables))) {
			bootarg_cpu_wa_enables = 0;
		}

		if (!PE_parse_boot_argn("cwad", &bootarg_cpu_wa_disables, sizeof(bootarg_cpu_wa_disables))) {
			bootarg_cpu_wa_disables = 0;
		}
		bootargs_overrides_processed = 1;
	}

	if (bootarg_cpu_wa_enables & (1 << wa)) {
		return CWA_FORCE_ON;
	}

	if (bootarg_cpu_wa_disables & (1 << wa)) {
		return CWA_FORCE_OFF;
	}

	switch (wa) {
	case CPU_INTEL_SEGCHK:
		/* First, check to see if this CPU requires the workaround */
		if ((info_p->cpuid_leaf7_extfeatures & CPUID_LEAF7_EXTFEATURE_ACAPMSR) != 0) {
			/* We have ARCHCAP, so check it for either RDCL_NO or MDS_NO */
			uint64_t archcap_msr = rdmsr64(MSR_IA32_ARCH_CAPABILITIES);
			if ((archcap_msr & (MSR_IA32_ARCH_CAPABILITIES_RDCL_NO | MSR_IA32_ARCH_CAPABILITIES_MDS_NO)) != 0) {
				/* Workaround not needed */
				return CWA_OFF;
			}
		}

		if ((info_p->cpuid_leaf7_extfeatures & CPUID_LEAF7_EXTFEATURE_MDCLEAR) != 0) {
			return CWA_ON;
		}

		/*
		 * If the CPU supports the ARCHCAP MSR and neither the RDCL_NO bit nor the MDS_NO
		 * bit are set, OR the CPU does not support the ARCHCAP MSR and the CPU does
		 * not enumerate the presence of the enhanced VERW instruction, report
		 * that the workaround should not be enabled.
		 */
		break;

	case CPU_INTEL_TSXFA:
		/*
		 * Note that if TSX was disabled in cpuid_do_precpuid_was(), the cached cpuid
		 * info will indicate that RTM is *not* supported and this workaround will not
		 * be enabled.
		 */
		/*
		 * Otherwise, if the CPU supports both TSX(HLE) and FORCE_ABORT, return that
		 * the workaround should be enabled.
		 */
		if ((info_p->cpuid_leaf7_extfeatures & CPUID_LEAF7_EXTFEATURE_TSXFA) != 0 &&
		    (info_p->cpuid_leaf7_features & CPUID_LEAF7_FEATURE_RTM) != 0) {
			return CWA_ON;
		}
		break;

	case CPU_INTEL_TSXDA:
		/*
		 * Since this workaround might be requested before cpuid_set_info() is complete,
		 * we need to invoke cpuid directly when looking for the required bits.
		 */
		cpuid_fn(0x7, reg);
		if (reg[edx] & CPUID_LEAF7_EXTFEATURE_ACAPMSR) {
			uint64_t archcap_msr = rdmsr64(MSR_IA32_ARCH_CAPABILITIES);
			/*
			 * If this CPU supports TSX (HLE being the proxy for TSX detection) AND it does
			 * not include a hardware fix for TAA and it supports the TSX_CTRL MSR, disable TSX entirely.
			 * (Note this can be overridden (above) if the cwad boot-arg's value has bit 2 set.)
			 */
			if ((reg[ebx] & CPUID_LEAF7_FEATURE_HLE) != 0 &&
			    (archcap_msr & (MSR_IA32_ARCH_CAPABILITIES_TAA_NO | MSR_IA32_ARCH_CAPABILITIES_TSX_CTRL))
			    == MSR_IA32_ARCH_CAPABILITIES_TSX_CTRL) {
				return CWA_ON;
			}
		}
		break;

	case CPU_INTEL_SRBDS:
		/*
		 * SRBDS mitigations are enabled by default.  CWA_ON returned here indicates
		 * the caller should disable the mitigation.  Mitigations should be disabled
		 * at least for CPUs that advertise MDS_NO *and* (either TAA_NO is set OR TSX
		 * has been disabled).
		 */
		if ((info_p->cpuid_leaf7_extfeatures & CPUID_LEAF7_EXTFEATURE_SRBDS_CTRL) != 0) {
			if ((info_p->cpuid_leaf7_extfeatures & CPUID_LEAF7_EXTFEATURE_ACAPMSR) != 0) {
				uint64_t archcap_msr = rdmsr64(MSR_IA32_ARCH_CAPABILITIES);
				if ((archcap_msr & MSR_IA32_ARCH_CAPABILITIES_MDS_NO) != 0 &&
				    ((archcap_msr & MSR_IA32_ARCH_CAPABILITIES_TAA_NO) != 0 ||
				    cpuid_tsx_disabled)) {
					return CWA_ON;
				}
			}
		}
		break;

	case CPU_INTEL_RSBST:
		/*
		 * RSB-stuffing in the kernel exit trampolines (when returning to user)
		 * RSB depth is 32.  This workaround must be explicitly enabled via the
		 * cwae boot-arg.
		 */
		break;

	default:
		break;
	}

	return CWA_OFF;
}

cwa_classifier_e
cpuid_wa_required(cpu_wa_e wa)
{
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC) && defined(XNUL_STANDALONE_TCG_FPU_DIAGNOSTIC)
 /* Only the already validated native AMD fixture. OFF here describes
  * three Intel-only controls, not an AMD vulnerability or protection.
  * Never honor an Intel MSR opt-out/activation on this AMD record.
  * RSBST and SEGCHK retain the existing policy pending separate work. */
 if (xnul_amd_native_identity_ready) {
  if (xnul_amd_policy_ready() && !strcmp(cpuid_cpu_info.cpuid_vendor,"AuthenticAMD")) {
   if (wa==CPU_INTEL_TSXFA || wa==CPU_INTEL_TSXDA || wa==CPU_INTEL_SRBDS)
    return CWA_OFF;
   /* Preserve existing explicit RSBST overrides. On the scoped
    * AMD record with neither Intel ARCHCAP nor MDCLEAR, SEGCHK
    * also preserves the original classification and overrides.
    * Neither result attests AMD SRSO or TSA mitigation. */
   if (wa==CPU_INTEL_RSBST ||
       (wa==CPU_INTEL_SEGCHK &&
        !(cpuid_cpu_info.cpuid_leaf7_extfeatures &
          (CPUID_LEAF7_EXTFEATURE_ACAPMSR|CPUID_LEAF7_EXTFEATURE_MDCLEAR))))
    return cpuid_wa_required_for(&cpuid_cpu_info,wa);
  }
 }
#endif
 return cpuid_wa_required_for(&cpuid_cpu_info,wa);
}

static void
cpuid_do_precpuid_was(void)
{
	/*
	 * Note that care must be taken not to use any data from the cached cpuid data since it is
	 * likely uninitialized at this point.  That includes calling functions that make use of
	 * that data as well.
	 */

	/* Note the TSX disablement, we do not support force-on since it depends on MSRs being present */
	if (cpuid_wa_required_for(&cpuid_cpu_info, CPU_INTEL_TSXDA) == CWA_ON) {
		/* This must be executed on all logical processors */
		wrmsr64(MSR_IA32_TSX_CTRL, MSR_IA32_TSXCTRL_TSX_CPU_CLEAR | MSR_IA32_TSXCTRL_RTM_DISABLE);
		cpuid_tsx_disabled = true;
	}
}


/*
 * Hunt for Apple Paravirtualization support in the hypervisor class leaves [0x4000_0000-0x4001_0000].
 * Hypervisor interfaces are expected to be found at 0x100 boundaries for compatibility.
 */

static bool
cpuid_vmm_detect_applepv_features(i386_vmm_info_t *info_p, const uint32_t base, const uint32_t max_leaf)
{
	if ((max_leaf - base) < APPLEPV_LEAF_INDEX_MAX) {
		return false;
	}

	/*
	 * Issue cpuid to make sure the interface supports "AH#1" features.
	 * This avoids a possible collision with "Hv#1" used by Hyper-V.
	 */
	uint32_t reg[4];
	char interface[5];
	cpuid_fn(base + APPLEPV_INTERFACE_LEAF_INDEX, reg);
	memcpy(&interface[0], &reg[eax], 4);
	interface[4] = '\0';
	if (0 == strcmp(interface, APPLEPV_INTERFACE)) {
		cpuid_fn(base + APPLEPV_FEATURES_LEAF_INDEX, reg);
		info_p->cpuid_vmm_applepv_features = quad(reg[ecx], reg[edx]);
		return true;
	}
	return false;
}

static void
cpuid_vmm_detect_pv_interface(i386_vmm_info_t *info_p, const char *signature,
    bool (*searcher)(i386_vmm_info_t*, const uint32_t, const uint32_t))
{
	int hcalls;
	if (PE_parse_boot_argn("hcalls", &hcalls, sizeof(hcalls)) &&
	    hcalls == 0) {
		return;
	}

	assert(info_p);
	/*
	 * Look for PV interface matching signature
	 */
	for (uint32_t base = 0x40000100; base < 0x40010000; base += 0x100) {
		uint32_t reg[4];
		char vendor[13];

		cpuid_fn(base, reg);
		memcpy(&vendor[0], &reg[ebx], 4);
		memcpy(&vendor[4], &reg[ecx], 4);
		memcpy(&vendor[8], &reg[edx], 4);
		vendor[12] = '\0';
		if ((0 == strcmp(vendor, signature)) &&
		    (reg[eax] - base) < 0x100 &&
		    (*searcher)(info_p, base, reg[eax])) {
			break;
		}
	}
}

/* Before publication only, the existing early allocator route is needed. */
#include <kern/thread.h>
#include <kern/task.h>
boolean_t xnul_amd_zone_rdrand(boolean_t *,boolean_t);
boolean_t
xnul_amd_zone_rdrand(boolean_t *supported,boolean_t early)
{
 if (xnul_amd_public_ready()) return FALSE;
 return early && xnul_amd_boot_zone_rdrand(supported);
}

/* Publish completed CPU/VMM metadata after RTC/timebase initialization. */
void xnul_amd_publish_boot_cpu(void);
__attribute__((noinline)) void
xnul_amd_publish_boot_cpu(void)
{
 boolean_t tcg=FALSE;
 struct xnul_mem_caps mem;
 struct xnul_xstate_plan xs;
 struct xnul_tsc_feature ext;
 uint32_t lo,hi;
 extern int nx_enabled;
 struct xnul_tlb_plan tlb;
 struct xnul_monitor_plan monitor;
 struct xnul_apic_topology apic;
 char fpu_arg[20]={0};
 i386_cpu_info_t scratch;
 const i386_cpu_info_t *info=&scratch;
 if (!xnul_amd_native_rtc_tcg_present(&tcg)) return;
 extern boolean_t xnul_zone_boot_entropy_complete;
 if (!tcg || !(cpuid_cpu_info.cpuid_features&CPUID_FEATURE_VMM) ||
     __atomic_load_n(&xnul_dp333_state,__ATOMIC_ACQUIRE)!=0 || _cpuid_vmm_infop ||
     !xnul_initial_bootstrap_thread() || startup_phase!=STARTUP_SUB_MACH_IPC ||
     !xnul_zone_boot_entropy_complete || !xnul_amd_native_clock_configured())
  panic("AMD bootstrap CPU publication context rejected");
 xnul_amd_discover_cpu(&scratch,&mem,&xs,NULL);
 __asm__ volatile("xgetbv" : "=a"(lo),"=d"(hi) : "c"(0));
 if (cpuid_cpu_infop || _cpuid_vmm_infop || lo!=7 || hi ||
     info->cpuid_signature!=cpuid_cpu_info.cpuid_signature ||
     info->cpuid_features!=(xnul_amd_native_mem_caps.leaf1|CPUID_FEATURE_OSXSAVE) ||
     info->cpuid_leaf7_features!=cpuid_cpu_info.cpuid_leaf7_features ||
     info->cpuid_leaf7_extfeatures!=cpuid_cpu_info.cpuid_leaf7_extfeatures ||
     info->cpuid_cpufamily!=CPUFAMILY_UNKNOWN || info->cpuid_cpu_type!=CPU_TYPE_X86 ||
     info->cpuid_cpu_subtype!=CPU_SUBTYPE_X86_ARCH1 ||
     info->core_count!=1 || info->thread_count!=1 || !info->cache_linesize ||
     info->cpuid_mwait_leafp || info->cpuid_thermal_leafp || info->cpuid_arch_perf_leafp ||
     info->cpuid_xsave_leafp!=&info->cpuid_xsave_leaf[0] ||
     xs.leaf0[1]!=sizeof(struct x86_avx_thread_state) ||
     memcmp(info->cpuid_xsave_leaf[0].extended_state,xs.leaf0,sizeof(xs.leaf0)) ||
     memcmp(info->cpuid_xsave_leaf[1].extended_state,xs.leaf1,sizeof(xs.leaf1)))
  panic("DP316 private metadata rejected");
 /* Compare independently rediscovered final metadata with the FPU
  * successor, normalizing only the embedded self-pointer. */
 {
  const i386_cpu_info_t *record=xnul_dp339_read();
  if (record!=&cpuid_cpu_info ||
      __atomic_load_n(&xnul_dp339_generation,__ATOMIC_ACQUIRE)!=4 ||
      record->cpuid_xsave_leafp!=&record->cpuid_xsave_leaf[0] ||
      record->cpuid_mwait_leafp || record->cpuid_thermal_leafp ||
      record->cpuid_arch_perf_leafp)
   panic("AMD private FPU final generation unavailable");
  scratch.cpuid_xsave_leafp=record->cpuid_xsave_leafp;
  if (memcmp(&scratch,record,sizeof(scratch)))
   panic("AMD private FPU final generation mismatch");
  info=record;
 }
 /* Diagnostic only: reuse original VMM discovery with the validated private CPU record. */
 if (!xnul_dp333_claim(&xnul_dp333_state))
  panic("AMD private bundle ownership rejected");
 cpuid_init_vmm_info(&_cpuid_vmm_info, info);
 if (cpuid_cpu_infop || _cpuid_vmm_infop ||
     strcmp(_cpuid_vmm_info.cpuid_vmm_vendor,"TCGTCGTCGTCG") ||
     _cpuid_vmm_info.cpuid_vmm_family!=CPUID_VMM_FAMILY_UNKNOWN ||
     _cpuid_vmm_info.cpuid_vmm_tsc_frequency || _cpuid_vmm_info.cpuid_vmm_bus_frequency ||
     (_cpuid_vmm_info.cpuid_vmm_applepv_features&CPUID_LEAF_FEATURE_XNU_DEBUG))
  panic("DP317 private VMM metadata rejected");
 /* Complete metadata check for the already scoped private reference only. */
 if (PE_parse_boot_argn("_fpu",fpu_arg,sizeof(fpu_arg)) ||
     strcmp(info->cpuid_vendor,"AuthenticAMD") ||
     memcmp(&mem,&xnul_amd_native_mem_caps.mem,sizeof(mem)) ||
     info->cpuid_address_bits_physical!=mem.phys_bits ||
     info->cpuid_address_bits_virtual!=mem.linear_bits ||
     xnul_amd_tsc_feature(xnul_cpuid_read,NULL,&ext)!=XNUL_OK ||
     ext.raw_ext!=xnul_amd_native_mem_caps.raw_ext ||
     info->cpuid_extfeatures!=ext.projected ||
     !!(info->cpuid_extfeatures&CPUID_EXTFEATURE_TSCI)!=ext.invariant ||
     !(info->cpuid_extfeatures&CPUID_EXTFEATURE_XD) || !nx_enabled ||
     info->cpuid_microcode_version ||
     xnul_monitor_probe(xnul_cpuid_read,NULL,0,&monitor)!=XNUL_MONITOR_OK || monitor.line_valid ||
     xnul_amd_tlb_probe(xnul_cpuid_read,NULL,&tlb)!=XNUL_OK ||
     memcmp(info->cpuid_tlb,tlb.entries,sizeof(tlb.entries)) ||
     !xnul_amd_native_topology_check(info,&apic) ||
     cpuid_cpu_infop || _cpuid_vmm_infop)
  panic("DP325 private metadata consistency rejected");
 /* The completed canonical record is shared by the validated bundle. */
 if (info!=xnul_dp339_read() || info!=&cpuid_cpu_info ||
     __atomic_load_n(&xnul_dp333_state,__ATOMIC_ACQUIRE)!=1 ||
     cpuid_cpu_infop || _cpuid_vmm_infop)
  panic("AMD private bundle successor rejected");
 xnul_dp332_collect(&xnul_amd_policy);
 if (xnul_amd_policy.signature!=info->cpuid_signature ||
     xnul_amd_policy.maxext!=info->cpuid_max_ext ||
     xnul_amd_policy.applied)
  panic("DP332 capability provenance mismatch");
 __atomic_store_n(&xnul_dp333_state,2,__ATOMIC_RELEASE);
 if (!xnul_amd_policy_ready() || info!=xnul_dp339_read())
  panic("AMD immutable metadata ownership rejected");
 /* Retain the scoped hardware restriction; classifiers are consumed by
  * their actual callers, not exercised as synthetic boot tests. */
 if (cpuid_cpu_info.cpuid_leaf7_extfeatures &
      (CPUID_LEAF7_EXTFEATURE_ACAPMSR|CPUID_LEAF7_EXTFEATURE_MDCLEAR))
  panic("AMD scoped capability mismatch");

 /* The existing bootstrap owner constructs both canonical records.
  * State 2 readers retain the immutable private source throughout.
  * State 3 publishes the completed canonical CPU and VMM records. */
 if (__atomic_load_n(&xnul_dp333_state,__ATOMIC_ACQUIRE)!=2 ||
     cpuid_cpu_infop || _cpuid_vmm_infop ||
     ml_get_interrupts_enabled() ||
     info!=&cpuid_cpu_info ||
     info->cpuid_xsave_leafp!=&info->cpuid_xsave_leaf[0] ||
     info->cpuid_mwait_leafp || info->cpuid_thermal_leafp ||
     info->cpuid_arch_perf_leafp)
  panic("AMD canonical construction context rejected");
 /* Both ABI records are complete before the single publication event.
  * Existing pre-public diagnostic scope is unchanged. */
 cpuid_cpu_infop=&cpuid_cpu_info;
 _cpuid_vmm_infop=&_cpuid_vmm_info;
 __atomic_store_n(&xnul_dp333_state,3,__ATOMIC_RELEASE);






}
