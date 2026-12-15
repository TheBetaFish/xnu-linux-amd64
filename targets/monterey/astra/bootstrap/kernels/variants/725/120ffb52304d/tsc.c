/*
 * Copyright (c) 2005-2007 Apple Inc. All rights reserved.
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

/*
 *	File:		i386/tsc.c
 *	Purpose:	Initializes the TSC and the various conversion
 *			factors needed by other parts of the system.
 */


#include <mach/mach_types.h>

#include <kern/cpu_data.h>
#include <kern/cpu_number.h>
#include <kern/clock.h>
#include <kern/host_notify.h>
#include <kern/macro_help.h>
#include <kern/misc_protos.h>
#include <kern/spl.h>
#include <kern/assert.h>
#include <mach/vm_prot.h>
#include <vm/pmap.h>
#include <vm/vm_kern.h>         /* for kernel_map */
#include <architecture/i386/pio.h>
#include <i386/machine_cpu.h>
#include <i386/cpuid.h>
#include <i386/mp.h>
#include <i386/machine_routines.h>
#include <i386/proc_reg.h>
#include <i386/tsc.h>
#include <i386/misc_protos.h>
#include <pexpert/pexpert.h>
#include <machine/limits.h>
#include <machine/commpage.h>
#include <sys/kdebug.h>
#include <pexpert/device_tree.h>
#include <pexpert/i386/boot.h>
#include "clock_plan.h"

uint64_t        busFCvtt2n = 0;
uint64_t        busFCvtn2t = 0;
uint64_t        tscFreq = 0;
uint64_t        tscFCvtt2n = 0;
uint64_t        tscFCvtn2t = 0;
uint64_t        tscGranularity = 0;
uint64_t        bus2tsc = 0;
uint64_t        busFreq = 0;
uint32_t        flex_ratio = 0;
uint32_t        flex_ratio_min = 0;
uint32_t        flex_ratio_max = 0;

uint64_t        tsc_at_boot = 0;

#define bit(n)          (1ULL << (n))
#define bitmask(h, l)    ((bit(h)|(bit(h)-1)) & ~(bit(l)-1))
#define bitfield(x, h, l) (((x) & bitmask(h,l)) >> l)

/* Decimal powers: */
#define kilo (1000ULL)
#define Mega (kilo * kilo)
#define Giga (kilo * Mega)
#define Tera (kilo * Giga)
#define Peta (kilo * Tera)

#define CPU_FAMILY_PENTIUM_M    (0x6)

/*
 * This routine extracts a frequency property in Hz from the device tree.
 * Also reads any initial TSC value at boot from the device tree.
 */
static uint64_t
EFI_get_frequency(const char *prop)
{
	uint64_t        frequency = 0;
	DTEntry         entry;
	void const      *value;
	unsigned int    size;

	if (SecureDTLookupEntry(0, "/efi/platform", &entry) != kSuccess) {
		kprintf("EFI_get_frequency: didn't find /efi/platform\n");
		return 0;
	}

	/*
	 * While we're here, see if EFI published an initial TSC value.
	 */
	if (SecureDTGetProperty(entry, "InitialTSC", &value, &size) == kSuccess) {
		if (size == sizeof(uint64_t)) {
			tsc_at_boot = *(uint64_t const *) value;
			kprintf("EFI_get_frequency: read InitialTSC: %llu\n",
			    tsc_at_boot);
		}
	}

	if (SecureDTGetProperty(entry, prop, &value, &size) != kSuccess) {
		kprintf("EFI_get_frequency: property %s not found\n", prop);
		return 0;
	}
	if (size == sizeof(uint64_t)) {
		frequency = *(uint64_t const *) value;
		kprintf("EFI_get_frequency: read %s value: %llu\n",
		    prop, frequency);
	}

	return frequency;
}

/* Validate the same measured legacy clock packet without publishing globals.
 * Used for a pre-admission standalone diagnostic only; no EFI fallback. */
