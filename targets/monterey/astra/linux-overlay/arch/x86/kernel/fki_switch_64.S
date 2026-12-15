/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Linux-owned transition to and from a foreign CPL0 instruction stream
 * (CONFIG_X86_FKI_INTERVAL_ENTRY). See asm/fki_switch.h for the contract.
 *
 * Everything between __fki_text_start and __fki_text_end is mapped into the
 * foreign root and runs on either root. It occupies whole pages, so mapping
 * it maps no other kernel code. It never calls out, never uses GS and never
 * writes CR0 or CR4. Order of the switch, so that an NMI or #MC can be
 * delivered at every instruction:
 *
 *   enter: save Linux state -> entry stack -> transition GDT -> handoff IDT
 *          -> repoint IST slots -> foreign IDT -> arm recall -> CS 0x08 -> foreign
 *          CR3 -> foreign GDT -> foreign LDTR -> foreign selectors and bases -> IRETQ
 *   exit:  any foreign IDT gate (IST stack in the block) -> save foreign
 *          state -> transition GDT -> Linux CR3 -> CS 0x10 -> Linux
 *          handoff IDT -> Linux GDT/LDTR -> selectors and bases -> Linux IST slots -> Linux IDT
 *          -> kthread stack -> return to the C caller
 *
 * An NMI or #MC whose interrupted RIP lies in this text is held in the
 * anchor and the interrupted code resumes with LRETQ, which keeps NMIs
 * blocked; if it interrupted the committed part of an entry, the entry is
 * abandoned instead. The C caller delivers held events to Linux.
 */
#include <linux/linkage.h>
#include <linux/objtool.h>
#include <asm/unwind_hints.h>
#include <asm/nospec-branch.h>
#include <asm/msr-index.h>
#include <asm/ibt.h>
#include <asm/fki_switch.h>

.macro RDMSR_TO msr, off
	movl	$\msr, %ecx
	rdmsr
	shlq	$32, %rdx
	orq	%rdx, %rax
	movq	%rax, \off(%rbx)
.endm

.macro WRMSR_FROM msr, off
	movl	$\msr, %ecx
	movq	\off(%rbx), %rax
	movq	%rax, %rdx
	shrq	$32, %rdx
	wrmsr
.endm

.macro SAVE_IST
	movq	FKI_A_TSS_IST(%rbx), %rdx
	.irp i, 0, 1, 2, 3, 4, 5, 6
	movq	\i*8(%rdx), %rax
	movq	%rax, FKI_A_SAVED_IST+\i*8(%rbx)
	.endr
.endm

.macro LOAD_IST off
	movq	FKI_A_TSS_IST(%rbx), %rdx
	.irp i, 0, 1, 2, 3, 4, 5, 6
	movq	\off+\i*8(%rbx), %rax
	movq	%rax, \i*8(%rdx)
	.endr
.endm

	.pushsection .noinstr.text, "ax"
	.balign	PAGE_SIZE
SYM_CODE_START_NOALIGN(__fki_text_start)
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	ud2

/*
 * u64 __fki_switch(struct fki_cpu *c): IRQs off, preemption off, on c->cpu,
 * c->regs holding the foreign state to enter. Returns FKI_EXIT_* with the
 * foreign state saved back into c->regs.
 */
