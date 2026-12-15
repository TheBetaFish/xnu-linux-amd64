/*
 * Copyright (c) 2007-2011 Apple Inc. All rights reserved.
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

#include <kern/zalloc.h>
#include <mach/mach_time.h>
#include <i386/cpu_data.h>
#include <i386/cpuid.h>
#include <i386/cpu_topology.h>
#include <i386/cpu_threads.h>
#include <i386/lapic.h>
#include <i386/machine_cpu.h>
#include <i386/machine_check.h>
#include <i386/proc_reg.h>

/*
 * At the time of the machine-check exception, all hardware-threads panic.
 * Each thread saves the state of its MCA registers to its per-cpu data area.
 *
 * State reporting is serialized so one thread dumps all valid state for all
 * threads to the panic log. This may entail spinning waiting for other
 * threads to complete saving state to memory. A timeout applies to this wait
 * -- in particular, a 3-strikes timeout may prevent a thread from taking
 * part is the affair.
 */

#define IF(bool, str)    ((bool) ? (str) : "")

static boolean_t        mca_initialized = FALSE;
static boolean_t        mca_MCE_present = FALSE;
static boolean_t        mca_MCA_present = FALSE;
static uint32_t         mca_family = 0;
static unsigned int     mca_error_bank_count = 0;
static boolean_t        mca_control_MSR_present = FALSE;
static boolean_t        mca_cmci_present = FALSE;
static ia32_mcg_cap_t   ia32_mcg_cap;
decl_simple_lock_data(static, mca_lock);

typedef struct {
	ia32_mci_ctl_t          mca_mci_ctl;
	ia32_mci_status_t       mca_mci_status;
	ia32_mci_misc_t         mca_mci_misc;
	ia32_mci_addr_t         mca_mci_addr;
} mca_mci_bank_t;

typedef struct mca_state {
	boolean_t               mca_is_saved;
	boolean_t               mca_is_valid;   /* some state is valid */
	ia32_mcg_ctl_t          mca_mcg_ctl;
	ia32_mcg_status_t       mca_mcg_status;
	mca_mci_bank_t          mca_error_bank[0];
} mca_state_t;
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
#include "banks.h"
/* Boot CPU state has permanent lifetime and the original MCA ABI.
 * Only used in the explicitly selected single-CPU legacy TCG fixture.
 * No exception enablement, MSR writes, error clearing or CPU publication. */
static struct {
 mca_state_t state;
 mca_mci_bank_t banks[10];
} xnul_boot_mca_storage;
_Static_assert(__builtin_offsetof(__typeof__(xnul_boot_mca_storage),banks)==sizeof(mca_state_t),"MCA trailing storage ABI");
_Static_assert(sizeof(mca_mci_bank_t)==32,"MCA bank ABI");
static struct xnul_mca_snapshot xnul_boot_mca_snapshot;
static int
xnul_mca_read_cpuid(void *ctx,uint32_t leaf,uint32_t sub,struct xnul_regs *out)
{
 (void)ctx;uint32_t r[4]={leaf,0,sub,0};cpuid(r);
 out->a=r[0];out->b=r[1];out->c=r[2];out->d=r[3];return 1;
}
static int
xnul_mca_read_register(void *ctx,uint32_t reg,uint64_t *out)
{
 (void)ctx;*out=rdmsr64(reg);return 1;
}

/* A bounded, topology-independent boot snapshot reporter. The normal
 * XNU exception reporter remains unchanged and is not yet qualified.
 * Write directly to the existing panic buffer, not to the console,
 * whose locks and platform state may not yet be initialized. */
