/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Linux-owned transition between a Linux kthread and a foreign CPL0
 * instruction stream on the same CPU (CONFIG_X86_FKI_INTERVAL_ENTRY).
 *
 * Ownership contract (see Documentation in the candidate, ARCH-ENTRY.md):
 *  - Linux keeps its TSS loaded (TR is never reloaded) and owns every
 *    descriptor table that is loaded while the foreign code runs: a foreign
 *    IDT, a foreign GDT, optional LDT and transition GDT, built by Linux in one
 *    Linux-allocated block. A separate Linux-root-only IDT covers the
 *    IST handoff. CR0.WP and CR4 are never written.
 *  - Every foreign IDT gate uses an IST stack inside that block, so the
 *    first instruction of every event handler runs on Linux-owned memory and
 *    finds this structure from its stack pointer, without GS.
 *  - External interrupts, NMIs, machine checks and a reserved software
 *    vector (the hostcall) end the foreign interval. Linux then services the
 *    event from its own kthread context through the same in-tree helpers
 *    that KVM uses after a VM exit (x86_entry_from_kvm, do_machine_check).
 *  - An NMI or machine check that lands inside the transition code itself is
 *    held and the interrupted transition resumes without IRET; an entry that
 *    has not reached the foreign instruction stream is abandoned instead.
 */
#ifndef _ASM_X86_FKI_SWITCH_H
#define _ASM_X86_FKI_SWITCH_H

#include <asm/page_types.h>

/* One naturally aligned block per interval CPU: anchor, tables, stacks. */
#define FKI_BLOCK_ORDER		4
#define FKI_BLOCK_SIZE		(PAGE_SIZE << FKI_BLOCK_ORDER)

/* Page indices inside the block. */
#define FKI_PG_ANCHOR		0
#define FKI_PG_IDT		1
#define FKI_PG_GDT		2	/* foreign GDT, then transition GDT at +2048 */
#define FKI_PG_ENTRY_STACK	3	/* 2 pages, ends at page 5 */
#define FKI_PG_EXIT_STACK	5	/* 2 pages: IRQ, hostcall, faults */
#define FKI_PG_NMI_STACK	7	/* 2 pages */
#define FKI_PG_MCE_STACK	9	/* 2 pages */
#define FKI_PG_DF_STACK		11	/* 2 pages */
#define FKI_PG_XSAVE		13	/* 3 pages: foreign xstate */
#define FKI_STACK_TOP(pg)	(((pg) + 2) * PAGE_SIZE)

#define FKI_TGDT_OFFSET		2048
/*
 * XNULINUX 2026-12-14 (CPL3 boundary). Two published roots in the tail of
 * the read-only GDT page, which every view maps: the kernel member, and the
 * user member of a CPL3 slice (0 otherwise). Written by Linux before each
 * slice. They let a gate leave the user member, which maps no anchor,
 * before its first anchor access.
 */
#define FKI_ROOTS_OFFSET	(PAGE_SIZE - 16)
#define FKI_A_KERNEL_ROOT	(FKI_PG_GDT * PAGE_SIZE + FKI_ROOTS_OFFSET)
#define FKI_A_USER_ROOT		(FKI_A_KERNEL_ROOT + 8)

/* IST slots (1-based in the gate) that the foreign IDT uses. */
#define FKI_IST_EXIT		6	/* free in Linux's TSS */
#define FKI_IST_NMI		2	/* Linux's NMI slot, repointed in foreign mode */
#define FKI_IST_DF		1
#define FKI_IST_MCE		4

/* Selectors valid in the transition GDT: both 64-bit DPL0 code. */
#define FKI_FOREIGN_CS		0x08
#define FKI_LINUX_CS		0x10	/* == __KERNEL_CS */

/* The reserved software vector a foreign CPU executes for a hostcall. */
#define FKI_HOSTCALL_VECTOR	0x80

/* Held asynchronous events. */
#define FKI_HELD_NMI		1
#define FKI_HELD_MCE		2