SYM_CODE_START(__fki_switch)
	UNWIND_HINT_FUNC
	ANNOTATE_NOENDBR	/* direct call from fki_switch_irqoff() only */
	movq	%rbx, FKI_A_LINUX_CALLEE+0(%rdi)
	movq	%rbp, FKI_A_LINUX_CALLEE+8(%rdi)
	movq	%r12, FKI_A_LINUX_CALLEE+16(%rdi)
	movq	%r13, FKI_A_LINUX_CALLEE+24(%rdi)
	movq	%r14, FKI_A_LINUX_CALLEE+32(%rdi)
	movq	%r15, FKI_A_LINUX_CALLEE+40(%rdi)
	movq	%rsp, FKI_A_LINUX_RSP(%rdi)
	movq	%rdi, %rbx
	movq	$0, FKI_A_REASON(%rbx)

	movq	%cr2, %rax
	movq	%rax, FKI_A_LINUX_CR2(%rbx)
	movq	%cr3, %rax
	movq	%rax, FKI_A_LINUX_CR3(%rbx)
	sgdt	FKI_A_LINUX_GDT(%rbx)
	sldt	FKI_A_LINUX_LDTR(%rbx)
	sidt	FKI_A_LINUX_IDT(%rbx)
	movw	%ds, FKI_A_LINUX_SEL+0(%rbx)
	movw	%es, FKI_A_LINUX_SEL+2(%rbx)
	movw	%fs, FKI_A_LINUX_SEL+4(%rbx)
	movw	%gs, FKI_A_LINUX_SEL+6(%rbx)
	movw	%ss, FKI_A_LINUX_SEL+8(%rbx)
	RDMSR_TO MSR_FS_BASE, FKI_A_LINUX_FS
	RDMSR_TO MSR_GS_BASE, FKI_A_LINUX_GS
	RDMSR_TO MSR_KERNEL_GS_BASE, FKI_A_LINUX_KGS
	RDMSR_TO MSR_TSC_AUX, FKI_A_LINUX_TSC_AUX

	/* Leave the kthread stack: it is not mapped in the foreign root. */
	UNWIND_HINT_UNDEFINED
	leaq	FKI_STACK_TOP(FKI_PG_ENTRY_STACK)(%rbx), %rsp
	pushq	FKI_A_REGS+FKI_R_SS(%rbx)
	pushq	FKI_A_REGS+FKI_R_RSP(%rbx)
	pushq	FKI_A_REGS+FKI_R_RFLAGS(%rbx)
	pushq	FKI_A_REGS+FKI_R_CS(%rbx)
	pushq	FKI_A_REGS+FKI_R_RIP(%rbx)
	/*
	 * Injected IRQ: fki_interval_run already wrote the interrupt frame on
	 * the foreign stack through the published view (Linux root, before
	 * commit). Here only this Linux-owned IRET frame is redirected to the
	 * vector entry, as the gate would: new RSP, IF TF NT RF clear.
	 */
	movq	FKI_A_INJECT_RSP(%rbx), %rcx
	testq	%rcx, %rcx
	jz	.Lfki_inject_done
	movq	FKI_A_INJECT_RIP(%rbx), %rax
	movq	%rax, 0(%rsp)
	movq	%rcx, 24(%rsp)
	andq	$~0x14300, 16(%rsp)	/* RF NT IF TF */
.Lfki_inject_done:

	SAVE_IST
	lgdt	FKI_A_TRANS_GDT(%rbx)
	lidt	FKI_A_HANDOFF_IDT(%rbx)
	LOAD_IST FKI_A_FOREIGN_IST
SYM_INNER_LABEL(__fki_enter_commit, SYM_L_GLOBAL)
	ANNOTATE_NOENDBR
	lidt	FKI_A_FOREIGN_IDT(%rbx)
	cmpq	$0, FKI_A_HELD(%rbx)
	jne	.Lfki_abandon_with_anchor
	/* A remote revoke can cancel PREP or post after ARMED, never both. */
	xorl	%eax, %eax		/* FKI_RECALL_PREP */
	movl	$FKI_RECALL_ARMED, %edx
	lock cmpxchgq %rdx, FKI_A_RECALL(%rbx)
	jne	.Lfki_abandon_with_anchor
	pushq	$FKI_FOREIGN_CS
	leaq	.Lfki_enter_cs(%rip), %rax
	pushq	%rax
	lretq
