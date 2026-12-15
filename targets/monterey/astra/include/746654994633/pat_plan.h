/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_PAT_PLAN_H
#define XNUL_PAT_PLAN_H
#include "memtype.h"
struct xnul_pat_plan {
 uint64_t before,after;
 uint32_t needs_change,normal_index,guarded_index,wc_index;
};
enum xnul_mem_status xnul_pat_plan(const struct xnul_mem_caps *,uint64_t,struct xnul_pat_plan *);
#endif
