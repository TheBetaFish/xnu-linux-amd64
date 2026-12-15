/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MEMTYPE_H
#define XNUL_MEMTYPE_H
#include "cpu_discovery.h"
enum xnul_mem_status { XNUL_MEM_OK, XNUL_MEM_READ, XNUL_MEM_INVALID, XNUL_MEM_UNSUPPORTED };
enum xnul_mem_owner { XNUL_MEM_STANDALONE, XNUL_MEM_LINUX };
enum xnul_mem_type { XNUL_UC=0, XNUL_WC=1, XNUL_WT=4, XNUL_WP=5, XNUL_WB=6, XNUL_UCM=7 };
struct xnul_mem_caps {
 uint32_t vendor, owner, pat, mtrr, phys_bits, linear_bits, max_ext, qualified;
};
struct xnul_pat_view {uint8_t type[8];};
struct xnul_mtrr_range {uint64_t base,length;uint32_t type,valid;};
enum xnul_mem_status xnul_mem_probe(xnul_read_cpuid,void *,enum xnul_mem_owner,struct xnul_mem_caps *);
enum xnul_mem_status xnul_pat_decode(uint64_t,struct xnul_pat_view *);
enum xnul_mem_status xnul_pat_index(const struct xnul_pat_view *,enum xnul_mem_type,uint32_t *);
enum xnul_mem_status xnul_pat_bits(unsigned index,unsigned page_shift,uint64_t *);
enum xnul_mem_status xnul_mtrr_decode(const struct xnul_mem_caps *,uint64_t,uint64_t,int,struct xnul_mtrr_range *);
#endif