.Lfki_enter_cs:
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	xorl	%eax, %eax
	movl	%eax, %ss
	/* The kernel member maps the anchor. For CPL3 the user member is
	 * loaded only at the end of the tail below. */
	movq	FKI_A_KERNEL_ROOT(%rbx), %rax
	movq	%rax, %cr3
	/* The foreign fault address is restored only inside the commit region. */
	movq	FKI_A_FOREIGN_CR2(%rbx), %rax
	movq	%rax, %cr2
	lgdt	FKI_A_FOREIGN_GDT(%rbx)
	/* Initially null. Restore before any selector that could use the LDT. */
	lldt	FKI_A_FOREIGN_LDTR(%rbx)
	movw	FKI_A_FOREIGN_SEL+0(%rbx), %ds
	movw	FKI_A_FOREIGN_SEL+2(%rbx), %es
	movw	FKI_A_FOREIGN_SEL+4(%rbx), %fs
	movw	FKI_A_FOREIGN_SEL+6(%rbx), %gs
	WRMSR_FROM MSR_FS_BASE, FKI_A_FOREIGN_FS
	WRMSR_FROM MSR_GS_BASE, FKI_A_FOREIGN_GS
	WRMSR_FROM MSR_KERNEL_GS_BASE, FKI_A_FOREIGN_KGS
	WRMSR_FROM MSR_TSC_AUX, FKI_A_FOREIGN_TSC_AUX
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	incq	FKI_A_ENTRIES(%rbx)
#endif
	/* IBRS_EXIT: the entry has executed its last LRETQ above. */
	ALTERNATIVE "jmp .Lfki_spec_foreign", "", X86_FEATURE_KERNEL_IBRS
	movl	$MSR_IA32_SPEC_CTRL, %ecx
	movl	FKI_A_SPEC_FOREIGN(%rbx), %eax
	movl	FKI_A_SPEC_FOREIGN+4(%rbx), %edx
	wrmsr
.Lfki_spec_foreign:
	movq	FKI_A_REGS+FKI_R_R15(%rbx), %r15
	movq	FKI_A_REGS+FKI_R_R14(%rbx), %r14
	movq	FKI_A_REGS+FKI_R_R13(%rbx), %r13
	movq	FKI_A_REGS+FKI_R_R12(%rbx), %r12
	movq	FKI_A_REGS+FKI_R_RBP(%rbx), %rbp
	movq	FKI_A_REGS+FKI_R_R11(%rbx), %r11
	movq	FKI_A_REGS+FKI_R_R10(%rbx), %r10
	movq	FKI_A_REGS+FKI_R_R9(%rbx), %r9
	movq	FKI_A_REGS+FKI_R_R8(%rbx), %r8
	movq	FKI_A_REGS+FKI_R_RCX(%rbx), %rcx
	movq	FKI_A_REGS+FKI_R_RDX(%rbx), %rdx
	movq	FKI_A_REGS+FKI_R_RSI(%rbx), %rsi
	movq	FKI_A_REGS+FKI_R_RDI(%rbx), %rdi
	/* Root and RAX travel on the entry stack, which both members map. */
	pushq	FKI_A_FOREIGN_CR3(%rbx)
	pushq	FKI_A_REGS+FKI_R_RAX(%rbx)
	movq	FKI_A_REGS+FKI_R_RBX(%rbx), %rbx
	movq	%cr3, %rax
	cmpq	8(%rsp), %rax
	je	.Lfki_root_loaded
	movq	8(%rsp), %rax
	movq	%rax, %cr3		/* CPL3: from here no anchor is mapped */
.Lfki_root_loaded:
	popq	%rax
	leaq	8(%rsp), %rsp
	/* As Linux's exit to user: VERW on a mapped operand, the IRET SS. */
	testb	$3, 8(%rsp)
	jz	.Lfki_iret
	ALTERNATIVE "", "verw 32(%rsp)", X86_FEATURE_CLEAR_CPU_BUF
.Lfki_iret:
	iretq
SYM_INNER_LABEL(__fki_enter_commit_end, SYM_L_GLOBAL)
SYM_CODE_END(__fki_switch)

/* An NMI or #MC held during the committed part of an entry lands here. */
SYM_CODE_START_LOCAL(fki_enter_abandon)
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	movq	%rsp, %rbx
	andq	$~(FKI_BLOCK_SIZE - 1), %rbx
.Lfki_abandon_with_anchor:
	movq	$FKI_EXIT_ABANDONED, FKI_A_REASON(%rbx)
	cld
	jmp	fki_return_to_linux
SYM_CODE_END(fki_enter_abandon)