enum xnul_clock_status xnul_legacy_clock_preview(struct xnul_clock_plan *);
enum xnul_clock_status
xnul_legacy_clock_preview(struct xnul_clock_plan *plan)
{
 const boot_args *args = (const boot_args *)PE_state.bootArgs;
 struct xnul_clock_packet measured;
 DTEntry chosen;
 const void *value = NULL;
 unsigned int length = 0;
 if (!args || args->efiMode != 0 ||
     SecureDTLookupEntry(NULL, "/chosen", &chosen) != kSuccess ||
     SecureDTGetProperty(chosen, "xnu-clock-v1", &value, &length) != kSuccess ||
     !value || length != sizeof(measured)) {
  return XNUL_CLOCK_FORMAT;
 }
 memcpy(&measured, value, sizeof(measured));
 return xnul_clock_prepare(&measured, rdtsc64(), plan);
}

/*
 * Initialize the various conversion factors needed by code referencing
 * the TSC.
 */

/* DP089: AI-assisted diagnostic only, not a production clock provider.
 * Existing XNU SecureDT, physmap, inl and rdtsc64 primitives.
 * ACPI 1.0 table offsets from specification; no external code copied.
 * Exact isolated 512MiB RAM fixture bounds; no generalized platform claim.
 */
#include "serialized_tsc.h"
#include <i386/pal_routines.h>
#include <i386/rtclock_protos.h>
extern volatile uint64_t xnul_dp117_bsp_anchor[3];
/* Accepted native PM measurement, returned to its sole caller. */
struct xnul_pm_measurement {
 uint64_t hz, last_end;
};
extern uint64_t physmap_base, physmap_max;
volatile uint64_t xnul_dp089_pm_result[8];
volatile uint64_t xnul_dp090_samples[3][7][8];
/* Private diagnostic: first rejected row, then terminal row if any. */
volatile uint64_t xnul_dp151_rejected[2][12];
volatile uint64_t xnul_dp151_retry_state[5];
static boolean_t native_pm_attempted;
void xnul_dp089_pm_done(void);
__attribute__((noinline)) void xnul_dp089_pm_done(void)
{
 __asm__ volatile("" ::: "memory");
}
static const uint8_t *
dp089_ram(uint64_t pa, uint64_t n)
{
 if (!pa || n > 0x20000000ULL || pa > 0x20000000ULL-n ||
     physmap_max <= physmap_base || n > physmap_max-physmap_base ||
     pa > physmap_max-physmap_base-n) return NULL;
 return (const uint8_t *)(uintptr_t)(physmap_base+pa);
}
static uint32_t
dp089_u32(const uint8_t *p)
{
 uint32_t x;
 memcpy(&x,p,4);
 return x;
}
static boolean_t
dp089_sum(const uint8_t *p, unsigned int n)
{
 unsigned int s=0;
 for(unsigned int i=0;i<n;i++) s+=p[i];
 return (s&255)==0;
}
static const uint8_t *
dp089_table(uint64_t pa, unsigned int *n)
{
 const uint8_t *h=dp089_ram(pa,36);
 if(!h) return NULL;
 *n=dp089_u32(h+4);
 if(*n<36 || *n>4096) return NULL;
 h=dp089_ram(pa,*n);
 return h && dp089_sum(h,*n)?h:NULL;
}

static int
dp091_rate(uint32_t start, uint32_t end, uint32_t mask, uint32_t target,
    uint32_t loops, uint64_t a0, uint64_t a1, uint64_t b0, uint64_t b1,
    uint64_t *out)
{
 uint32_t delta;
 uint64_t mid, rate;
 if (!out || (mask != 0xffffffU && mask != 0xffffffffU) ||
     !target || target > 357955U || loops >= 2000000U ||
     a1 < a0 || b0 < a1 || b1 < b0) return 0;
 delta=(end-start)&mask;
 if (delta<target || delta>2U*target || b1-a0>4000000000ULL) return 0;
 mid=(b0+(b1-b0)/2)-(a0+(a1-a0)/2);
 if (!mid || (a1-a0)+(b1-b0)>mid/100) return 0;
 rate=mid*3579545ULL/delta;
 if(rate<10000000ULL || rate>20000000000ULL) return 0;
 *out=rate;
 return 1;
}

/* Classification is consulted only AFTER the unchanged validator rejects.
 * Require the later rate predicate as well: width must be the sole failure. */