/* Recall state belongs to one committed slice. Only its landing is a receipt. */
#define FKI_RECALL_PREP		0
#define FKI_RECALL_ARMED	1
#define FKI_RECALL_CLOSED	2

/* Exit reasons returned by __fki_switch(). */
#define FKI_EXIT_EVENT		1	/* regs.vector says which */
#define FKI_EXIT_ABANDONED	2	/* entry vetoed or interrupted */

/* Anchor offsets (asm); checked against the C layout in fki_cpu.c. */
#define FKI_A_LINUX_RSP		0x000
#define FKI_A_LINUX_CR3		0x008
#define FKI_A_LINUX_GS		0x010
#define FKI_A_LINUX_KGS		0x018
#define FKI_A_LINUX_FS		0x020
#define FKI_A_FOREIGN_CR3	0x028
#define FKI_A_FOREIGN_GS	0x030
#define FKI_A_FOREIGN_KGS	0x038
#define FKI_A_FOREIGN_FS	0x040
#define FKI_A_TSS_IST		0x048
#define FKI_A_HELD		0x050
#define FKI_A_REASON		0x058
#define FKI_A_LINUX_GDT		0x060
#define FKI_A_LINUX_IDT		0x070
#define FKI_A_FOREIGN_GDT	0x080
#define FKI_A_FOREIGN_IDT	0x090
#define FKI_A_TRANS_GDT		0x0a0
#define FKI_A_SAVED_IST		0x0b0	/* 7 x u64 */
#define FKI_A_FOREIGN_IST	0x0e8	/* 7 x u64 */
#define FKI_A_LINUX_CALLEE	0x120	/* rbx rbp r12 r13 r14 r15 */
#define FKI_A_LINUX_SEL		0x150	/* ds es fs gs ss (u16 each, 16 bytes) */
#define FKI_A_FOREIGN_SEL	0x160	/* ds es fs gs (u16 each) */
#define FKI_A_ENTRIES		0x170
#define FKI_A_EXITS		0x178
#define FKI_A_HOLDS		0x180
#define FKI_A_LINUX_TSC_AUX	0x188
#define FKI_A_FOREIGN_TSC_AUX	0x190
#define FKI_A_FOREIGN_CR2	0x198
#define FKI_A_CR3_AT_EXIT	0x1a0
#define FKI_A_RECALL		0x1a8
#define FKI_A_LINUX_CR2		0x1b0
#define FKI_A_HANDOFF_IDT	0x1b8
#define FKI_A_INJECT_RIP	0x1c8	/* injected IRQ: foreign vector entry */
#define FKI_A_INJECT_RSP	0x1d0	/* its prepared frame, or 0 */
#define FKI_A_LINUX_LDTR	0x1d8
#define FKI_A_FOREIGN_LDTR	0x1da
#define FKI_A_SPEC_KERNEL	0x1e0	/* Linux SPEC_CTRL, restored on every exit */
#define FKI_A_SPEC_FOREIGN	0x1e8	/* IBRS_EXIT value, written before IRETQ */
#define FKI_A_REGS		0x200

/* struct fki_regs offsets: the exit stubs push this layout. */
#define FKI_R_R15	0x00
#define FKI_R_R14	0x08
#define FKI_R_R13	0x10
#define FKI_R_R12	0x18
#define FKI_R_RBP	0x20
#define FKI_R_RBX	0x28
#define FKI_R_R11	0x30
#define FKI_R_R10	0x38
#define FKI_R_R9	0x40
#define FKI_R_R8	0x48
#define FKI_R_RAX	0x50
#define FKI_R_RCX	0x58
#define FKI_R_RDX	0x60
#define FKI_R_RSI	0x68
#define FKI_R_RDI	0x70
#define FKI_R_VECTOR	0x78
#define FKI_R_ERROR	0x80
#define FKI_R_RIP	0x88
#define FKI_R_CS	0x90
#define FKI_R_RFLAGS	0x98
#define FKI_R_RSP	0xa0
#define FKI_R_SS	0xa8
#define FKI_R_SIZE	0xb0

