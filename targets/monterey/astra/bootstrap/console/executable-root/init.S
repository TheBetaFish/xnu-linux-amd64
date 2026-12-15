/* Owned standalone PID 1 diagnostic. No host access or policy changes.
 * Report only after ordinary Darwin calls pass; retain terminal loops. */
.text
.globl _start
_start:
    movl $0x02000014, %eax
    syscall
    jc Lfail
    cmpl $1, %eax
    jne Lfail
    callq _task_self_trap
    testl %eax, %eax
    jz Lfail
    movl $0x02000018, %eax
    syscall
    jc Lfail
    testl %eax, %eax
    jne Lfail
    /* Read the actual original commpage getter, not a local replacement. */
    callq __get_cpu_capabilities
    testq %rax, %rax
    jz Lfail
    subq $16, %rsp
    movq $0, (%rsp)
    movq %rsp, %rdi
    callq _mach_timebase_info_trap
    testl %eax, %eax
    jnz Lfail
    cmpl $0, (%rsp)
    je Lfail
    cmpl $0, 4(%rsp)
    je Lfail
    callq _mach_absolute_time
    movq %rax, %r13
    testq %r13, %r13
    jz Lfail
    movl $10000, %ecx
Lwait:
    pause
    decl %ecx
    jnz Lwait
    callq _mach_absolute_time
    cmpq %r13, %rax
    jbe Lfail
    andq $-16, %rsp
    callq _ipc_test
    testl %eax, %eax
    jnz Lfail
    /* Actual guest CPUID leaf zero, not a configured vendor label. */
    xorl %eax, %eax
    cpuid
    cmpl $0x756e6547, %ebx
    jne Lamd
    cmpl $0x49656e69, %edx
    jne Lfail
    cmpl $0x6c65746e, %ecx
    jne Lfail
    leaq Lintelmsg(%rip), %r14
    movl $(Lintelend-Lintelmsg), %r15d
    jmp Lreport
Lamd:
    cmpl $0x68747541, %ebx
    jne Lfail
    cmpl $0x69746e65, %edx
    jne Lfail
    cmpl $0x444d4163, %ecx
    jne Lfail
    leaq Lamdmsg(%rip), %r14
    movl $(Lamdend-Lamdmsg), %r15d
    jmp Lreport
Lfail:
    leaq Lfailmsg(%rip), %r14
    movl $(Lfailend-Lfailmsg), %r15d
Lreport:
    leaq Lconsole(%rip), %rdi
    movl $1, %esi
    xorl %edx, %edx
    movl $0x02000005, %eax
    syscall
    jc Lstderr
    movl %eax, %r12d
    jmp Lwrite
Lstderr:
    movl $2, %r12d
Lwrite:
    movl %r12d, %edi
    movq %r14, %rsi
    movl %r15d, %edx
    movl $0x02000004, %eax
    syscall
    jc Ldone
    testq %rax, %rax
    jle Ldone
    cmpq %r15, %rax
    ja Ldone
    addq %rax, %r14
    subl %eax, %r15d
    jnz Lwrite
Ldone:
    pause
    jmp Ldone
Lconsole:
    .asciz "/dev/console"
Lintelmsg:
    .ascii "XNUL_DP361_IPC_PASS GenuineIntel\n"
Lintelend:
Lamdmsg:
    .ascii "XNUL_DP361_IPC_PASS AuthenticAMD\n"
Lamdend:
Lfailmsg:
    .ascii "XNUL_DP361_IPC_FAIL\n"
Lfailend:
