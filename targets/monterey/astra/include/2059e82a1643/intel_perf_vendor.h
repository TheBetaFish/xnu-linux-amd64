/* The existing register tables describe only the Intel backend.
 * Read vendor directly: cpuid_info() may still be initializing. */
static inline bool
xnul_intel_perf_vendor(void)
{
 uint32_t r[4];
 do_cpuid(0, r);
 return r[1]==0x756e6547 && r[3]==0x49656e69 && r[2]==0x6c65746e;
}