#ifndef __ASSEMBLER__
#include <linux/types.h>
#include <asm/desc_defs.h>

struct fki_regs {
	u64 r15, r14, r13, r12, rbp, rbx, r11, r10, r9, r8;
	u64 rax, rcx, rdx, rsi, rdi;
	u64 vector, error;
	u64 rip, cs, rflags, rsp, ss;
};

/* 16-byte slot holding a struct desc_ptr. */
struct fki_dt {
	struct desc_ptr dp;
	u8 pad[16 - sizeof(struct desc_ptr)];
};

/* Linux64 foreign syscall state, followed by IA32 SYSENTER for Monterey. */
#define FKI_NR_SYSCALL_MSRS	4
#define FKI_NR_ENTRY_MSRS	(FKI_NR_SYSCALL_MSRS + 3)

struct fki_cpu {
	u64 linux_rsp, linux_cr3, linux_gs, linux_kgs, linux_fs;
	u64 foreign_cr3, foreign_gs, foreign_kgs, foreign_fs;
	u64 *tss_ist;			/* this CPU's cpu_tss_rw.x86_tss.ist */
	u64 held, reason;
	struct fki_dt linux_gdt, linux_idt, foreign_gdt, foreign_idt, trans_gdt;
	u64 saved_ist[7], foreign_ist[7];
	u64 linux_callee[6];
	u16 linux_sel[8], foreign_sel[8];
	u64 entries, exits, holds;
	u64 linux_tsc_aux, foreign_tsc_aux;	/* swapped inside the commit region */
	u64 foreign_cr2;		/* foreign fault address, owned by Linux across exits */
	u64 cr3_at_exit;		/* must still be the published root */
	u64 recall, linux_cr2;
	struct fki_dt handoff_idt;
	u64 inject_rip;			/* set by the worker, checked in the view */
	u64 inject_rsp;			/* set only by fki_interval_run before commit */
	/* Survive the data selector resets on both sides of a user slice. */
	u16 linux_ldtr, foreign_ldtr;
	u8 pad0[FKI_A_SPEC_KERNEL - FKI_A_FOREIGN_LDTR - sizeof(u16)];
	/* Used only with X86_FEATURE_KERNEL_IBRS, set before every slice. */
	u64 spec_ctrl_kernel, spec_ctrl_foreign;
	u8 pad[FKI_A_REGS - FKI_A_SPEC_FOREIGN - sizeof(u64)];
	struct fki_regs regs;		/* foreign state, loaded on entry, saved on exit */
	/* C-only fields follow the asm-visible part. */
#if defined(CONFIG_X86_FKI_XROOT_SELFTEST) || defined(CONFIG_X86_FKI_ENTRY_SELFTEST)
	u64 test_posted_seq;
#endif
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	u64 test_return_cr3;	/* before dispatching held Linux events */
#endif
	unsigned int cpu;
	u64 xcr0;
	bool monterey_sysenter;
	bool inject_delivered;	/* last landing consumed a prepared frame */
	u64 foreign_msr[FKI_NR_ENTRY_MSRS], linux_msr[FKI_NR_ENTRY_MSRS];
	/* Immutable for the lifetime of a bound BSP worker. */
	u64 irq_loan_pa, irq_loan_bytes, irq_args_pa, irq_stack_min;
	u64 irq_cpu_data, irq_vector_entry;
	u64 pf_entry, gp_entry, bp_entry, ud_entry;
	u64 page_receipt, high_receipt;
	/* Allocator events are serviced only by the landed, bound owner.
	 * The array is indexed from irq_loan_pa and dies after MM close. */
	u8 *owned;
	u64 owned_generation, dynamic_start;
	bool handler_pending;
	/*
	 * XNULINUX 2026-12-12 (user pair). foreign_cr3 is always the root
	 * the next entry loads: kernel_cr3 for CPL0, user_cr3 for CPL3.
	 * Both are fki_view_cr3() of the published pair and are changed only
	 * under interval_lock. user_mode is the privilege of c->regs.
	 */
	u64 kernel_cr3, user_cr3;
	bool user_mode;
	bool user_injected;	/* last commit delivered an IRQ through the user ABI */
	/* Set by a CPL3 delivery, cleared once a landing is on the kernel stack. */
	bool user_window;
	u64 user_kstack_base;
	const struct fki_xnu_user_abi *user_abi;	/* NULL: no CPL3 path */
};

