/* SPDX-License-Identifier: MIT
 * LC_UNIXTHREAD entry and UNIX syscall convention on Monterey x86_64.
 * Preserve the two distinct fork return values from the kernel.
 */
#include "calls.h"
.text
.globl _start
_start:
    movl (%rsp), %edi
    leaq 8(%rsp), %rsi
    andq $-16, %rsp
    callq _main
    movl %eax, %edi
    movl $(0x2000000+S_exit), %eax
    syscall
    ud2

.globl _bsd
_bsd:
    movl %edi, %eax
    orl $0x2000000, %eax
    movq %rsi, %rdi
    movq %rdx, %rsi
    movq %rcx, %rdx
    movq %r8, %r10
    movq %r9, %r8
    syscall
    jnc 1f
    negq %rax
1:  retq

.globl _spawn_copy
_spawn_copy:
    movl $(S_fork+0x2000000), %eax
    syscall
    jc 2f
    testl %edx, %edx
    jz 1f
    xorl %eax, %eax
1:  retq
2:  negq %rax
    retq
.subsections_via_symbols