/* %rbx: anchor. Restores Linux completely from the anchor, from any point. */
SYM_CODE_START_LOCAL(fki_return_to_linux)
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	movq	$FKI_RECALL_CLOSED, FKI_A_RECALL(%rbx)
	/* IBRS_ENTER before any return-type instruction, LRETQ included.
	 * The value was saved in the anchor, so no GS is needed. */
	ALTERNATIVE "jmp .Lfki_spec_kernel", "", X86_FEATURE_KERNEL_IBRS
	movl	$MSR_IA32_SPEC_CTRL, %ecx
	movl	FKI_A_SPEC_KERNEL(%rbx), %eax
	movl	FKI_A_SPEC_KERNEL+4(%rbx), %edx
	wrmsr
.Lfki_spec_kernel:
	lgdt	FKI_A_TRANS_GDT(%rbx)
	movq	FKI_A_LINUX_CR3(%rbx), %rax
	movq	%rax, %cr3
	/* Linux CR3 and a mapped stack: untrain and clear BHB before the
	 * LRETQ, as the user entry path does. Call depth needs GS: below.
	 * The helpers are Linux text; fki_event holds an NMI or #MC in them
	 * by the Linux root, as anywhere else in the transition. */
	__UNTRAIN_RET X86_FEATURE_ENTRY_IBPB, ""
	CLEAR_BRANCH_HISTORY
	pushq	$FKI_LINUX_CS
	leaq	.Lfki_linux_cs(%rip), %rax
	pushq	%rax
	lretq
.Lfki_linux_cs:
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	/* Linux CS and CR3 are live. Switch the gates to CS 0x10 before
	 * dropping 0x08. Restore LDTR from the real Linux GDT even on
	 * abandoned entry, before reloading any Linux data selector. */
	lidt	FKI_A_HANDOFF_IDT(%rbx)
	lgdt	FKI_A_LINUX_GDT(%rbx)
	lldt	FKI_A_LINUX_LDTR(%rbx)
	movw	FKI_A_LINUX_SEL+0(%rbx), %ds
	movw	FKI_A_LINUX_SEL+2(%rbx), %es
	movw	FKI_A_LINUX_SEL+4(%rbx), %fs
	movw	FKI_A_LINUX_SEL+6(%rbx), %gs
	WRMSR_FROM MSR_FS_BASE, FKI_A_LINUX_FS
	WRMSR_FROM MSR_GS_BASE, FKI_A_LINUX_GS
	WRMSR_FROM MSR_KERNEL_GS_BASE, FKI_A_LINUX_KGS
	WRMSR_FROM MSR_TSC_AUX, FKI_A_LINUX_TSC_AUX
	ALTERNATIVE "", __stringify(RESET_CALL_DEPTH), X86_FEATURE_CALL_DEPTH
	movq	FKI_A_LINUX_CR2(%rbx), %rax
	movq	%rax, %cr2
	LOAD_IST FKI_A_SAVED_IST
	lidt	FKI_A_LINUX_IDT(%rbx)
	movw	FKI_A_LINUX_SEL+8(%rbx), %ss

	movq	FKI_A_LINUX_RSP(%rbx), %rsp
	pushq	$2			/* IF, DF, AC clear: Linux's state here */
	popfq
	movq	FKI_A_REASON(%rbx), %rax
	movq	FKI_A_LINUX_CALLEE+8(%rbx), %rbp
	movq	FKI_A_LINUX_CALLEE+16(%rbx), %r12
	movq	FKI_A_LINUX_CALLEE+24(%rbx), %r13
	movq	FKI_A_LINUX_CALLEE+32(%rbx), %r14
	movq	FKI_A_LINUX_CALLEE+40(%rbx), %r15
	movq	FKI_A_LINUX_CALLEE+0(%rbx), %rbx
	/* Linux CR3, GS and the kthread stack are live. Use the kernel's
	 * selected return path here. No thunk is mapped by the foreign root.
	 */
	RET
SYM_CODE_END(fki_return_to_linux)

/*
 * LSTAR for a CPL3 slice only. RSP is still the user value. Do not
 * push or touch memory here. INT3 uses the existing foreign IST gate
 * to capture all registers, including RCX, R11 and the original RSP.
 * Only a supervisor frame at this exact return PC is a syscall.
 */