/*
 * XNU user-mode ABI of the selected kernel. Every value is generated from
 * the selected Mach-O symbol table and objects/811/config/assym.s, never
 * typed by hand and never taken from foreign registers. A missing value
 * leaves user_abi NULL and every CPL3 transition refused.
 */
struct fki_xnu_user_abi {
	u64 ks_dispatch_user;	/* _ks_dispatch_user, unslid + grant alias */
	u64 ks_dispatch_end;	/* next global symbol after it */
	u32 cpu_uber_isf;	/* CPU_UBER_ISF */
	u32 cpu_kernel_stack;	/* CPU_KERNEL_STACK */
	u32 isf64_size;		/* ISF64_SIZE (8 words) */
	u32 r64_size;		/* sizeof(x86_saved_state_t) */
	u32 ss_flavor;		/* SS_FLAVOR */
	u32 ss_64;		/* SS_64 */
	/* R64_* and SS_FLAVOR are relative to x86_saved_state_t, as in idt64.s. */
	u32 r64_gpr[15];	/* r15 r14 r13 r12 rbp rbx r11 r10 r9 r8 rax rcx rdx rsi rdi */
	u32 r64_trapno, r64_err, r64_rip, r64_cs, r64_rflags, r64_rsp, r64_ss;
	u16 user64_cs, user_ds;	/* USER64_CS, USER_DS (RPL 3) */
	u8 hndl_alltraps, hndl_allintrs, hndl_syscall, t_syscall;
	u16 syscall_cs, cpu_active_thread, cpu_active_stack, th_iss, th_stack;
	u16 cpu_task_map, cpu_has_ldt, task64;
};

/* Foreign descriptor layout supplied by the provider (XNU's selectors). */
struct fki_foreign_layout {
	u64 gdt[16];		/* entry 1 (0x08) must be 64-bit DPL0 code */
	unsigned int nr_gdt;
	/* Optional fixed system LDT. Its descriptor follows the code/data slots. */
	unsigned int nr_ldt;
	const u64 *ldt;
};

/* Block lifetime, on the owner kthread. */
struct fki_cpu *fki_cpu_alloc(unsigned int cpu, const struct fki_foreign_layout *layout);
void fki_cpu_free(struct fki_cpu *c);
/*
 * Linux-owned execution root (struct fki_view). Every paging-structure page
 * a CPU walks while the root is loaded is an ordinary Linux page allocated
 * here; none lies in loaned memory and none is mapped into the root itself.
 * Lifecycle: BUILT -> PUBLISHED (interval slot, under interval_lock) ->
 * UNPUBLISHED (slot detached after an acknowledged landing) -> freed only
 * after every CPU that loaded it acknowledged a full TLB flush.
 */
struct completion;
struct fki_interval;
struct fki_view;
struct xnufusion_mm_loan;
struct xnufusion_mm_lease;
struct mm_struct;

struct fki_view *fki_view_alloc(void);
/* -EBUSY while published; otherwise retires (acknowledged flush) and frees. */
int fki_view_free(struct fki_view *v);
int fki_view_map(struct fki_view *v, unsigned long va, unsigned long pfn,
		 unsigned long nr, pgprot_t prot);
int fki_view_map_kernel(struct fki_view *v, unsigned long va, unsigned long size,
			pgprot_t prot);
unsigned long fki_view_cr3(const struct fki_view *v);
int fki_cpu_map_into(struct fki_cpu *c, struct fki_view *view);
/* The CPL3 member of a task pair: as fki_cpu_map_into, without the anchor. */
int fki_cpu_map_user_into(struct fki_cpu *c, struct fki_view *view);
/* Under interval_lock before commit only (fki_interval_run). */
unsigned long fki_view_prepare_irq_frame(const struct fki_view *v,
					 const struct fki_cpu *c);

