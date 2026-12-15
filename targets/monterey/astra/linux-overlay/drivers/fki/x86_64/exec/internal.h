/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * fki.ko execution backend: internals shared between its files. From Beringia 39980d4b host/internal.h (GPL-2.0-only),
 * reduced to the execution part (cpu.c, arch/x86_64/world.*); Beringia's memory, device and selftest parts are not
 * used (XNU's RAM comes from fki_contig_alloc, its devices from xnu.ko's linux64 services).
 */
#ifndef BERINGIA_HOST_INTERNAL_H
#define BERINGIA_HOST_INTERNAL_H

#include <beringia/host.h>

/* One instance (Beringia's ADR 0009 second instance is not built): the kernel log prefix, thread and NMI names. */
#define BH_NAME         "fki-exec"

/* cpu.c */
int bh_cpu_init(void);
#if defined(CONFIG_X86_FKI_INTERVAL) && !defined(MODULE)
#include <asm/fki_task_mm.h>
struct fki_region;
struct fki_first_start;
struct fki_cpu;
struct kthread_worker;
/* Private, zero-initialized storage. The lender serializes submissions and
 * keeps the selected worker runnable until cleanup completes. Successful
 * binding transfers the original pages and returns the binding here even
 * on failed entry. Use a strictly increasing map generation if reusing the
 * storage. Retry incomplete worker cleanup on that same worker. Once
 * the CPU and MM lease have drained, the allocator can destroy the
 * remaining binding after dropping the staging pin.
 */
struct bh_cpu_loan {
	struct fki_task_mm task;
	struct xnufusion_mm_binding *binding;
	struct fki_cpu *entry_cpu;
	struct kthread_worker *worker;
	u64 generation;
	/* Private receipt. Written only after the claimed HALT completed.
	 * The lender reads it after flush and both joins, never on timeout. */
	u64 halt_generation, halt_epoch, halt_sequence;
	bool clock_bound;
};

int bh_cpu_run_bound(struct kthread_worker *worker, unsigned int cpu,
		     struct bh_cpu_loan *state, struct fki_region *ram0,
		     const struct fki_first_start *start, u64 generation, u64 entry_kind);
int bh_cpu_close_bound(struct kthread_worker *worker, struct bh_cpu_loan *state,
		       u64 generation);
#endif
struct cpumask;
void bh_cpu_hosted(struct cpumask *mask);	/* the Linux CPUs hosted CPUs run on now */
void bh_cpu_exit(void);
/* the run-time watch (wedge_secs): how many CPUs it has reported wedged in the foreign world since the module loaded */
unsigned int bh_watch_reports(void);
/* and how often it held back a diagnostic NMI because the CPU was still on the host's boot IDT (once per stretch) */
unsigned int bh_watch_boot_idt_skips(void);
/* wedge_nmis: the diagnostic NMIs the watch sends a CPU it reports */
unsigned int bh_watch_nmis(void);
/* how many "an NMI found Linux CPU ..." lines (bh_cpu_report_nmi) the watch and the stop have printed */
unsigned int bh_cpu_nmi_reports(void);


#endif