SYM_CODE_START(__fki_user_syscall)
	UNWIND_HINT_UNDEFINED
	ENDBR
	int3
SYM_INNER_LABEL(__fki_user_syscall_after, SYM_L_GLOBAL)
	ANNOTATE_NOENDBR
	ud2
SYM_CODE_END(__fki_user_syscall)

/*
 * Both IDTs use these gates with IF clear. Foreign gates use CS 0x08
 * and a block IST stack. Handoff gates use CS 0x10 with RBX as the
 * anchor, regardless of which IST stack was active at the time.
 */
SYM_CODE_START_LOCAL(fki_event)
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	pushq	%rdi
	pushq	%rsi
	pushq	%rdx
	pushq	%rcx
	pushq	%rax
	pushq	%r8
	pushq	%r9
	pushq	%r10
	pushq	%r11
	pushq	%rbx
	pushq	%rbp
	pushq	%r12
	pushq	%r13
	pushq	%r14
	pushq	%r15
	cld
	movw	%cs, %ax
	cmpw	$FKI_LINUX_CS, %ax
	je	.Lfki_have_anchor
	movq	%rsp, %rbx
	andq	$~(FKI_BLOCK_SIZE - 1), %rbx
.Lfki_have_anchor:
	/* The observed root, before anything changes it, stays in R12 for
	 * CR3_AT_EXIT and for a resume. The user member maps no anchor:
	 * leave it for the published kernel member first. */
	movq	%cr3, %r12
	cmpq	FKI_A_USER_ROOT(%rbx), %r12
	jne	.Lfki_root_kernel
	movq	FKI_A_KERNEL_ROOT(%rbx), %rax
	movq	%rax, %cr3
.Lfki_root_kernel:
	/* An NMI or MCE between SYSCALL and INT3 still has an untrusted
	 * RSP. It must land via the IST, never via the LRET resume path.
	 * User addresses are never eligible transition continuations. */
	testb	$3, FKI_R_CS(%rsp)
	jnz	.Lfki_foreign
	movq	FKI_R_RIP(%rsp), %rax
	leaq	__fki_user_syscall(%rip), %rcx
	cmpq	%rcx, %rax
	jb	.Lcheck_transition
	leaq	__fki_user_syscall_after(%rip), %rcx
	cmpq	%rcx, %rax
	jbe	.Lfki_foreign
.Lcheck_transition:
	/* Did it interrupt the transition itself? That is __fki_text, and
	 * any code on the Linux root: the exit calls Linux's untrain and BHB
	 * helpers there before its LRETQ. Foreign code never runs on it. */
	movq	FKI_R_RIP(%rsp), %rax
	cmpq	FKI_A_LINUX_CR3(%rbx), %r12
	je	.Lfki_transition
	leaq	__fki_text_start(%rip), %rcx
	cmpq	%rcx, %rax
	jb	.Lfki_foreign
	leaq	__fki_text_end(%rip), %rcx
	cmpq	%rcx, %rax
	jae	.Lfki_foreign
.Lfki_transition:
	movq	FKI_R_VECTOR(%rsp), %rcx
	andl	$0xff, %ecx
	cmpl	$2, %ecx
	je	.Lfki_hold_nmi
	cmpl	$18, %ecx
	je	.Lfki_hold_mce
	/* Anything else inside the transition is a bug: report it as an exit. */
	jmp	.Lfki_foreign

.Lfki_hold_nmi:
	orq	$FKI_HELD_NMI, FKI_A_HELD(%rbx)
	jmp	.Lfki_hold
.Lfki_hold_mce:
	orq	$FKI_HELD_MCE, FKI_A_HELD(%rbx)
.Lfki_hold:
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	incq	FKI_A_HOLDS(%rbx)
#endif
	leaq	__fki_enter_commit(%rip), %rcx
	cmpq	%rcx, %rax
	jb	.Lfki_resume_root
	leaq	__fki_enter_commit_end(%rip), %rcx
	cmpq	%rcx, %rax
	jae	.Lfki_resume_root
	leaq	fki_enter_abandon(%rip), %rcx
	movq	%rcx, FKI_R_RIP(%rsp)
	jmp	.Lfki_resume