static int
dp151_width_only(uint32_t start, uint32_t end, uint32_t mask, uint32_t target,
    uint32_t loops, uint64_t a0, uint64_t a1, uint64_t b0, uint64_t b1)
{
 uint32_t delta;
 uint64_t mid, rate;
 if ((mask != 0xffffffU && mask != 0xffffffffU) ||
     !target || target > 357955U || loops >= 2000000U ||
     a1 < a0 || b0 < a1 || b1 < b0) return 0;
 delta=(end-start)&mask;
 if (delta<target || delta>2U*target || b1-a0>4000000000ULL) return 0;
 mid=(b0+(b1-b0)/2)-(a0+(a1-a0)/2);
 if (!mid || (a1-a0)+(b1-b0)<=mid/100) return 0;
 rate=mid*3579545ULL/delta;
 return rate>=10000000ULL && rate<=20000000000ULL;
}

static void
dp089_pm_probe(boolean_t milan_fixture, boolean_t retry_fixture,
    struct xnul_pm_measurement *measurement)
{
 DTEntry e;
 const void *v=NULL;
 unsigned int n=0, len=0;
 uint64_t rsaddr=0;
 const uint8_t *rs,*root,*f=NULL;
 uint32_t port,mask;
 if (!milan_fixture) xnul_dp089_pm_result[0]=1;
 if (SecureDTLookupEntry(NULL,"/efi/configuration-table/EB9D2D30-2D88-11D3-9A16-0090273FC14D",&e)!=kSuccess ||
     SecureDTGetProperty(e,"table",&v,&n)!=kSuccess || !v || n!=8) goto done;
 memcpy(&rsaddr,v,8);
 rs=dp089_ram(rsaddr,20);
 if(!rs || memcmp(rs,"RSD PTR ",8) || rs[15]!=0 || !dp089_sum(rs,20)) goto done;
 root=dp089_table(dp089_u32(rs+16),&n);
 if(!root || memcmp(root,"RSDT",4) || (n-36)%4) goto done;
 for(unsigned int i=36;i<n;i+=4){
  const uint8_t *h=dp089_ram(dp089_u32(root+i),36);
  if(h && !memcmp(h,"FACP",4)){
   f=dp089_table(dp089_u32(root+i),&len);break;
  }
 }
 if(!f || len<116 || f[91]!=4) goto done;
 port=dp089_u32(f+76);
 if(!port || port>0xfffc) goto done;
 mask=(dp089_u32(f+112)&(1U<<8))?0xffffffffU:0xffffffU;
 if (!milan_fixture) {
  xnul_dp089_pm_result[1]=port;xnul_dp089_pm_result[2]=mask;
 }

