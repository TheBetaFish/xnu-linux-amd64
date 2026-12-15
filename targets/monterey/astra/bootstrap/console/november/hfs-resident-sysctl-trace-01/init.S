/* Owned diagnostic: read-only fixture, real Darwin system calls, no libc. */
.text
.globl _start, _success, _failure
.macro CHECK_SYSCTL selector, count, stage
    movl $\stage, %r15d
    movl $\selector, 8(%rsp)
    movq %rsp, %rdi
    movl $\count, %esi
    xorl %edx, %edx
    xorl %r10d, %r10d
    xorl %r8d, %r8d
    xorl %r9d, %r9d
    movl $0x020000ca, %eax
    syscall
    jnc _failure
    cmpl $45, %eax
    jne _failure
    btsl $\stage, %r14d
.endm
_start:
    xorl %r14d, %r14d
    movl $1, %r15d
    movl $0x02000014, %eax
    syscall
    jc _failure
    cmpl $1, %eax
    jne _failure
    movl %eax, %r12d
    movl $0x0100001c, %eax
    syscall
    testl %eax, %eax
    jz _failure
    movl %eax, %r13d
    movl $2, %r15d
    subq $3072, %rsp
    leaq root_path(%rip), %rdi
    leaq 64(%rsp), %rsi
    movl $0x02000159, %eax
    syscall
    jc _failure
    cmpl $0x00736668, 136(%rsp)
    jne _failure
    testl $1, 128(%rsp)
    jz _failure
    movl $3, 0(%rsp)
    movl 116(%rsp), %eax
    testl %eax, %eax
    jz _failure
    movl %eax, 4(%rsp)
    movl $0, 12(%rsp)
    movl $0, 16(%rsp)
    movl $0, 20(%rsp)
    CHECK_SYSCTL 2, 3, 3
    CHECK_SYSCTL 0x082969, 6, 4
    CHECK_SYSCTL 0x031272, 3, 5
    CHECK_SYSCTL 0x6a6e6c72, 3, 6
    movl $7, %r15d
    leaq probe_path(%rip), %rdi
    movl $1, %esi
    xorl %edx, %edx
    movl $0x02000005, %eax
    syscall
    jnc _failure
    cmpl $30, %eax
    jne _failure
    btsl $7, %r14d
    movl $8, %r15d
    leaq probe_path(%rip), %rdi
    xorl %esi, %esi
    xorl %edx, %edx
    movl $0x02000005, %eax
    syscall
    jc _failure
    movl %eax, %ebx
    movl %ebx, %edi
    leaq 2560(%rsp), %rsi
    movl $64, %edx
    movl $0x02000003, %eax
    syscall
    jc _failure
    cmpl $39, %eax
    jne _failure
    movl %ebx, %edi
    movl $0x02000006, %eax
    syscall
    jc _failure
    btsl $8, %r14d
    xorl %eax, %eax
_success:
    pause
    jmp _success
_failure:
    pause
    jmp _failure
root_path: .asciz "/"
probe_path: .asciz "/probe.txt"