/* Relocate the loader image or copy the reachable tables of the landed
 * Monterey kernel. Limit actual table pages even for a sparse pmap. */
#define FKI_VIEW_IMPORT_MAX (7 + 4 * 512)
struct fki_view_seal {
	unsigned long start, end;	/* half-open physical byte range */
	unsigned long physmap_start;	/* VA of the first sealed byte */
};

#define FKI_VM_ALLOCATED 1
#define FKI_VM_HIGH_TABLE 2
struct fki_view_import {
	const u8 *owned; /* aligned with table_pa, including the Idle prefix */
	const void *image;		/* Linux-private validated bytes */
	const struct xnufusion_mm_loan *loan; /* exclusive alternative to image */
	struct fki_view_seal seal;
	bool kernel_sync;		/* only after the initial Idle commit */
	bool user_half;			/* task pair validation, never single-root admission */
	bool user_root;			/* root_index is the separate user PML4 of the pair */
	u8 *levels;			/* optional caller buffer shared by one pair */
	unsigned long user_index, idle_index, first_dynamic; /* in the same table window */
	unsigned long nr_pages;		/* permitted table address span */
	unsigned long root_index;	/* zero for the loader, interior for IdlePML4 */
	const struct fki_view *first_view; /* effective identity rights of the bound loan */
	unsigned long table_pa;		/* physical address the image was serialized at */
	unsigned long leaf_pa, leaf_bytes;	/* the only memory leaves may map */
};
int fki_view_import(struct fki_view *v, const struct fki_view_import *in);

int fki_view_check_seal(const struct fki_view *first, const struct fki_view *prev,
			const struct fki_view *next, bool sealing);
int fki_view_check_resume(const struct fki_view *first, const struct fki_view *next,
			  const struct fki_cpu *cpu, unsigned long args_pa);

/* Interval publication. Only fki_interval.c changes the published state. */
int fki_interval_publish_view(struct fki_interval *i, u64 epoch,
			      const struct xnufusion_mm_lease *lease, struct mm_struct *mm,
			      struct fki_view *view, struct fki_cpu *c,
			      struct completion *withdrawn);
/* ufirst/unext: the current and next CPL3 view of the pair, or NULL for Idle.
 * Both members are published, flushed and withdrawn together. */
int fki_interval_replace_view(struct fki_interval *handle, u64 epoch, u64 sequence,
			      const struct xnufusion_mm_lease *lease, struct mm_struct *mm,
			      struct fki_view *first, struct fki_view *next,
			      struct fki_view *ufirst, struct fki_view *unext,
			      struct fki_cpu *cpu);
/* Cross-check the table/data roles of the two imports of one pair. */
void fki_view_set_roles(struct fki_view *v, u8 *roles, unsigned long start, unsigned long nr);
bool fki_view_role_busy(const struct fki_view *v, unsigned long pa);
int fki_interval_page(struct fki_interval *handle, u64 epoch, u64 generation,
		      u64 sequence, struct fki_cpu *c);
int fki_interval_watch_entry(struct fki_interval *handle, unsigned int cpu,
			     u64 *epoch, u64 *sequence, bool expire);
int fki_view_pair_levels(const u8 *kernel, const u8 *user, unsigned long nr_pages);
/* XNUURET1: load the user frame from the thread's saved state (CPL0 VA in
 * the kernel member) and arm a CPL3 entry into the user member. */
int fki_interval_user_return(struct fki_interval *handle, u64 epoch, u64 sequence,
			     struct fki_cpu *c, unsigned long state_va);
/* Under interval_lock only. */
int fki_cpu_user_load(struct fki_cpu *c, const struct fki_view *kview,
		      unsigned long state_va);