 /* Independently authored midpoint measurement. No GPL source copied.
  * Three bounded interval groups; report every raw sample, do not publish rates. */
 const uint32_t targets[3]={35795U,107386U,357955U};
 uint64_t rate=0;
 unsigned int accepted=0, retries=0;
 uint64_t longest[6]={0}, previous_end=0, first_begin=0;
 for(unsigned int g=0;g<3;g++){
  for(unsigned int j=0;j<7;j++){
retry_sample: ;
   uint32_t start,end=0,delta=0,loops=0;
   uint64_t a0,a1,b0=0,b1=0;
   if (milan_fixture) a0=xnul_dp120_serialized_tsc();
   else { __asm__ volatile("lfence" ::: "memory");
    a0=rdtsc64(); __asm__ volatile("lfence" ::: "memory"); }
   start=inl((i386_ioport_t)port)&mask;
   if (milan_fixture) a1=xnul_dp120_serialized_tsc();
   else { __asm__ volatile("lfence" ::: "memory"); a1=rdtsc64(); }
   for(loops=0;loops<2000000U;loops++){
    if (milan_fixture) b0=xnul_dp120_serialized_tsc();
    else { __asm__ volatile("lfence" ::: "memory"); b0=rdtsc64();
     __asm__ volatile("lfence" ::: "memory"); }
    end=inl((i386_ioport_t)port)&mask;
    if (milan_fixture) b1=xnul_dp120_serialized_tsc();
    else { __asm__ volatile("lfence" ::: "memory"); b1=rdtsc64(); }
    delta=(end-start)&mask;
    if(delta>=targets[g]) break;
   }
   if (!milan_fixture) {
   xnul_dp090_samples[g][j][0]=start;
   xnul_dp090_samples[g][j][1]=end;
   xnul_dp090_samples[g][j][2]=a0;
   xnul_dp090_samples[g][j][3]=a1;
   xnul_dp090_samples[g][j][4]=b0;
   xnul_dp090_samples[g][j][5]=b1;
   xnul_dp090_samples[g][j][6]=loops;
   xnul_dp090_samples[g][j][7]=delta;
   }
   int valid=dp091_rate(start,end,mask,targets[g],loops,a0,a1,b0,b1,&rate);
   if (milan_fixture && retry_fixture && (!valid || a0<=previous_end)) {
    int width=!valid && a0>previous_end &&
        xnul_dp117_bsp_anchor[0]==0x584e554c44503117ULL &&
        xnul_dp117_bsp_anchor[2]==1 &&
        xnul_dp117_bsp_anchor[1]!=0 &&
        xnul_dp117_bsp_anchor[1]<a0 &&
        dp151_width_only(start,end,mask,targets[g],loops,a0,a1,b0,b1);
    if (!retries && width) {
     retries=1;
     /* Replacement must also follow the discarded bracket in time. */
     previous_end=b1;
     goto retry_sample;
    }
    goto done;
   }
   if(!valid) {
    if (retry_fixture && !milan_fixture) {
     unsigned int index=retries;
     int width=dp151_width_only(start,end,mask,targets[g],loops,a0,a1,b0,b1);
     for(unsigned int i=0;i<8;i++) xnul_dp151_rejected[index][i]=xnul_dp090_samples[g][j][i];
     xnul_dp151_rejected[index][8]=g;
     xnul_dp151_rejected[index][9]=j;
     xnul_dp151_rejected[index][10]=targets[g];
     xnul_dp151_rejected[index][11]=(uint64_t)width;
     xnul_dp151_retry_state[0]=index+1;
     xnul_dp151_retry_state[1]=accepted;
     if (!retries && width) {
      retries=1;
      xnul_dp151_retry_state[2]=1;
      goto retry_sample;
     }
     xnul_dp151_retry_state[3]=1;
    }
    goto done;
   }
   if (milan_fixture) {
    if (a0 <= previous_end) goto done;
    if (!accepted) first_begin=a0;
    previous_end=b1;
    if (g==2 && j>0) longest[j-1]=rate;
   }
   accepted++;
  }
 }
 if (!milan_fixture) {
  xnul_dp089_pm_result[3]=accepted;
  xnul_dp089_pm_result[0]=2;
 }
 if (milan_fixture && accepted==21 &&
     xnul_dp117_bsp_anchor[0]==0x584e554c44503117ULL &&
     xnul_dp117_bsp_anchor[2]==1 &&
     xnul_dp117_bsp_anchor[1]!=0 &&
     xnul_dp117_bsp_anchor[1]<first_begin && measurement) {
  for (unsigned i=1;i<6;i++) {
   uint64_t v=longest[i]; unsigned j=i;
   while (j && longest[j-1]>v) { longest[j]=longest[j-1]; --j; }
   longest[j]=v;
  }
  measurement->hz=longest[2]+(longest[3]-longest[2])/2;
  measurement->last_end=previous_end;
 }


done:
 if (!milan_fixture) xnul_dp089_pm_done();
}


/* Commit conversion factors from the accepted native PM measurement.
 * The loader epoch remains absent in this scoped firmware path. */
static __attribute__((noinline)) void
xnul_native_clock_prepare(uint64_t hz,uint64_t last_end)
{
 DTEntry platform;
 const void *value=NULL;
 unsigned int size=0;
 uint64_t scale,base;
 uint32_t r[4];
 if (tscFreq || busFreq || tsc_at_boot ||
     tscFCvtt2n || tscFCvtn2t || busFCvtt2n || busFCvtn2t ||
     tscGranularity || bus2tsc || real_ncpus!=1 || cpu_number()!=0 ||
     ml_get_interrupts_enabled())
  panic("AMD native clock preparation context rejected");
 do_cpuid(0x80000000U,r);
 if (r[0]<0x80000001U || hz<=1000067800ULL || hz>20000000000ULL)
  panic("AMD native clock input rejected");
 do_cpuid(0x80000001U,r);
 if (!(r[3]&(1U<<27)))
  panic("AMD native clock capability rejected");
 scale=(1000000000ULL<<32)/hz;
 base=xnul_dp120_serialized_tsc();
 if (!scale || scale>UINT32_MAX || !xnul_dp117_bsp_anchor[1] ||
     base<=xnul_dp117_bsp_anchor[1] || !last_end || base<=last_end)
  panic("AMD native clock measurement rejected");
 if (SecureDTLookupEntry(NULL,"/efi/platform",&platform)!=kSuccess)
  panic("AMD native clock firmware context rejected");
 if (SecureDTGetProperty(platform,"InitialTSC",&value,&size)==kSuccess)
  panic("AMD native early TSC context rejected");
 tscFreq=hz;
 tscFCvtt2n=scale;
 tscFCvtn2t=UINT64_MAX/scale;
}

