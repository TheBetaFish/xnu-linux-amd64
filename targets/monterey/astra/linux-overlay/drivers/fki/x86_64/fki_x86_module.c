// SPDX-License-Identifier: GPL-2.0-only
/*
 * One service lifecycle, mutually exclusive x86 execution providers.
 * The in-tree provider uses the registered Linux MM/CPU interval. Only a
 * non-interval host can select the legacy Beringia backend. Clock binding
 * and the first RAM loan are checked separately by the bound worker.
 */
#include <linux/errno.h>
#include <linux/time64.h>
#include <linux/printk.h>
#include <asm/cpufeature.h>
#include <asm/pgtable.h>
#include <asm/special_insns.h>
#include <asm/processor-flags.h>
#include "fki.h"
#include "fki_internal.h"
#include "fki_x86_clock.h"
#include "fki_x86_exec.h"
#if defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
#include <asm/fki_switch.h>
#endif

/*
 * Reject unqualified active host modes before any provider initialization.
 * Absence of these modes is not runtime qualification. Never alter host
 * feature flags or suggest disabling protections to satisfy this check.
 */
static int fki_x86_check_host_modes(void)
{
	/* A module on an interval kernel cannot use the private in-tree
	 * transition. An incomplete interval configuration cannot fall back
	 * to a descriptor switch, even on a host where PTI is inactive.
	 */
	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL)) {
#if defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
		if (fki_interval_provider_ready())
			return 0;
#endif
		pr_err("fki: Linux-owned interval unavailable for this host or build\n");
		return -EOPNOTSUPP;
	}
	if (cpu_feature_enabled(X86_FEATURE_PTI)) {
		pr_err("fki: active PTI is not supported by the legacy world switch; refusing initialization\n");
		return -EOPNOTSUPP;
	}
	if (cpu_feature_enabled(X86_FEATURE_IBT)) {
		pr_err("fki: active IBT compatibility is not qualified; refusing initialization\n");
		return -EOPNOTSUPP;
	}
	if (cpu_feature_enabled(X86_FEATURE_FRED)) {
		pr_err("fki: active FRED compatibility is not qualified; refusing initialization\n");
		return -EOPNOTSUPP;
	}
	if (pgtable_l5_enabled()) {
		pr_err("fki: five-level paging compatibility is not qualified; refusing initialization\n");
		return -EOPNOTSUPP;
	}
	/*
	 * CR4.CET, as this CPU has it: Linux sets it whenever kernel IBT or
	 * user shadow-stack support is enabled (setup_cet), whether or not any
	 * thread has a shadow stack active, and pins it (cr4_pinned_mask). While
	 * it is set, clearing CR0.WP raises #GP; the world switch clears CR0.WP to
	 * mark a TSS descriptor available (world_asm.S TSS_AVAILABLE), on every
	 * first entry (bh_world_run sets x_tr_here = 1), with a transition IDT
	 * loaded whose #GP gate spins. The register, not a feature flag, decides.
	 * Read only; never changed here.
	 */
	if (__read_cr4() & X86_CR4_CET) {
		pr_err("fki: CR4.CET is set (kernel IBT or user shadow-stack support); the world switch is not qualified with it; refusing initialization\n");
		return -EOPNOTSUPP;
	}
	return 0;
}

int fki_arch_init(void)
{
	int err = fki_x86_check_host_modes();

	if (err)
		return err;
	err = fki_x86_clock_admit();

	if (err)
		return err;
	err = fki_x86_exec_init();
	if (err)
		fki_x86_clock_reset();
	return err;
}

/* The last step before the services are published (fki_internal.h). */
int fki_arch_start(void)
{
	if (fki_counter_frequency() != NSEC_PER_SEC)
		return -EOPNOTSUPP;
	/* Hotplug and the native NMI policy can change during preparation. */
	return fki_x86_check_host_modes();
}

/* Called once the services are stopped: every foreign CPU is stopped and its thread joined (normally xnu.ko already
 * did, before giving XNU's RAM back; this is the last barrier). */
void fki_arch_close(void)
{
	fki_x86_exec_stop();
}

void fki_arch_exit(void)
{
	fki_x86_exec_exit();
	fki_x86_clock_reset();
}

int fki_x86_exec_linux_runs(void (*fn)(void *), void *arg)
{
	return -EPERM;
}