/* First-failure snapshot for the bound Monterey image, owned by interval_run. */
struct fki_debugger_snapshot {
	bool matched, state_ok, stack_ok;
	u32 op, depth, count;
	unsigned long message, format, args, data, caller, immediate, frame_caller;
	unsigned long values[6];
};
void fki_cpu_debugger_snapshot(const struct fki_cpu *c, const struct fki_view *v,
			       struct fki_debugger_snapshot *s);
int fki_cpu_kernel_deliver(struct fki_cpu *c, const struct fki_view *v);
int fki_cpu_user_deliver(struct fki_cpu *c, const struct fki_view *kview,
			 unsigned int trapno, u64 error, bool intr, bool syscall);
bool fki_cpu_user_entry_safe(void);
/* Private to fki_interval.c and fki_cpu.c. */
void fki_view_mark_published(struct fki_view *v, bool published);
/* True only for the last outstanding CPU, after its local invalidation. */
bool fki_view_land(struct fki_view *v);
bool fki_view_service_pages(const struct fki_view *v, unsigned long first, size_t bytes);
bool fki_view_drained(const struct fki_view *v);
void fki_view_note_cpu(struct fki_view *v, unsigned int cpu);
bool fki_view_published(const struct fki_view *v);

/* Owner of a foreign #PF at landing. */
enum fki_fault_owner {
	FKI_FAULT_NONE,
	FKI_FAULT_FOREIGN,	/* CR2/error/frame belong to the foreign kernel */
	FKI_FAULT_LINUX,	/* inside Linux-reserved transition mappings: a Linux bug */
};
enum fki_fault_owner fki_cpu_fault_owner(const struct fki_cpu *c);

#ifdef CONFIG_X86_FKI_XROOT_SELFTEST
unsigned int fki_view_test_acks(void);
void fki_test_fail_map_once(struct fki_cpu *c);
void fki_view_test_note_active_revoke(struct fki_view *v);
bool fki_view_test_recalled_in_entry(const struct fki_view *v);
#endif
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
int fki_interval_claim_selftest(struct fki_interval *i, u64 epoch, struct fki_cpu *c,
				struct fki_view *view);
#endif /* CONFIG_X86_FKI_ENTRY_SELFTEST */

/* Transition, IRQs off, preemption off, on c->cpu. */
u64 __fki_switch(struct fki_cpu *c);
extern const char __fki_text_start[], __fki_text_end[];

/* Slice results (fki_cpu_slice) and fki_interval_run() return values. */
#define FKI_SLICE_ASYNC		0	/* Linux serviced an event; resumable */
#define FKI_SLICE_HOSTCALL	1	/* regs hold a hostcall request */
#define FKI_SLICE_FAULT		2	/* the foreign interval cannot continue */
#define FKI_SLICE_KERNEL	4	/* selected synchronous XNU exceptions */
#define FKI_SLICE_SYSCALL	5	/* Linux IST captured a 64-bit SYSCALL */
#define FKI_SLICE_USER		3	/* CPL3 exception for the foreign kernel (internal) */

bool fki_cpu_host_supported(void);
/* Private built-in service admission, also checked at every BSP slice. */
bool fki_interval_provider_ready(void);
bool fki_nmi_recall_admissible(void);
int fki_cpu_xstate_init(struct fki_cpu *c);
bool fki_cpu_xstate_ready(const struct fki_cpu *c);
/* On the reserved worker CPU, before binding/running a Monterey BSP. */
int fki_cpu_prepare_monterey_sysenter(struct fki_cpu *c);
int fki_cpu_slice(struct fki_cpu *c);

/*
 * Run one slice of a committed interval on its owner kthread and CPU:
 * enter, return after one exit. 0: an asynchronous event was serviced and
 * the interval may be entered again; FKI_SLICE_HOSTCALL: c->regs holds a
 * request and the interval is SERVICE_READY; -ECANCELED: revoked, returned;
 * other negative: refused or terminal (the interval is RETURNED).
 */
struct fki_interval;
int fki_interval_run(struct fki_interval *handle, u64 generation,
		     struct fki_cpu *c, u64 *sequence);
#endif /* !__ASSEMBLER__ */

#endif