/* Only the exact existing native Milan diagnostic branch sets this latch.
 * The caller must stop at the bounded original pre-SMP CPU return. */
static volatile unsigned xnul_native_early_tsc_active;
unsigned xnul_native_early_clock_is_active(void);
__attribute__((noinline)) unsigned
xnul_native_early_clock_is_active(void)
{
 return xnul_native_early_tsc_active;
}
void xnul_native_early_clock_stop(void);
__attribute__((noinline)) void
xnul_native_early_clock_stop(void)
{
 if (xnul_native_early_tsc_active)
  panic("AMD native pre-SMP CPU diagnostic complete; admission pending");
}

/* Exact native diagnostic CPUID identity predicate, also used at RTC. */
boolean_t xnul_native_tcg_identity(void);
__attribute__((noinline)) boolean_t
xnul_native_tcg_identity(void)
{
 uint32_t r[4];
 do_cpuid(0,r);
 if (r[0]<1 || r[1]!=0x68747541U || r[3]!=0x69746e65U || r[2]!=0x444d4163U)
  return FALSE;
 do_cpuid(1,r);
 if ((r[0]&0x0fff0ff0U)!=0x00a00f10U || !(r[2]&(1U<<31)) || !(r[3]&(1U<<4)))
  return FALSE;
 do_cpuid(0x40000000U,r);
 return r[0]>=0x40000000U && r[0]<=0x4000ffffU && !memcmp(&r[1],"TCGTCGTCGTCG",12);
}

