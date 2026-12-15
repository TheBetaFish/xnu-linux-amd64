/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MEM_SNAPSHOT_H
#define XNUL_MEM_SNAPSHOT_H
#include "memtype.h"
#define XNUL_MTRR_SNAPSHOT_MAX 32
typedef int (*xnul_mem_read_reg)(void *,uint32_t,uint64_t *);
struct xnul_mem_snapshot {
 uint64_t pat,cap,def;
 uint32_t count,fixed_supported,wc_supported,enabled,fixed_enabled,pat_valid;
 uint64_t variable[XNUL_MTRR_SNAPSHOT_MAX][2],fixed[11];
};
enum xnul_mem_status xnul_mem_snapshot(const struct xnul_mem_caps *,xnul_mem_read_reg,void *,struct xnul_mem_snapshot *);
#endif
