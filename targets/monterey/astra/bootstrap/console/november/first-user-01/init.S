/* Original freestanding x86_64 Darwin PID1 diagnostic.
 * Never exit PID1. No dependencies, no host services. */
.text
.globl _start
.globl _after_getpid
.globl _after_task_self
.globl _success
.globl _failure
_start:
    movl $0x02000014, %eax
    syscall
_after_getpid:
    jc _failure
    cmpl $1, %eax
    jne _failure
    movl %eax, %r12d
    movl $0x0100001c, %eax
    syscall
_after_task_self:
    testl %eax, %eax
    jz _failure
    movl %eax, %r13d
    movl $0x02000018, %eax
    syscall
    jc _failure
    testl %eax, %eax
    jne _failure
    movl $0x584e554c, %r14d
_success:
    pause
    jmp _success
_failure:
    movl $0xdead, %r14d
    pause
    jmp _failure
