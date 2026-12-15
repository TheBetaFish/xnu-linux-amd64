// SPDX-License-Identifier: GPL-2.0-only
/*
 * fki.ko, x86_64: the execution backend, the foreign-world half of Beringia's host interface (exec/include/beringia/
 * host.h, "the foreign world" and "facts about the host"): XNU's CPUs as Linux kernel threads bound to Linux CPUs, a
 * full world switch per CPU, host calls run in Linux, interrupts and NMIs handed to Linux, one-shot timers, idle, kicks
 * and the stop (Beringia docs/architecture.md sections 3-6, ADR 0002/0003).
 *
 * Source: cxgreat2014/Beringia 39980d4b397360cd65b0adeff35b8fd8b68dacc5, host/cpu.c, host/arch/x86_64/world.{c,h},
 * host/arch/x86_64/world_asm.S (GPL-2.0-only) and host/include/beringia/host.h (MIT), in exec/, changed only where
 * marked XNULINUX: A1, the host-call trampoline reads TSC_AUX with RDTSCP instead of RDPID (the target CPUs i5-7500T,
 * i7-4770 have no RDPID); the <asm/cpuid/api.h> include of Linux 7.3. The functions below are Beringia host/main.c's
 * (GPL-2.0-only) for the same interface, without its trace file. Beringia's memory (mem.c: kallsyms through a kprobe),
 * devices and selftest are not used: XNU's RAM is fki_contig_alloc's, its devices are xnu.ko's linux64 services.
 *
 * Owner authorization of 2026-12-10: implemented in the candidate only; not loaded, not activated, not qualified.
 * Every Linux interface used is a 7.3 module export (checks/integration/).
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <asm/tsc.h>
#include <asm/pgtable.h>
#include <asm/special_insns.h>
#include <linux/preempt.h>
#include <linux/irqflags.h>
#include <linux/sched.h>
#include <linux/cpumask.h>
#include <linux/dmi.h>
#include <linux/uuid.h>
#include "exec/internal.h"
#include "exec/arch/x86_64/world.h"
#include "fki_x86_exec.h"
#include "fki_x86_exec_api.h"
#if defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
#include <asm/fki_switch.h>
#include "fki_x86_contig_bound.h"
#endif

/* One line to the kernel log. Never sleeps, from any context but an NMI. */
void bh_log(const char *s)
{
	pr_info(BH_NAME ": %s\n", s);
}
EXPORT_SYMBOL(bh_log);

void bh_logf(const char *fmt, ...)
{
	char buf[256];
	va_list ap;

	va_start(ap, fmt);
	vscnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	bh_log(buf);
}
EXPORT_SYMBOL(bh_logf);

bh_u64 bh_tsc_hz(void)
{
	return (bh_u64)tsc_khz * 1000;
}
EXPORT_SYMBOL(bh_tsc_hz);

/* The Linux-owned root has its own mappings and event landing. Do not
 * expose the legacy PDPT copy, IRQ forwarding or preemption transitions.
 */
#ifndef CONFIG_X86_FKI_INTERVAL
static u64 *bh_linux_pml4(void)
{
	return (u64 *)__va(__read_cr3() & CR3_ADDR_MASK);
}

void bh_linux_pdpt(bh_u64 out[512])
{
	u64 e = bh_linux_pml4()[511];

	memcpy(out, __va(e & PTE_PFN_MASK), 4096);
}
EXPORT_SYMBOL(bh_linux_pdpt);

void bh_pml4_used(unsigned char used[512])
{
	u64 *pml4 = bh_linux_pml4();
	int i;

	for (i = 0; i < 512; i++)
		used[i] = i >= 256 && (pml4[i] & _PAGE_PRESENT);
}
EXPORT_SYMBOL(bh_pml4_used);

void fki_exec_sleepable_enter(void)
{
	preempt_enable();
	local_irq_enable();
}
EXPORT_SYMBOL(fki_exec_sleepable_enter);

void fki_exec_sleepable_leave(void)
{
	local_irq_disable();
	preempt_disable();
}
EXPORT_SYMBOL(fki_exec_sleepable_leave);

/*
 * Beringia loader/hostcalls.c ldr_forward, its forwarding part: Linux's handler runs as if it had interrupted an
 * ordinary preemptible kernel thread (preemption is off only for the world switch), so a CPU that stays busy in the
 * foreign world still reports RCU quiescent states from its tick. Interrupts stay off, so nothing schedules here;
 * that waits for bh_yield.
 */
long fki_exec_forward(int cpu, unsigned long vector)
{
	preempt_enable();
	bh_reinject_irq((unsigned int)vector);
	preempt_disable();
	if (need_resched())
		bh_yield();
	return bh_stop_requested(cpu) ? BH_ABORT : 0;
}
EXPORT_SYMBOL(fki_exec_forward);
#endif

int fki_exec_linux_cpu(int want)
{
	int cpu, last = -1;

	if (want >= 0)
		return want < nr_cpu_ids && cpu_online(want) ? want : -1;
	for_each_online_cpu(cpu)
		last = cpu;
	return last;
}
EXPORT_SYMBOL(fki_exec_linux_cpu);

int fki_platform_uuid(unsigned char out[16])
{
	const char *s = dmi_get_system_info(DMI_PRODUCT_UUID);
	uuid_t u;

	if (!s || uuid_parse(s, &u) || uuid_is_null(&u))
		return -ENOENT;
	memcpy(out, u.b, 16);
	return 0;
}
EXPORT_SYMBOL(fki_platform_uuid);

/* The interval owns its descriptor blocks and allocates them per worker.
 * No legacy threads, IDTs, timers or NMI handlers in this configuration.
 */
int fki_x86_exec_init(void)
{
	int err;

	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL)) {
#if defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
		return fki_interval_provider_ready() ? 0 : -EOPNOTSUPP;
#else
		return -EOPNOTSUPP;
#endif
	}

	/* The timer and idle conversions divide by the calibrated frequency. */
	if (!tsc_khz)
		return -ENODEV;
	err = bh_world_init();
	if (err)
		return err;
	return bh_cpu_init();
}

/* fki_arch_close: no foreign CPU runs after this returns (the stop joins every thread). */
void fki_x86_exec_stop(void)
{
	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL)) {
#if defined(CONFIG_X86_FKI_INTERVAL_ENTRY) && !defined(MODULE)
		fki_x86_stop_first();
#endif
		return;
	}
	bh_cpu_stop_all();
}

/* Module unload (fki_arch_exit). */
void fki_x86_exec_exit(void)
{
	if (IS_ENABLED(CONFIG_X86_FKI_INTERVAL))
		return;
	bh_cpu_exit();
}