#include <kern/debug.h>
static void
xnul_mca_report_text(const char *s)
{
 for(;*s;s++)debug_putc(*s);
}
static void
xnul_mca_report_hex(uint64_t v)
{
 static const char hex[]="0123456789abcdef";
 for(int i=60;i>=0;i-=4)debug_putc(hex[(v>>i)&15]);
}
static void
xnul_boot_mca_report(const struct xnul_mca_snapshot *s)
{
 /* Maximum actual output is below 2048 bytes. Require complete capacity
  * before writing, so the report cannot silently lose a bank. */
 uintptr_t start=(uintptr_t)debug_buf_ptr,base=(uintptr_t)debug_buf_base;
 if(!base||start<base||start-base>debug_buf_size||
    debug_buf_size-(start-base)<2048||s->count!=10)
  panic("AMD boot MCA report buffer unavailable");
 xnul_mca_report_text("XNULINUX MCA boot snapshot: cap=");
 xnul_mca_report_hex(s->cap);xnul_mca_report_text(" ctl=");
 xnul_mca_report_hex(s->ctl);xnul_mca_report_text(" status=");
 xnul_mca_report_hex(s->status);xnul_mca_report_text("\n");
 for(unsigned i=0;i<s->count;i++){
  const struct xnul_mca_bank *b=&s->bank[i];
  xnul_mca_report_text("bank ");debug_putc('0'+i);
  xnul_mca_report_text(" ctl=");xnul_mca_report_hex(b->ctl);
  xnul_mca_report_text(" status=");xnul_mca_report_hex(b->status);
  xnul_mca_report_text(" addr=");xnul_mca_report_hex(b->addr);
  xnul_mca_report_text(" misc=");xnul_mca_report_hex(b->misc);
  xnul_mca_report_text("\n");
 }
 uintptr_t bytes=(uintptr_t)debug_buf_ptr-start;
 if(!bytes||bytes>=2048)
  panic("AMD boot MCA report length rejected");
}
void xnul_boot_mca_prepare(void);
void
xnul_boot_mca_prepare(void)
{
 uint32_t r[4];do_cpuid(0,r);
 if(r[1]!=0x68747541u||r[3]!=0x69746e65u||r[2]!=0x444d4163u)return;
 do_cpuid(1,r);
 if((r[0]&0x0fff0ff0u)!=0x00a00f10u||!(r[2]&(1u<<31)))
  panic("AMD boot MCA fixture identity rejected");
 cpu_data_t *cdp=cpu_datap(0);
 if(real_ncpus!=1||!cdp||cdp!=current_cpu_datap()||cdp->cpu_number!=0||
    cdp->cpu_mca_state||get_cr4()&CR4_MCE||mca_initialized)
  panic("AMD boot MCA storage prerequisites rejected");
 struct xnul_mca_plan plan;
 if(xnul_mca_probe(xnul_mca_read_cpuid,NULL,XNUL_MCA_STANDALONE,&plan)!=XNUL_MCA_OK||
    xnul_mca_tcg_snapshot(&plan,xnul_mca_read_register,NULL,&xnul_boot_mca_snapshot)!=XNUL_MCA_OK||
    xnul_boot_mca_snapshot.cap!=0x100010aULL)
  panic("AMD boot MCA snapshot rejected");
 boolean_t pending=xnul_boot_mca_snapshot.status||xnul_boot_mca_snapshot.valid_count;
 for(unsigned i=0;i<10;i++)
  pending|=xnul_boot_mca_snapshot.bank[i].status!=0;
 if(pending){
  xnul_boot_mca_report(&xnul_boot_mca_snapshot);
  panic("AMD boot MCA pending status preserved");
 }
 bzero(&xnul_boot_mca_storage,sizeof xnul_boot_mca_storage);
 cdp->cpu_mca_state=&xnul_boot_mca_storage.state;

}
#endif


typedef enum {
	CLEAR,
	DUMPING,
	DUMPED
} mca_dump_state_t;
static volatile mca_dump_state_t mca_dump_state = CLEAR;

static void
mca_get_availability(void)
{
	uint64_t        features = cpuid_info()->cpuid_features;
	uint32_t        family =   cpuid_info()->cpuid_family;
	uint32_t        model =    cpuid_info()->cpuid_model;
	uint32_t        stepping = cpuid_info()->cpuid_stepping;

	if ((model == CPUID_MODEL_HASWELL && stepping < 3) ||
	    (model == CPUID_MODEL_HASWELL_ULT && stepping < 1) ||
	    (model == CPUID_MODEL_CRYSTALWELL && stepping < 1)) {
		panic("Haswell pre-C0 steppings are not supported");
	}

	mca_MCE_present = (features & CPUID_FEATURE_MCE) != 0;
	mca_MCA_present = (features & CPUID_FEATURE_MCA) != 0;
	mca_family = family;

	/*
	 * If MCA, the number of banks etc is reported by the IA32_MCG_CAP MSR.
	 */
	if (mca_MCA_present) {
		ia32_mcg_cap.u64 = rdmsr64(IA32_MCG_CAP);
		mca_error_bank_count = ia32_mcg_cap.bits.count;
		mca_control_MSR_present = ia32_mcg_cap.bits.mcg_ctl_p;
		mca_cmci_present = ia32_mcg_cap.bits.mcg_ext_corr_err_p;
	}
}

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
/* Prepare metadata and capture at the original MCA lifecycle entry.
 * A fresh snapshot is required; no writes or clearing of hardware status. */
