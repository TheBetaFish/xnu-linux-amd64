/* Diagnostic only. Caller has checked raw TSC capability on the BSP.
 * CPUID before and after the counter, including compiler memory barriers.
 * No dependency on admitted CPU state, GS, firmware epoch, or MSR writes. */
static inline uint64_t
xnul_dp120_serialized_tsc(void)
{
    uint32_t a,b,c,d,lo,hi;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
        : "0"(0U), "2"(0U) : "memory");
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi) :: "memory");
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
        : "0"(0U), "2"(0U) : "memory");
    return ((uint64_t)hi << 32) | lo;
}