void
tsc_init(void)
{
	boolean_t       N_by_2_bus_ratio = FALSE;


	/* XNULinux Legacy clock handoff v1: measured in this boot, never a
	 * fabricated EFI FSB ratio. busFreq denotes the local APIC timer rate,
	 * as in the existing hypervisor-frequency path.
	 * Method 2: measured ACPI PM timer reference (default Legacy loader);
	 * method 1: historical PIT calibration, retained for explicit compatibility. */
	const boot_args *args = (const boot_args *)PE_state.bootArgs;
	if (args && args->efiMode == 0) {
		struct xnul_clock_plan plan;
		if (xnul_legacy_clock_preview(&plan) != XNUL_CLOCK_OK) {
			panic("Invalid or missing XNULinux Legacy clock calibration");
		}
		tscFreq = plan.tsc_hz;
		busFreq = plan.apic_hz;
		tsc_at_boot = plan.initial_tsc;
		busFCvtt2n = plan.apic_to_ns;
		busFCvtn2t = plan.ns_to_apic;
		tscFCvtt2n = plan.tsc_to_ns;
		tscFCvtn2t = plan.ns_to_tsc;
		tscGranularity = plan.granularity;
		bus2tsc = plan.apic_to_tsc;
		return;
	}


 /* DP113: isolated TCG UP measurement only, no clock publication or
  * admission change. The runner independently checks the exact same-boot
  * firmware mapping and metadata before proceeding to this call. */
 if (args && args->efiMode==64 && args->Version==kBootArgsVersion2 &&
     real_ncpus==1 && cpu_number()==0 && !ml_get_interrupts_enabled()) {
  if (xnul_native_tcg_identity()) {
     extern void xnul_amd_native_discover_cpu(void);
     struct xnul_pm_measurement measurement={0};
     boolean_t retry_fixture=!native_pm_attempted;
     native_pm_attempted=TRUE;
     dp089_pm_probe(TRUE,retry_fixture,&measurement);
     if (!measurement.hz || !measurement.last_end)
      panic("AMD native TSC discovery rejected");
     xnul_amd_native_discover_cpu();
     if (xnul_native_early_tsc_active)
      panic("AMD native early TSC context rejected");
     xnul_native_clock_prepare(measurement.hz,measurement.last_end);
     xnul_native_early_tsc_active=1;
     return;
  }
 }

	if (cpuid_vmm_present()) {
		kprintf("VMM vendor %s TSC frequency %u KHz bus frequency %u KHz\n",
		    cpuid_vmm_family_string(),
		    cpuid_vmm_info()->cpuid_vmm_tsc_frequency,
		    cpuid_vmm_info()->cpuid_vmm_bus_frequency);

		if (cpuid_vmm_info()->cpuid_vmm_tsc_frequency &&
		    cpuid_vmm_info()->cpuid_vmm_bus_frequency) {
			busFreq = (uint64_t)cpuid_vmm_info()->cpuid_vmm_bus_frequency * kilo;
			busFCvtt2n = ((1 * Giga) << 32) / busFreq;
			busFCvtn2t = 0xFFFFFFFFFFFFFFFFULL / busFCvtt2n;

			tscFreq = (uint64_t)cpuid_vmm_info()->cpuid_vmm_tsc_frequency * kilo;
			tscFCvtt2n = ((1 * Giga) << 32) / tscFreq;
			tscFCvtn2t = 0xFFFFFFFFFFFFFFFFULL / tscFCvtt2n;

			tscGranularity = tscFreq / busFreq;

			bus2tsc = tmrCvt(busFCvtt2n, tscFCvtn2t);

			return;
		}
	}

	switch (cpuid_cpufamily()) {
	case CPUFAMILY_INTEL_KABYLAKE:
	case CPUFAMILY_INTEL_ICELAKE:
	case CPUFAMILY_INTEL_SKYLAKE: {
		/*
		 * SkyLake and later has an Always Running Timer (ART) providing
		 * the reference frequency. CPUID leaf 0x15 determines the
		 * rationship between this and the TSC frequency expressed as
		 *   -	multiplier (numerator, N), and
		 *   -	divisor (denominator, M).
		 * So that TSC = ART * N / M.
		 */
		i386_cpu_info_t *infop = cpuid_info();
		cpuid_tsc_leaf_t *tsc_leafp = &infop->cpuid_tsc_leaf;
		uint64_t         N = (uint64_t) tsc_leafp->numerator;
		uint64_t         M = (uint64_t) tsc_leafp->denominator;
		uint64_t         refFreq;

		refFreq = EFI_get_frequency("ARTFrequency");
		if (refFreq == 0) {
			/*
			 * Intel Scalable Processor (Xeon-SP) CPUs use a different
			 * ART frequency.  Use that default here if EFI didn't
			 * specify the frequency.  Since Xeon-SP uses the same
			 * DisplayModel / DisplayFamily as Xeon-W, we need to
			 * use the platform ID (or, as XNU calls it, the "processor
			 * flag") to differentiate the two.
			 */
			if (cpuid_family() == 0x06 &&
			    infop->cpuid_model == CPUID_MODEL_SKYLAKE_W &&
			    is_xeon_sp(infop->cpuid_processor_flag)) {
				refFreq = BASE_ART_CLOCK_SOURCE_SP;
			} else {
				refFreq = BASE_ART_CLOCK_SOURCE;
			}
		}

		assert(N != 0);
		assert(M != 1);
		tscFreq = refFreq * N / M;
		busFreq = tscFreq;              /* bus is APIC frequency */

		kprintf(" ART: Frequency = %6d.%06dMHz, N/M = %lld/%llu\n",
		    (uint32_t)(refFreq / Mega),
		    (uint32_t)(refFreq % Mega),
		    N, M);

		break;
	}
	default: {
		uint64_t msr_flex_ratio;
		uint64_t msr_platform_info;

		/* See if FLEX_RATIO is being used */
		msr_flex_ratio = rdmsr64(MSR_FLEX_RATIO);
		msr_platform_info = rdmsr64(MSR_PLATFORM_INFO);
		flex_ratio_min = (uint32_t)bitfield(msr_platform_info, 47, 40);
		flex_ratio_max = (uint32_t)bitfield(msr_platform_info, 15, 8);
		/* No BIOS-programed flex ratio. Use hardware max as default */
		tscGranularity = flex_ratio_max;
		if (msr_flex_ratio & bit(16)) {
			/* Flex Enabled: Use this MSR if less than max */
			flex_ratio = (uint32_t)bitfield(msr_flex_ratio, 15, 8);
			if (flex_ratio < flex_ratio_max) {
				tscGranularity = flex_ratio;
			}
		}

		busFreq = EFI_get_frequency("FSBFrequency");
		/* If EFI isn't configured correctly, use a constant
		 * value. See 6036811.
		 */
		if (busFreq == 0) {
			busFreq = BASE_NHM_CLOCK_SOURCE;
		}

		break;
	}
	case CPUFAMILY_INTEL_PENRYN: {
		uint64_t        prfsts;

		prfsts = rdmsr64(IA32_PERF_STS);
		tscGranularity = (uint32_t)bitfield(prfsts, 44, 40);
		N_by_2_bus_ratio = (prfsts & bit(46)) != 0;

		busFreq = EFI_get_frequency("FSBFrequency");
	}
	}

 /* DP091 diagnostic fallback for this isolated fixture only.
  * No synthetic bus rate, and no claim of a boot epoch when InitialTSC is absent.
  * The run is stopped immediately after rtclock_early_init returns. */
 if (!tscFreq && !tscGranularity && !N_by_2_bus_ratio &&
     args && args->efiMode == 64) {
  uint64_t rates[6], rate, med, cvt, now;
  unsigned int j,k;
  /* Scope only this existing Intel TCG UP EFI64 diagnostic path.
   * Other callers retain the original no-retry behavior. */
  boolean_t retry_fixture=FALSE;
  if (args->Version==kBootArgsVersion2 && real_ncpus==1 &&
      cpu_number()==0 && !ml_get_interrupts_enabled()) {
   uint32_t r[4];
   do_cpuid(0,r);
   if (r[0]>=1 && r[1]==0x756e6547U && r[3]==0x49656e69U && r[2]==0x6c65746eU) {
    do_cpuid(1,r);
    if ((r[2]&(1U<<31)) && (r[3]&(1U<<4)) && (r[3]&(1U<<26))) {
     do_cpuid(0x40000000U,r);
     if (r[0]>=0x40000000U && r[0]<=0x4000ffffU &&
         !memcmp(&r[1],"TCGTCGTCGTCG",12))
      retry_fixture=TRUE;
    }
   }
  }
  /* One eligibility entry per boot, not a renewed retry budget on reentry.
   * This latch does not establish a general reentrancy or SMP guarantee. */
  if (retry_fixture) {
   if (xnul_dp151_retry_state[4]) retry_fixture=FALSE;
   else xnul_dp151_retry_state[4]=1;
  }
  dp089_pm_probe(FALSE, retry_fixture,NULL);
  if (xnul_dp089_pm_result[0]!=2) goto dp091_stop;
  for(j=0;j<6;j++) {
   const volatile uint64_t *s=xnul_dp090_samples[2][j+1];
   if(!dp091_rate((uint32_t)s[0],(uint32_t)s[1],(uint32_t)xnul_dp089_pm_result[2],
       357955U,(uint32_t)s[6],s[2],s[3],s[4],s[5],&rate)) goto dp091_stop;
   rates[j]=rate;
  }
  for(j=0;j<6;j++) for(k=j+1;k<6;k++) if(rates[j]>rates[k]){
   rate=rates[j];rates[j]=rates[k];rates[k]=rate;
  }
  med=rates[2]+(rates[3]-rates[2])/2;
  if(rates[5]-rates[0]>med/100) goto dp091_stop;
  cvt=(1000000000ULL<<32)/med;
  now=rdtsc64();
  if(!cvt || tsc_at_boot>now) goto dp091_stop;
  tscFreq=med; tscFCvtt2n=cvt; tscFCvtn2t=0xffffffffffffffffULL/cvt;
  /* No bus frequency or conversion is ready. Retain upstream epoch behavior
   * (zero if no InitialTSC property); its actual boot semantics remain open. */
  busFreq=0;busFCvtt2n=0;busFCvtn2t=0;bus2tsc=0;
  return;
dp091_stop:
  /* Isolated diagnostic terminal failure, not a production failure policy. */
  xnul_dp089_pm_result[0]=4;
  for(;;) __asm__ volatile("hlt");
 }
	if (busFreq != 0) {
		busFCvtt2n = ((1 * Giga) << 32) / busFreq;
		busFCvtn2t = 0xFFFFFFFFFFFFFFFFULL / busFCvtt2n;
	} else {
		panic("tsc_init: EFI not supported!");
	}

	kprintf(" BUS: Frequency = %6d.%06dMHz, "
	    "cvtt2n = %08X.%08X, cvtn2t = %08X.%08X\n",
	    (uint32_t)(busFreq / Mega),
	    (uint32_t)(busFreq % Mega),
	    (uint32_t)(busFCvtt2n >> 32), (uint32_t)busFCvtt2n,
	    (uint32_t)(busFCvtn2t >> 32), (uint32_t)busFCvtn2t);

	if (tscFreq == busFreq) {
		bus2tsc = 1;
		tscGranularity = 1;
		tscFCvtn2t = busFCvtn2t;
		tscFCvtt2n = busFCvtt2n;
	} else {
		/*
		 * Get the TSC increment.  The TSC is incremented by this
		 * on every bus tick.  Calculate the TSC conversion factors
		 * to and from nano-seconds.
		 * The tsc granularity is also called the "bus ratio".
		 * If the N/2 bit is set this indicates the bus ration is
		 * 0.5 more than this - i.e.  that the true bus ratio
		 * is (2*tscGranularity + 1)/2.
		 */
		if (N_by_2_bus_ratio) {
			tscFCvtt2n = busFCvtt2n * 2 / (1 + 2 * tscGranularity);
		} else {
			tscFCvtt2n = busFCvtt2n / tscGranularity;
		}

		tscFreq = ((1 * Giga) << 32) / tscFCvtt2n;
		tscFCvtn2t = 0xFFFFFFFFFFFFFFFFULL / tscFCvtt2n;

		/*
		 * Calculate conversion from BUS to TSC
		 */
		bus2tsc = tmrCvt(busFCvtt2n, tscFCvtn2t);
	}

	kprintf(" TSC: Frequency = %6d.%06dMHz, "
	    "cvtt2n = %08X.%08X, cvtn2t = %08X.%08X, gran = %lld%s\n",
	    (uint32_t)(tscFreq / Mega),
	    (uint32_t)(tscFreq % Mega),
	    (uint32_t)(tscFCvtt2n >> 32), (uint32_t)tscFCvtt2n,
	    (uint32_t)(tscFCvtn2t >> 32), (uint32_t)tscFCvtn2t,
	    tscGranularity, N_by_2_bus_ratio ? " (N/2)" : "");
}

