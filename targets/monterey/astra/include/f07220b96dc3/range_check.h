/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MTRR_RANGE_CHECK_H
#define XNUL_MTRR_RANGE_CHECK_H
#include "lookup.h"
enum xnul_range_status { XNUL_RANGE_OK, XNUL_RANGE_INVALID, XNUL_RANGE_HOLD, XNUL_RANGE_MIXED };
/* Uniform MTRR type across a single aligned page; no PAT or alias claim. */
enum xnul_range_status xnul_mtrr_page_type(const struct xnul_mem_caps *,
 const struct xnul_mem_snapshot *,uint64_t,unsigned,unsigned,enum xnul_mem_type *);
#endif