static void mca_save_state(mca_state_t *);
static struct xnul_mca_snapshot xnul_mca_capture_live;
static uint32_t xnul_mca_signature, xnul_mca_stepping;


static void
xnul_mca_prepare_capture(void)
{
 cpu_data_t *cdp=current_cpu_datap();
 if(!cdp||cdp!=cpu_datap(0)||real_ncpus!=1||
    cdp->cpu_mca_state!=&xnul_boot_mca_storage.state||
    mca_initialized||get_cr4()&CR4_MCE||
    ml_get_interrupts_enabled())
  panic("AMD MCA capture prerequisites rejected");
 struct xnul_mca_plan plan;
 if(xnul_mca_probe(xnul_mca_read_cpuid,NULL,XNUL_MCA_STANDALONE,&plan)!=XNUL_MCA_OK||
    plan.family!=25||plan.model!=1||
    xnul_mca_tcg_snapshot(&plan,xnul_mca_read_register,NULL,&xnul_mca_capture_live)!=XNUL_MCA_OK||
    xnul_mca_capture_live.cap!=xnul_boot_mca_snapshot.cap||
    xnul_mca_capture_live.count!=10||
    xnul_mca_capture_live.ctl!=~0ULL)
  panic("AMD MCA capture capability rejected");
 if(xnul_mca_capture_live.status||xnul_mca_capture_live.valid_count)
  panic("AMD MCA capture pending status preserved");
 for(unsigned i=0;i<10;i++)
  if(xnul_mca_capture_live.bank[i].ctl!=~0ULL||xnul_mca_capture_live.bank[i].status)
   panic("AMD MCA capture bank state rejected");
 ia32_mcg_cap.u64=xnul_mca_capture_live.cap;
 mca_family=plan.family;
 uint32_t identity[4];do_cpuid(1,identity);
 xnul_mca_signature=identity[0];
 xnul_mca_stepping=plan.stepping;

 mca_MCE_present=plan.mce;
 mca_MCA_present=plan.mca;
 mca_error_bank_count=xnul_mca_capture_live.count;
 mca_control_MSR_present=xnul_mca_capture_live.ctl_present;
 mca_cmci_present=ia32_mcg_cap.bits.mcg_ext_corr_err_p;
 simple_lock_init(&mca_lock,0);
 mca_save_state(cdp->cpu_mca_state);
 if(!cdp->cpu_mca_state->mca_is_saved||cdp->cpu_mca_state->mca_is_valid||
    cdp->cpu_mca_state->mca_mcg_status.u64)
  panic("AMD MCA capture result rejected");
 /* The scoped firmware bank controls already permit reporting.
  * Preserve the original saved state and enable MCE without MSR writes. */
 mca_initialized=TRUE;
 set_cr4(get_cr4()|CR4_MCE);

}
#endif

void
mca_cpu_init(void)
{
	unsigned int    i;
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)

 if(current_cpu_datap()->cpu_mca_state==&xnul_boot_mca_storage.state){
  xnul_mca_prepare_capture();
  return;
 }

#endif


	/*
	 * The first (boot) processor is responsible for discovering the
	 * machine check architecture present on this machine.
	 */
	if (!mca_initialized) {
		mca_get_availability();
		mca_initialized = TRUE;
		simple_lock_init(&mca_lock, 0);
	}

	if (mca_MCA_present) {
		/* Enable all MCA features */
		if (mca_control_MSR_present) {
			wrmsr64(IA32_MCG_CTL, IA32_MCG_CTL_ENABLE);
		}

		switch (mca_family) {
		case 0x06:
			/* Enable all but mc0 */
			for (i = 1; i < mca_error_bank_count; i++) {
				wrmsr64(IA32_MCi_CTL(i), 0xFFFFFFFFFFFFFFFFULL);
			}

			/* Clear all errors */
			for (i = 0; i < mca_error_bank_count; i++) {
				wrmsr64(IA32_MCi_STATUS(i), 0ULL);
			}
			break;
		case 0x0F:
			/* Enable all banks */
			for (i = 0; i < mca_error_bank_count; i++) {
				wrmsr64(IA32_MCi_CTL(i), 0xFFFFFFFFFFFFFFFFULL);
			}

			/* Clear all errors */
			for (i = 0; i < mca_error_bank_count; i++) {
				wrmsr64(IA32_MCi_STATUS(i), 0ULL);
			}
			break;
		}
	}

	/* Enable machine check exception handling if available */
	if (mca_MCE_present) {
		set_cr4(get_cr4() | CR4_MCE);
	}
}

