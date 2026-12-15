/* SPDX-License-Identifier: BSD-2-Clause */
/* Experimental, read-only x86 CPU discovery contract. */
#ifndef XNUL_CPU_DISCOVERY_H
#define XNUL_CPU_DISCOVERY_H
#include <stdint.h>
enum xnul_vendor { XNUL_UNKNOWN, XNUL_INTEL, XNUL_AMD };
enum xnul_discovery_status { XNUL_OK, XNUL_UNSUPPORTED, XNUL_INCOMPLETE, XNUL_INCONSISTENT, XNUL_PARTIAL };
struct xnul_regs { uint32_t a,b,c,d; };
typedef int (*xnul_read_cpuid)(void *,uint32_t,uint32_t,struct xnul_regs *);
struct xnul_cache {uint32_t level,type,line,ways,partitions,sharing;uint64_t sets,bytes,bytes_upper_exclusive;};
struct xnul_cpu {enum xnul_vendor vendor;uint32_t family,model,stepping,logical,cores,threads_per_core,cache_leaf,topology_leaf,cache_count,topoext,geometry_complete,geometry_origin;struct xnul_cache cache[16];};
enum xnul_discovery_status xnul_discover(xnul_read_cpuid read,void *ctx,struct xnul_cpu *out);
/* Explicit emulator-only diagnostic: never qualifies physical cache or TOPOEXT. */
enum xnul_discovery_status xnul_discover_tcg_cache(xnul_read_cpuid read,void *ctx,struct xnul_cpu *out);
#endif
