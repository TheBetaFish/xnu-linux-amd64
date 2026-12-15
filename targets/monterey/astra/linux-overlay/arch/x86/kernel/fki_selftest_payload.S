/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * A foreign CPL0 instruction stream for the FKI entry self-test. It runs on
 * a root that maps only this page, its stack and the transition pages.
 *   rdi: number of hostcalls. Each passes r13 in rdi and expects 3*r13+1.
 * Then it counts in r14 with interrupts enabled until the host stops
 * entering it. A wrong reply ends in #UD. fki_selftest_fault faults at once.
 */
#include <linux/linkage.h>
#include <linux/objtool.h>
#include <asm/unwind_hints.h>
#include <asm/fki_switch.h>

	.pushsection .text, "ax"
	.balign	PAGE_SIZE
SYM_CODE_START_NOALIGN(fki_selftest_payload)
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	movq	%rdi, %r12
	xorl	%r13d, %r13d
	xorl	%r14d, %r14d
1:	movq	%r13, %rdi
	movl	$0x830, %esi
	int	$FKI_HOSTCALL_VECTOR
	leaq	1(%r13,%r13,2), %rcx
	cmpq	%rcx, %rax
	jne	3f
	incq	%r13
	cmpq	%r12, %r13
	jb	1b
2:	incq	%r14
	pause
	jmp	2b
3:	ud2
SYM_CODE_END(fki_selftest_payload)

SYM_CODE_START_NOALIGN(fki_selftest_fault)
	UNWIND_HINT_UNDEFINED
	ANNOTATE_NOENDBR
	movq	$0x1234, %r15
	ud2
SYM_CODE_END(fki_selftest_fault)
	.balign	PAGE_SIZE, 0xcc
	.popsection
