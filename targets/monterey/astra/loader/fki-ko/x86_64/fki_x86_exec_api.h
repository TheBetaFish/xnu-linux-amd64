/* SPDX-License-Identifier: MIT */
/*
 * fki.ko, x86_64: what a foreign-kernel loader (xnu.ko) uses besides Beringia's host interface (exec/include/beringia/
 * host.h, MIT): the Linux-context steps a host-call handler needs that host.h leaves to its caller (Beringia's
 * loader/hostcalls.c does them inline with Linux's own macros). Plain types only.
 */
#pragma once

/*
 * A host call runs with interrupts and preemption off (host.h). Around work that may sleep (file I/O, creating a
 * thread) the handler makes it ordinary kernel-thread context and back, as Beringia's block_io_enter/_leave.
 */
void fki_exec_sleepable_enter(void);
void fki_exec_sleepable_leave(void);
/*
 * A hardware vector the foreign kernel took, re-delivered to Linux (bh_reinject_irq) as from a preemptible kernel
 * thread, then the CPU offered to Linux when it wants it (Beringia loader/hostcalls.c ldr_forward). 0 or BH_ABORT
 * (the stop was asked for).
 */
long fki_exec_forward(int cpu, unsigned long vector);
/* The Linux CPU a foreign CPU's thread is bound to: want if it is online, or with want < 0 the highest online CPU
 * (Beringia: a Linux CPU of its own, nothing else on it). -1 when there is none. */
int fki_exec_linux_cpu(int want);
/*
 * This PC's SMBIOS system UUID (type 1; Linux's DMI_PRODUCT_UUID), the 16 bytes in its canonical text order: what
 * Apple's firmware gives XNU as /efi/platform/system-id, from which IOPlatformUUID is derived. 0, or -2 (-ENOENT)
 * when the firmware gives none or not in UUID form. Not invented: the machine's own identity, or nothing.
 */
int fki_platform_uuid(unsigned char out[16]);

/* First Monterey BSP handoff, synchronous. The request is immutable.
 * Offsets use the original first RAM allocation. grant_id echoes the
 * opaque handle issued at allocation. FKI verifies it independently and
 * owns the CPU epoch.
 * This API is separate from the Darwin/FKI wire protocols. */
struct fki_region;
struct fki_first_start {
	unsigned long long grant_id, grant_pa, grant_bytes;
	unsigned long long entry_offset, stack_begin, stack_end;
	unsigned long long args_offset, tables_begin, tables_end;
};
int fki_exec_first_start(int linux_cpu, struct fki_region *first,
			 const struct fki_first_start *start);

/* A native Monterey bootstrap may be inspected and staged. A direct entry
 * request is carried separately, so the original record and symbol retain
 * their size and cannot acquire direct-entry intent. */
#define FKI_FIRST_STAGE_ONLY 0U
#define FKI_FIRST_DIRECT_V1 1U

/* For built-in interval v2 keep start and the original first slot live
 * outside the loan. Give FKI exclusive access to the slot and its RAM.
 * A serialized stop may pass that same slot to fki_contig_free without
 * reading its fields. Inspect the slot only after release or after v2
 * has returned and concurrent stop is excluded. Never access RAM aliases
 * after handoff. Defer slot reuse until both calls and cleanup are done.
 *
 * PMAP and other resumable services complete inside the worker. They
 * produce no submission result. A DIRECT_V1 request returns zero only
 * after a successful normal end, a full drain and slot consumption.
 * Errors including cancellation and drain failure return negative errno.
 * Stop can lose to completion. The submission reports the outcome.
 *
 * A clear slot alone cannot certify a successful drain. Release any
 * remaining live slot with fki_contig_free at cleanup. FKI retains
 * ownership of allocator failures and must block reuse while retained.
 */
int fki_exec_first_start_v2(int linux_cpu, struct fki_region *first,
			    const struct fki_first_start *start, unsigned long long entry_kind);

#ifdef CONFIG_X86_FKI_INTERVAL
/* Scope around work that consumes the published Linux service objects.
 * A successful get has exactly one matching put after the last use.
 * Quiescing may stop a service while this scope holds its storage alive.
 */
int fki_exec_services_get(void);
void fki_exec_services_put(void);
#endif