void
tsc_get_info(tscInfo_t *info)
{
	info->busFCvtt2n     = busFCvtt2n;
	info->busFCvtn2t     = busFCvtn2t;
	info->tscFreq        = tscFreq;
	info->tscFCvtt2n     = tscFCvtt2n;
	info->tscFCvtn2t     = tscFCvtn2t;
	info->tscGranularity = tscGranularity;
	info->bus2tsc        = bus2tsc;
	info->busFreq        = busFreq;
	info->flex_ratio     = flex_ratio;
	info->flex_ratio_min = flex_ratio_min;
	info->flex_ratio_max = flex_ratio_max;
}

#if DEVELOPMENT || DEBUG
void
cpu_data_tsc_sync_deltas_string(char *buf, uint32_t buflen,
    uint32_t start_cpu, uint32_t end_cpu)
{
	int cnt;
	uint32_t offset = 0;

	if (start_cpu >= real_ncpus || end_cpu >= real_ncpus) {
		if (buflen >= 1) {
			buf[0] = 0;
		}
		return;
	}

	for (uint32_t curcpu = start_cpu; curcpu <= end_cpu; curcpu++) {
		cnt = snprintf(buf + offset, buflen - offset, "0x%llx ", cpu_datap(curcpu)->tsc_sync_delta);
		if (cnt < 0 || (offset + (unsigned) cnt >= buflen)) {
			break;
		}
		offset += cnt;
	}
	if (offset >= 1) {
		buf[offset - 1] = 0;    /* Clip the final, trailing space */
	}
}
#endif /* DEVELOPMENT || DEBUG */