.Lfki_resume_root:
	/* Resumed code continues on the root it was interrupted on. */
	movq	%cr3, %rax
	cmpq	%rax, %r12
	je	.Lfki_resume
	movq	%r12, %cr3
.Lfki_resume:
	popq	%r15
	popq	%r14
	popq	%r13
	popq	%r12
	popq	%rbp
	popq	%rbx
	popq	%r11
	popq	%r10
	popq	%r9
	popq	%r8
	popq	%rax
	popq	%rcx
	popq	%rdx
	popq	%rsi
	popq	%rdi
	addq	$16, %rsp		/* vector, error code */
	/* (%rsp): rip cs rflags rsp ss. Return with LRETQ: NMIs stay blocked. */
	pushq	%rax
	pushq	%rcx
	movq	16+24(%rsp), %rax	/* interrupted RSP */
	movq	16+16(%rsp), %rcx	/* RFLAGS */
	movq	%rcx, -24(%rax)
	movq	16+0(%rsp), %rcx	/* RIP */
	movq	%rcx, -16(%rax)
	movq	16+8(%rsp), %rcx	/* CS */
	movq	%rcx, -8(%rax)
	/* Switch directly to the live return frame. A nested event can
	 * write below the interrupted RSP, so don't expose it below RSP.
	 */
	leaq	-24(%rax), %rax
	movq	%rax, 16+24(%rsp)
	popq	%rcx
	popq	%rax
	movq	24(%rsp), %rsp
	popfq
	lretq

.Lfki_foreign:
	/* First, before anything else can fault: Linux owns CR2 from here. */
	movq	%cr2, %rax
	movq	%rax, FKI_A_FOREIGN_CR2(%rbx)
	movq	%r12, FKI_A_CR3_AT_EXIT(%rbx)	/* observed, not expected */
	movq	%rsp, %rsi
	leaq	FKI_A_REGS(%rbx), %rdi
	movl	$(FKI_R_SIZE / 8), %ecx
	rep movsq
	/* Only a foreign exit advances this state. A held entry does not. */
	sldt	FKI_A_FOREIGN_LDTR(%rbx)
	movw	%ds, FKI_A_FOREIGN_SEL+0(%rbx)
	movw	%es, FKI_A_FOREIGN_SEL+2(%rbx)
	movw	%fs, FKI_A_FOREIGN_SEL+4(%rbx)
	movw	%gs, FKI_A_FOREIGN_SEL+6(%rbx)
	RDMSR_TO MSR_FS_BASE, FKI_A_FOREIGN_FS
	RDMSR_TO MSR_GS_BASE, FKI_A_FOREIGN_GS
	RDMSR_TO MSR_KERNEL_GS_BASE, FKI_A_FOREIGN_KGS
	RDMSR_TO MSR_TSC_AUX, FKI_A_FOREIGN_TSC_AUX
	movq	$FKI_EXIT_EVENT, FKI_A_REASON(%rbx)
#ifdef CONFIG_X86_FKI_ENTRY_SELFTEST
	incq	FKI_A_EXITS(%rbx)
#endif
	jmp	fki_return_to_linux
SYM_CODE_END(fki_event)

/* 256 gate targets, 16 bytes apart: __fki_stubs + 16 * vector. */
	.balign	16
SYM_CODE_START(__fki_stubs)
	vector = 0
	.rept	256
	UNWIND_HINT_IRET_REGS
	ENDBR
	.if !((vector == 8) || (vector >= 10 && vector <= 14) || (vector == 17) || (vector == 21) || (vector == 29) || (vector == 30))
	pushq	$0
	.endif
	.byte	0x6a, vector		/* pushq imm8, sign-extended */
	jmp	fki_event
	.balign	16, 0xcc
	vector = vector + 1
	.endr
SYM_CODE_END(__fki_stubs)

	.balign	PAGE_SIZE, 0xcc
SYM_CODE_START_NOALIGN(__fki_text_end)
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	ud2
SYM_CODE_END(__fki_text_end)
	.popsection
