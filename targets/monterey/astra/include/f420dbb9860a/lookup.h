/* SPDX-License-Identifier: BSD-2-Clause */
#ifndef XNUL_MTRR_LOOKUP_H
#define XNUL_MTRR_LOOKUP_H
#include "snapshot.h"
enum xnul_lookup_status { XNUL_LOOKUP_OK, XNUL_LOOKUP_INVALID, XNUL_LOOKUP_UNQUALIFIED, XNUL_LOOKUP_CONFLICT };
/* Architectural common legacy MTRR rules, for an explicitly qualified
 * standalone model only. Native AMD fixed-range extensions are not decoded. */
enum xnul_lookup_status xnul_mtrr_lookup(const struct xnul_mem_caps *,
 const struct xnul_mem_snapshot *,uint64_t,unsigned,enum xnul_mem_type *);
#endif