boolean_t
mca_is_cmci_present(void)
{
	if (!mca_initialized) {
		mca_cpu_init();
	}
	return mca_cmci_present;
}

void
mca_cpu_alloc(cpu_data_t        *cdp)
{
	vm_size_t       mca_state_size;
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
 /* The boot CPU's permanent state must not be replaced by AP allocation. */
 if(cdp==cpu_datap(0)&&cdp->cpu_mca_state==&xnul_boot_mca_storage.state)
  return;
#endif


	/*
	 * Allocate space for an array of error banks.
	 */
	mca_state_size = sizeof(mca_state_t) +
	    sizeof(mca_mci_bank_t) * mca_error_bank_count;
	cdp->cpu_mca_state = zalloc_permanent_tag(mca_state_size, ZALIGN_PTR,
	    VM_KERN_MEMORY_CPU);
	if (cdp->cpu_mca_state == NULL) {
		printf("mca_cpu_alloc() failed for cpu %d\n", cdp->cpu_number);
		return;
	}

	/*
	 * If the boot processor is yet have its allocation made,
	 * do this now.
	 */
	if (cpu_datap(master_cpu)->cpu_mca_state == NULL) {
		mca_cpu_alloc(cpu_datap(master_cpu));
	}
}

static void
mca_save_state(mca_state_t *mca_state)
{
	mca_mci_bank_t  *bank;
	unsigned int    i;

	assert(!ml_get_interrupts_enabled() || get_preemption_level() > 0);

	if (mca_state == NULL) {
		return;
	}

	mca_state->mca_mcg_ctl = mca_control_MSR_present ?
	    rdmsr64(IA32_MCG_CTL) : 0ULL;
	mca_state->mca_mcg_status.u64 = rdmsr64(IA32_MCG_STATUS);

	bank = (mca_mci_bank_t *) &mca_state->mca_error_bank[0];
	for (i = 0; i < mca_error_bank_count; i++, bank++) {
		bank->mca_mci_ctl        = rdmsr64(IA32_MCi_CTL(i));
		bank->mca_mci_status.u64 = rdmsr64(IA32_MCi_STATUS(i));
		if (!bank->mca_mci_status.bits.val) {
			continue;
		}
		bank->mca_mci_misc = (bank->mca_mci_status.bits.miscv)?
		    rdmsr64(IA32_MCi_MISC(i)) : 0ULL;
		bank->mca_mci_addr = (bank->mca_mci_status.bits.addrv)?
		    rdmsr64(IA32_MCi_ADDR(i)) : 0ULL;
		mca_state->mca_is_valid = TRUE;
	}

	/*
	 * If we're the first thread with MCA state, point our package to it
	 * and don't care about races
	 */
#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
 /* The boot CPU has real state before package topology is constructed.
  * Only that permanent diagnostic storage may use the early path. */
 if(mca_state==&xnul_boot_mca_storage.state && x86_package()==NULL){
  mca_state->mca_is_saved=TRUE;
  return;
 }
#endif
	if (x86_package()->mca_state == NULL) {
		x86_package()->mca_state = mca_state;
	}

	mca_state->mca_is_saved = TRUE;
}

void
mca_check_save(void)
{
	if (mca_dump_state > CLEAR) {
		mca_save_state(current_cpu_datap()->cpu_mca_state);
	}
}

static void
mca_report_cpu_info(void)
{

#if defined(XNUL_STANDALONE_TCG_DIAGNOSTIC)
 /* Fatal reporting must not recurse into unpublished CPUID discovery.
  * Identity was captured at the validated fixture lifecycle entry. */
 if(current_cpu_datap()->cpu_mca_state==&xnul_boot_mca_storage.state &&
    xnul_mca_signature && mca_family==25){
  paniclog_append_noflush(" AMD family: %d model: 1 stepping: %d microcode: unknown\n",mca_family,xnul_mca_stepping);
  paniclog_append_noflush(" signature: 0x%x\n",xnul_mca_signature);
  return;
 }
#endif
	i386_cpu_info_t *infop = cpuid_info();

	paniclog_append_noflush(" family: %d model: %d stepping: %d microcode: %d\n",
	    infop->cpuid_family,
	    infop->cpuid_model,
	    infop->cpuid_stepping,
	    infop->cpuid_microcode_version);
	paniclog_append_noflush(" signature: 0x%x\n",
	    infop->cpuid_signature);
	paniclog_append_noflush(" %s\n",
	    infop->cpuid_brand_string);
}

static void
mca_dump_bank(mca_state_t *state, int i)
{
	mca_mci_bank_t          *bank;
	ia32_mci_status_t       status;

	bank = &state->mca_error_bank[i];
	status = bank->mca_mci_status;
	if (!status.bits.val) {
		return;
	}

	paniclog_append_noflush(" IA32_MC%d_STATUS(0x%x): 0x%016qx\n",
	    i, IA32_MCi_STATUS(i), status.u64);

	if (status.bits.addrv) {
		paniclog_append_noflush(" IA32_MC%d_ADDR(0x%x):   0x%016qx\n",
		    i, IA32_MCi_ADDR(i), bank->mca_mci_addr);
	}

	if (status.bits.miscv) {
		paniclog_append_noflush(" IA32_MC%d_MISC(0x%x):   0x%016qx\n",
		    i, IA32_MCi_MISC(i), bank->mca_mci_misc);
	}
}

static void
mca_cpu_dump_error_banks(mca_state_t *state)
{
	unsigned int            i;

	if (!state->mca_is_valid) {
		return;
	}

	for (i = 0; i < mca_error_bank_count; i++) {
		mca_dump_bank(state, i);
	}
}

void
mca_dump(void)
{
	mca_state_t     *mca_state = current_cpu_datap()->cpu_mca_state;
	uint64_t        deadline;
	unsigned int    i = 0;

	/*
	 * Capture local MCA registers to per-cpu data.
	 */
	mca_save_state(mca_state);

	/*
	 * Serialize: the first caller controls dumping MCA registers,
	 * other threads spin meantime.
	 */
	simple_lock(&mca_lock, LCK_GRP_NULL);
	if (mca_dump_state > CLEAR) {
		simple_unlock(&mca_lock);
		while (mca_dump_state == DUMPING) {
			cpu_pause();
		}
		return;
	}
	mca_dump_state = DUMPING;
	simple_unlock(&mca_lock);

	/*
	 * Wait for all other hardware threads to save their state.
	 * Or timeout.
	 */
	deadline = mach_absolute_time() + LockTimeOut;
	while (mach_absolute_time() < deadline && i < real_ncpus) {
		if (!cpu_datap(i)->cpu_mca_state->mca_is_saved) {
			cpu_pause();
			continue;
		}
		i += 1;
	}

	/*
	 * Report machine-check capabilities:
	 */
	paniclog_append_noflush("Machine-check capabilities: 0x%016qx\n", ia32_mcg_cap.u64);

	mca_report_cpu_info();

	paniclog_append_noflush(" %d error-reporting banks\n", mca_error_bank_count);

	/*
	 * Dump all processor state:
	 */
	for (i = 0; i < real_ncpus; i++) {
		mca_state_t             *mcsp = cpu_datap(i)->cpu_mca_state;
		ia32_mcg_status_t       status;

		if (mcsp == NULL ||
		    mcsp->mca_is_saved == FALSE ||
		    mcsp->mca_mcg_status.u64 == 0 ||
		    !mcsp->mca_is_valid) {
			continue;
		}
		status = mcsp->mca_mcg_status;
		paniclog_append_noflush("Processor %d: IA32_MCG_STATUS: 0x%016qx\n",
		    i, status.u64);
		mca_cpu_dump_error_banks(mcsp);
	}

	/* Update state to release any other threads. */
	mca_dump_state = DUMPED;
}


#if DEVELOPMENT || DEBUG
extern void mca_exception_panic(void);
extern void lapic_trigger_MC(void);
void
mca_exception_panic(void)
{
	lapic_trigger_MC();
}
#endif
